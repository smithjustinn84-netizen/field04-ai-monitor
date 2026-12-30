#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.11"
# dependencies = ["pyserial>=3.5", "psutil>=6", "pyusb>=1.2", "libusb-package>=1.0.26", "bleak>=3.1", "pycryptodome>=3.20", "tzdata; sys_platform == 'win32'", "pycaw; sys_platform == 'win32'"]
# ///
"""FIELD-04 bridge: feeds the desk screen with AI usage and computer stats, and runs its buttons.
It runs on a Mac, and on Linux and Windows together with field04_pc.py.

Run:    uv run --script field04_bridge.py
Data:   uv run --script field04_bridge.py --print      (show what would be sent; no board needed)
Test:   uv run --script field04_bridge.py --selftest DIR   (check delivery, save pictures of each page)
Update: uv run --script field04_bridge.py --update-board firmware.bin   (send the board this firmware, over USB)
Stop:   Ctrl-C

The board is on USB, or on Bluetooth once that's turned on (see "Bluetooth" below).

Where the AI numbers come from (all on this Mac; no login tokens are read):
  Claude  limits: `claude -p "/usage"` (uses no tokens). Context: the last turn in ~/.claude/projects.
          On a Mac, FIELD-04 Status can also report activity in Claude desktop Chat and Projects.
  Codex   limits and context: the last turn in ~/.codex/sessions. Activity: turn events and the local turn index.
  Gemini  limits: `agy usage --json`. Activity: Antigravity's app and CLI conversation lists. Context: each chat's
          own database. That format is undocumented, so an Antigravity update could make it disappear.
Alerts: an agent that worked for a while and finished, or Claude asking a question or for approval of a plan.
          Codex and Gemini don't record that they're waiting for an answer, and no agent records that it's
          waiting for permission to run something, so there's no alert for those.
An agent that isn't on this Mac is left off the screen, and appears by itself once it's installed.
"""
import asyncio, base64, ctypes, glob, hashlib, hmac, json, os, re, shutil, sqlite3, struct, subprocess, sys, tempfile, threading, time, traceback, uuid, zlib
from collections import Counter
from contextlib import closing
from datetime import datetime, timedelta, timezone
from math import ceil
from pathlib import Path
from urllib.parse import unquote, urlsplit
from zoneinfo import ZoneInfo

import psutil
import serial
from serial.tools import list_ports
import field04_office as office
from field04_office import fingerprint

MAC = sys.platform == "darwin"
if not MAC:
    import field04_pc as pc  # the same jobs, done the Linux or Windows way

VID, PID = 0x303A, 0x1001  # Espressif built-in USB serial
HOME = os.path.expanduser("~")
MINE = f"-{os.getuid()}" if sys.platform == "linux" else ""  # everyone on a Linux computer shares one temporary folder
HERE = os.path.dirname(os.path.abspath(__file__))
APPS = ["Claude", "ChatGPT", "Antigravity"]  # what each avatar opens
ALLOWED_APPS = set(APPS)
NAMES = ["Claude", "Codex", "Gemini"]
# What shows that an agent is on this Mac: its command, or its app. The ChatGPT app counts only if it has Codex inside.
# Google's separate Gemini app doesn't count, because the Gemini numbers come from Antigravity.
COMMANDS = ["claude", "codex", "agy"]
APP_DIRS = ["/Applications", f"{HOME}/Applications"]
APP_FILES = [["Claude.app"], ["Codex.app", "ChatGPT.app/Contents/Resources/codex", "ChatGPT.app/Contents/Resources/codex-cli"], ["Antigravity.app"]]
ASLEEP, IDLE, WAITING, WORKING, FINISHED = range(5)
NONE, UNKNOWN = -1, -2  # "there is no such limit" and "not known right now"
USAGE_EVERY = 300
RECENT = 48 * 3600
QUIET = 15 * 60
THREAD_ROWS = 4

_CONFIG_PATH = os.path.join(HERE, "config.json")
_config_mtime = None
CONFIG = {}


def load_config():
    global _config_mtime, CONFIG
    try:
        m = os.path.getmtime(_CONFIG_PATH)
        if m != _config_mtime:
            with open(_CONFIG_PATH, encoding="utf-8-sig") as f:
                CONFIG = json.load(f)
            _config_mtime = m
    except (OSError, ValueError):
        pass
    return CONFIG


load_config()


def log(*a):
    print(datetime.now().strftime("%H:%M:%S"), *a, flush=True)


def run(*argv, timeout=5, **kw):
    try:
        return subprocess.run(argv, capture_output=True, encoding="utf-8", errors="replace", timeout=timeout, stdin=subprocess.DEVNULL,
                              **({} if MAC else pc.QUIET), **kw).stdout.strip()
    except (subprocess.TimeoutExpired, OSError) as e:
        log("command failed:", argv[0], type(e).__name__)
        return ""


def tool(name):
    places = [f"{HOME}/.local/bin/{name}"]
    if sys.platform == "win32":
        places = [f"{HOME}\\.local\\bin\\{name}.exe", f"{os.environ.get('LOCALAPPDATA', HOME)}\\{name}\\bin\\{name}.exe"]
    return shutil.which(name) or next((p for p in places if os.path.exists(p)), None)


_app_seen = {}


def installed(i):
    if not MAC:  # looking through the menus takes a moment, so only every few minutes
        if _app_seen.get(i, (0, 0))[1] < time.monotonic():
            _app_seen[i] = pc.computer().has_app(i), time.monotonic() + 300
        return bool(tool(COMMANDS[i]) or _app_seen[i][0])
    return bool(tool(COMMANDS[i]) or any(glob.glob(f"{glob.escape(d)}/{f}") for d in APP_DIRS for f in APP_FILES[i]))


def clean(s, n):
    """Text the screen's font can draw, within the board's byte limit."""
    s = re.sub(r"\s+", " ", str(s or ""))
    s = "".join(c for c in s if " " <= c <= "~" or "\u00c0" <= c <= "\u00ff" or c in "\u2013\u2014\u2018\u2019\u201c\u201d\u2026\u00b7").strip()
    return s.encode()[:n].decode("utf-8", "ignore")


def ago(sec):
    return "now" if sec < 60 else f"{sec // 60:.0f}m" if sec < 3600 else f"{sec // 3600:.0f}h" if sec < 86400 else f"{sec // 86400:.0f}d"


def duration(seconds):
    m = max(0, int(seconds / 60))
    return f"{m // 1440}d {m // 60 % 24}h" if m >= 1440 else f"{m // 60}h {m % 60}m" if m >= 60 else f"{m}m"


def until(ts):
    return duration(ts - time.time())


def forecast(pct, reset, span, read_at, now):
    """Extrapolate average use since the window opened, never the age of the current chat.
    Positive values are the projected percentage at reset. Negative values are minutes
    until the cap, rounded up. Zero means the sample is insufficient.
    """
    if (pct <= 0 or pct >= 100 or not isinstance(reset, (int, float)) or
            not 0 <= now - read_at <= 3600 or not now < reset <= read_at + span):
        return 0
    elapsed = span - (reset - read_at)
    if elapsed < min(600 if span <= 86400 else 3600, span / 4):
        return 0
    projected = pct * span / elapsed
    if projected <= 100:
        return round(projected)
    eta = read_at + (100 - pct) * elapsed / pct - now
    # An old reading can't tell us whether a predicted cap was actually reached.
    return -ceil(eta / 60) if eta > 0 else 0


NIGHT = {"from": "22:00", "to": "07:00", "brightness": 40}  # config.json can change any of these, or turn it off with false
_night_bad = None


def night_level(now):
    """How bright the display should be at this time of day, from 0 (off) to 100."""
    global _night_bad
    cfg = load_config().get("night", {})
    if cfg is False or cfg is None:
        return 100
    try:
        n = NIGHT | (cfg if isinstance(cfg, dict) else {"from": cfg})
        a, b = (datetime.strptime(n[k], "%H:%M").time() for k in ("from", "to"))
        level = min(100, max(0, int(n["brightness"])))
    except (ValueError, TypeError) as e:
        if _night_bad != str(cfg):
            log("the night setting in config.json can't be used, so the display stays bright:", e)
        _night_bad = str(cfg)
        return 100
    t = now.time()
    return level if (a <= t < b if a <= b else t >= a or t < b) else 100


# ---------- Mac controls ----------
class Brightness:
    """Built-in display brightness. Does not control external monitors."""
    def __init__(self):
        try:
            self.ds = ctypes.CDLL("/System/Library/PrivateFrameworks/DisplayServices.framework/DisplayServices")
            cg = ctypes.CDLL("/System/Library/Frameworks/CoreGraphics.framework/CoreGraphics")
            ids, n = (ctypes.c_uint32 * 16)(), ctypes.c_uint32()
            cg.CGGetOnlineDisplayList(16, ids, ctypes.byref(n))
            self.id = next((i for i in ids[: n.value] if cg.CGDisplayIsBuiltin(ctypes.c_uint32(i))), None)
        except OSError:
            self.id = None

    def get(self):
        if self.id is None:
            return None
        v = ctypes.c_float()
        err = self.ds.DisplayServicesGetBrightness(ctypes.c_uint32(self.id), ctypes.byref(v))
        return None if err else v.value

    def set(self, v):
        return self.ds.DisplayServicesSetBrightness(
            ctypes.c_uint32(self.id), ctypes.c_float(min(1.0, max(0.0, v)))) == 0


NOW_PLAYING = r'''
ObjC.import("Foundation");
function run() {
  $.NSBundle.bundleWithPath("/System/Library/PrivateFrameworks/MediaRemote.framework/").load;
  const R = $.NSClassFromString("MRNowPlayingRequest"), item = R.localNowPlayingItem;
  if (!item || item.isNil()) return "{}";
  const i = item.nowPlayingInfo, g = k => { const v = i.valueForKey("kMRMediaRemoteNowPlayingInfo" + k); return v.isNil() ? "" : ObjC.unwrap(v); };
  let app = ""; try { app = ObjC.unwrap(R.localNowPlayingPlayerPath.client.displayName) || ""; } catch (e) {}
  return JSON.stringify({mt: String(g("Title")), ma: String(g("Artist")), ms: String(app), mp: Number(g("PlaybackRate")) > 0 ? 1 : 0});
}'''

HIDE_OTHERS = r'''
ObjC.import("AppKit");
function run() {
  const w = $.NSWorkspace.sharedWorkspace, f = w.frontmostApplication.processIdentifier, a = w.runningApplications;
  for (let i = 0; i < a.count; i++) { const p = a.objectAtIndex(i);
    if (p.activationPolicy == 0 && p.processIdentifier != f) p.hide; }
}'''


class Mac:
    def __init__(self):
        self.bright = Brightness()
        self.caf = None
        self.mic_restore = 60
        try:
            self.mr = ctypes.CDLL("/System/Library/PrivateFrameworks/MediaRemote.framework/MediaRemote")
            self.mr.MRMediaRemoteSendCommand.argtypes = [ctypes.c_int, ctypes.c_void_p]
            self.mr.MRMediaRemoteSendCommand.restype = ctypes.c_bool
        except OSError:
            self.mr = None

    def volume(self):
        m = re.match(r"output volume:([^,]+), input volume:([^,]+),.*output muted:([^,]+)",
                     run("osascript", "-e", "get volume settings"))
        if not m:
            return {}
        num = lambda s: int(s) if s.isdigit() else 0  # "missing value" on some outputs
        mic = num(m[2])
        if mic:
            self.mic_restore = mic
        return {"vol": num(m[1]), "mic": mic, "mut": m[3] == "true", "mm": mic == 0}

    def brightness(self):
        v = self.bright.get()
        return {"bri": round(v * 100) if v is not None else -1}

    def controls(self):
        return self.volume() | self.brightness()

    def caffeinated(self):
        return self.caf is not None and self.caf.poll() is None

    def handle(self, c):
        """Run one board command. Returns (message, ok) to show on the board, or None."""
        cmd = c.get("cmd")
        if cmd in ("vol", "mic"):
            v = min(100, max(0, int(c["val"])))
            run("osascript", "-e", f"set volume {'output' if cmd == 'vol' else 'input'} volume {v}")
            return None
        if cmd == "mute":
            run("osascript", "-e", "set volume output muted (not (output muted of (get volume settings)))")
            return None
        if cmd == "mic_mute":
            now = self.volume().get("mic", 0)
            run("osascript", "-e", f"set volume input volume {0 if now else self.mic_restore}")
            return None
        if cmd == "bright":
            d, b = int(c["delta"]), self.bright.get()
            if b is None:
                return "NO BUILT-IN DISPLAY", False
            step = d / 100 if abs(d) > 1 else d / 16
            return None if self.bright.set(b + step) else ("BRIGHTNESS FAILED", False)
        if cmd == "media":
            code = {"playpause": 2, "next": 4, "prev": 5}.get(c.get("act"))
            if code is None or not self.mr:
                return "MEDIA UNAVAILABLE", False
            return None if self.mr.MRMediaRemoteSendCommand(code, None) else ("NOTHING TO CONTROL", False)
        if cmd == "app":
            name = c.get("name")
            if name not in ALLOWED_APPS:
                return "APP NOT ALLOWED", False
            r = subprocess.run(["open", "-a", name], capture_output=True)
            return (f"Opened {name}", True) if r.returncode == 0 else (f"Cannot open {name}", False)
        if cmd == "notify":
            run("osascript", "-e", "on run a", "-e", "display notification (item 2 of a) with title (item 1 of a)",
                "-e", "end run", "--", str(c.get("title", ""))[:80], str(c.get("msg", ""))[:200])
            return None
        if cmd == "sys":
            return self.system(c.get("act"))
        log("ignored unknown command:", c)
        return "UNKNOWN COMMAND", False

    def system(self, act):
        if act == "screenshot":
            # Apple's own tool (same as Cmd-Shift-5), so Python needs no Screen Recording permission.
            ok = subprocess.run(["open", "-a", "/System/Applications/Utilities/Screenshot.app"], capture_output=True).returncode == 0
            return ("CHOOSE WHAT TO CAPTURE ON THE MAC", True) if ok else ("CANNOT OPEN SCREENSHOT", False)
        if act == "caffeinate":
            if self.caffeinated():
                self.caf.terminate()
                self.caf.wait(5)
                return "CAFFEINATE OFF", True
            self.caf = subprocess.Popen(["caffeinate", "-di", "-w", str(os.getpid())])
            return "CAFFEINATE ON", True
        if act == "lock":
            run("pmset", "displaysleepnow")
            return "DISPLAY ASLEEP", True
        if act == "plain_paste":
            kinds = run("osascript", "-l", "JavaScript", "-e", 'ObjC.import("AppKit"); ObjC.deepUnwrap($.NSPasteboard.generalPasteboard.types).join(" ")')
            if "public.file-url" in kinds:  # copied files also carry their name as text; don't lose the files
                return "FILES LEFT AS THEY ARE", False
            utf8 = os.environ | {"LC_CTYPE": "UTF-8"}  # keeps accents and emoji intact
            text = subprocess.run(["pbpaste"], capture_output=True, env=utf8).stdout
            if not text:  # an image, say: leave it alone
                return "NO TEXT ON CLIPBOARD", False
            subprocess.run(["pbcopy"], input=text, env=utf8)
            return "CLIPBOARD IS PLAIN TEXT", True
        if act == "hide_others":
            run("osascript", "-l", "JavaScript", "-e", HIDE_OTHERS)
            return "OTHER APPS HIDDEN", True
        log("ignored unknown action:", act)
        return "UNKNOWN ACTION", False


# ---------- AI usage ----------
def tail_json(path, size):
    with open(path, "rb") as f:
        n = os.path.getsize(path)
        f.seek(max(0, n - size))
        lines = f.read().split(b"\n")
    for l in reversed(lines[1:] if n > size else lines):  # newest first
        if l.strip():
            try:
                yield json.loads(l)
            except ValueError:
                pass


def recent(pattern):
    now, out = time.time(), []
    for p in glob.glob(pattern):
        try:
            m = os.path.getmtime(p)
        except OSError:
            continue
        if now - m < RECENT:
            out.append((m, p))
    return sorted(out, reverse=True)


def stamp(d):
    """When a record was written. File dates are no good: the apps touch old files."""
    try:
        return datetime.fromisoformat(d["timestamp"].replace("Z", "+00:00")).timestamp()
    except (KeyError, ValueError, AttributeError):
        return 0


def mood_of(working, age, end):
    """Only explicit questions require intervention. Silence isn't a question."""
    if end == "ask":
        return WAITING
    if working and age < QUIET:
        return WORKING
    if end == "done" and 0 <= age < 30:
        return FINISHED
    return IDLE if age < 6 * 3600 else ASLEEP


# A pending question must survive other active chats and the seven-row cutoff.
PRIORITY = {WAITING: 0, WORKING: 1, FINISHED: 2, IDLE: 3, ASLEEP: 4}


def session_order(chat):
    return PRIORITY[chat["m"]], -chat["at"]


def activity(chats):
    """Priority, status and context always refer to the same set of threads."""
    first = min(chats, key=session_order)
    count = sum(s["m"] == WORKING for s in chats)
    status = {WORKING: f"{count} working" if count > 1 else "Working",
              WAITING: "Your turn", FINISHED: "Finished", ASLEEP: "Asleep"}.get(
                  first["m"], "Idle " + ago(time.time() - first["at"]))
    used = round(first["ctx"] / 1000) if first["ctx"] >= 0 else -1
    window = (round(first["win"] / 1000) or -1) if used >= 0 else -1
    return {"m": first["m"], "s": status, "c": used, "w": window}


def model_name(chat):
    """One desk per named family. A client name or an effort level isn't a model."""
    label = clean(chat.get("model"), 96)
    if not label or any(c in label for c in "<>/\\:"):
        return ""
    label = re.sub(r"\s*\((?:minimal|low|medium|high|extra high|xhigh|max|thinking|fast)\)$", "", label, flags=re.I)
    if not re.search(r"[a-z]", label, re.I) or label.lower() in {
            "claude", "claude code", "claude desktop", "codex", "chatgpt", "gemini", "antigravity",
            "antigravity cli", "auto", "default", "unknown", "model", "none", "null", "unavailable"}:
        return ""
    # Match whole words, e.g. GPT-6.3 Astra. Keep new models' own names
    # so future releases get a visitor badge without a firmware update.
    family = re.search(r"\b(sonnet|opus|fable|haiku|astra|sol|luna|terra|neon|carbon|helium|hydrogen|argon)\b",
                       label, re.I)
    if family:
        return family[1].title()
    label = re.sub(r"^Gemini[ -]+", "", label, flags=re.I)
    if re.fullmatch(r"[\d.]+[ -]+flash[ -]+lite", label, re.I):
        return "Flash Lite"
    return label


class OfficeSeats:
    """Ephemeral display routes. Never change the provider sessions, app targets or alerts."""
    def __init__(self):
        self.primary, self.previous = {}, {}
        self.serial = uuid.uuid4().int & 0x7fffffff

    def arrange(self, columns, sessions, tasks=None):
        free = [i for i, col in enumerate(columns) if col.get("off") or col["m"] == ASLEEP]
        free.sort(key=lambda i: not columns[i].get("off"))
        candidates, labels = [], {}
        for agent, chats in enumerate(sessions):
            names = {}
            for chat in sorted(chats, key=session_order):
                if chat["m"] not in (WAITING, WORKING):
                    continue
                label = model_name(chat)
                if label:
                    key = label.casefold()
                    labels[agent, key] = label
                    names.setdefault(key, session_order(chat))
            # A burst of activity in another thread mustn't swap the characters.
            if self.primary.get(agent) not in names:
                self.primary[agent] = next(iter(names), None)
            candidates.extend((order, agent, key) for key, order in names.items() if key != self.primary[agent])

        # First retain guests still entitled to the same physical seat.
        assigned = {}
        remaining = {(agent, key) for _, agent, key in candidates}
        for i, (owner, group, _) in self.previous.items():
            if i in free and (owner, group) in remaining:
                assigned[i] = owner, group
                remaining.remove((owner, group))
                free.remove(i)
        for _, agent, group in sorted(candidates):
            if free and (agent, group) in remaining:
                assigned[free.pop(0)] = agent, group

        # Unnamed work and overflow always stay at home. Use the regular
        # provider portrait when that desk represents more than one family.
        guests = {pair: i for i, pair in assigned.items()}
        for owner, _ in guests:
            assigned[owner] = owner, None
        groups = {i: [] for i in assigned}
        for agent in {a for a, _ in guests}:
            for chat in sessions[agent]:
                i = guests.get((agent, model_name(chat).casefold()), agent)
                groups[i].append(chat)
        seats, routes = [], {}
        for i, (owner, group) in sorted(assigned.items()):
            chats = groups[i]
            active = {model_name(s).casefold() for s in chats if s["m"] in (WAITING, WORKING)}
            name = labels.get((owner, next(iter(active))), "") if len(active) == 1 else ""
            # Bind a tap to this grouping, never just to a reusable desk number.
            identity = group if i != owner else tuple(sorted(active))
            old = self.previous.get(i)
            if old and old[:2] == (owner, identity):
                route = old[2]
            else:
                self.serial = self.serial % 0x7fffffff + 1
                route = self.serial
            routes[i] = owner, identity, route
            seats.append({"i": i, "a": owner, "r": route, "n": clean(name, 23), **activity(chats)})
            if tasks is not None:
                tasks[i] = min(chats, key=session_order)
        self.previous = routes
        return seats, guests


def folder(path):
    """Only the last component of a workspace path is suitable for the display."""
    path = str(path or "").rstrip("/\\")
    if not path or path == HOME or path.startswith(("http:", "https:")):
        return ""
    return re.split(r"[/\\]", path)[-1]


def workspace_name(uris):
    """Antigravity stores a JSON array of file URIs, including for CLI projects."""
    try:
        items = json.loads(uris or "[]")
        if isinstance(items, list):
            for uri in items:
                if not isinstance(uri, str):
                    continue
                parts = urlsplit(uri)
                if parts.scheme in ("file", "vscode-remote", ""):
                    name = folder(unquote(parts.path))
                    if name:
                        return name
    except (TypeError, ValueError):
        pass
    return ""


def thread_page(chats, request, now, target):
    """Only send the selected agent and page. No paths, raw IDs or message previews."""
    who, tab, page, token = request
    active, recent = [], []
    for s in chats:
        (active if s["m"] in (WORKING, WAITING) else recent).append(s)
    # Keep working rows still as other threads receive updates.
    selected = recent if tab else active
    # Compare what the panel can actually display. Two saved names can become
    # identical after font filtering or truncation, even on different pages.
    def identity(s):
        name = s.get("thread")
        return clean(s.get("project"), 64), clean(name, 128) if isinstance(name, str) else ""

    labels = {s["id"]: identity(s) for s in selected}
    duplicates = Counter(labels.values())
    if tab:
        selected.sort(key=session_order)
    else:
        selected.sort(key=lambda s: (PRIORITY[s["m"]], *(v.casefold() for v in labels[s["id"]]), s["id"]))
    page = min(page, max(0, (len(selected) - 1) // THREAD_ROWS))
    rows = []
    for s in selected[page * THREAD_ROWS:(page + 1) * THREAD_ROWS]:
        project, title = labels[s["id"]]
        if not title or duplicates[project, title] > 1:
            tag = hashlib.sha256(str(s["id"]).encode()).hexdigest()[:5].upper()
            title = clean(f"{tag} · {title}", 128) if title else f"Untitled thread · {tag}"
        source = clean(s.get("source"), 31)
        rows.append({**target(who, s),
                     "m": s["m"], "t": title, "p": project or source or "No project listed",
                     "src": source if project else "", "g": ago(max(0, now - s["at"]))})
    return {"a": who, "tab": tab, "p": page, "id": token, "active": len(active), "recent": len(recent),
            "projects": len({p for p, _ in labels.values() if p}), "rows": rows}


QUESTIONS = {"AskUserQuestion", "ExitPlanMode"}  # the tools Claude uses to wait for a person


class ClaudeDesktop:
    """One activity signal. Running sidebar names are requested only for the open Claude view."""
    app = os.path.join(HERE, "FIELD-04 Status.app")

    def __init__(self):
        self.sample = (None, 0, 0)  # observation, received at, last observed work
        self.started_at = None
        self.denied = None
        self.channel, self.requested, self.names = None, False, ()

    def record(self, state, now):
        previous, seen, active = self.sample
        if state not in (b"W", b"Q", b"C", b"D"):
            # A window can disappear for one poll when changing Spaces or switching chats.
            if previous == b"W" and 0 <= now - seen < 5:
                return
            state = b"?"
        if state == b"W":
            active = now
            if previous != b"W" or now - seen >= 6:
                self.started_at = now
        elif state in (b"C", b"D"):
            active = 0
        if state != b"W":
            self.names = ()
        self.sample = (state, now, active)

    def details(self, chats, now):
        state, seen, _ = self.sample
        if state != b"W" or not 0 <= now - seen < 6:
            return chats
        channel = self.channel
        if channel and not self.requested:
            try:
                self.requested = channel.write(b"L") == 1
            except (OSError, ValueError):
                pass  # An older or restarting helper still provides the aggregate status.
        if not self.names:
            return chats
        rows = [s for s in chats if s["id"] != "claude-desktop"]
        local = Counter(clean(s.get("thread"), 128).casefold() for s in rows if s["m"] in (WORKING, WAITING))
        occurrences = Counter()
        for label in self.names:
            name = label.casefold()
            occurrences[name] += 1
            # Match each Code thread at most once. Reordering other sidebar
            # entries shouldn't change the identity of an expanded chat.
            if occurrences[name] > local[name]:
                rows.append({"id": f"desktop-{occurrences[name]}-{name}", "m": WORKING, "at": seen,
                             "thread": label, "source": "Claude Desktop", "project": ""})
        return rows

    def observation(self, data, now):
        """Accept old one-byte helpers and bounded, newline-framed replies to an explicit L."""
        self.names = ()
        if data.startswith(b"["):
            try:
                state, labels = json.loads(data)
                data = state.encode("ascii")
                if self.requested and data == b"W" and isinstance(labels, list):
                    self.names = tuple(clean(v, 128) for v in labels if isinstance(v, str) and clean(v, 128))
            except (TypeError, ValueError, AttributeError):
                data = b"?"
        self.requested = False
        self.record(data, now)
        return data

    def merge(self, chats, now):
        """Overlay a recent observation on a copy of the Code rows. Return whether coverage is limited."""
        state, seen, active = self.sample
        if state in (None, b"C"):
            return False
        if state in (b"D", b"?") or not 0 <= now - seen < 6:
            return True
        # A Code thread can appear in both places. Prefer its real context and never count it twice.
        if any(s["m"] == WORKING for s in chats):
            return False
        busy = state == b"W"
        if not busy and (not active or not 0 <= now - active < 6 * 3600 or any(s["at"] >= active for s in chats)):
            return False
        chats.append({"a": 0, "id": "claude-desktop", "busy": busy, "end": None, "at": active,
                      "m": WORKING if busy else IDLE, "ctx": -1, "win": 0, "model": "Claude Desktop",
                      "t": "Claude Desktop", "u": "Chat / Projects",
                      "thread": "Chat name unavailable", "source": "Claude Desktop", "start": self.started_at})
        return False

    def read(self, once=False):
        # Launch Services gives the helper its own permission identity. It opens stdout
        # read/write, so a FIFO would keep its own reader alive. Closing a private PTY's
        # master makes the helper's next write fail even if the bridge was killed.
        import select, tty
        master, slave = os.openpty()
        with os.fdopen(master, "r+b", buffering=0) as stream, os.fdopen(slave, "wb", buffering=0):
            os.fchmod(slave, 0o600)
            tty.setraw(slave)  # Never echo a request back into the status stream.
            os.set_blocking(master, False)
            path = os.ttyname(slave)
            args = ["/usr/bin/open", "-gjWn", "--stdin", path, "--stdout", path, self.app, "--args", "--once" if once else "--watch"]
            proc = subprocess.Popen(args, stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
            try:
                first, pending = True, b""
                if not once:
                    self.channel = stream
                while select.select([stream], [], [], 2 if once else 6)[0]:
                    chunk = stream.read(16384)
                    if not chunk:
                        break
                    pending += chunk
                    if len(pending) > 32768:
                        break
                    if pending.startswith(b"[") and b"\n" not in pending:
                        continue
                    while pending:
                        if pending.startswith(b"["):
                            if b"\n" not in pending:
                                break
                            packet, pending = pending.split(b"\n", 1)
                        else:
                            packet, pending = pending[:1], pending[1:]
                        value = self.observation(packet, time.time())
                    first = False
                    if once:
                        return
                    if not load_config().get("claude_desktop", True):
                        self.sample = (None, 0, 0)
                        return
                    if value == b"D" and not self.denied:
                        log("Claude Desktop unavailable. Allow FIELD-04 Status in Device Control and Data Access (formerly Accessibility).")
                    if value in (b"W", b"Q") and self.denied is not False:
                        log("Claude Desktop status connected")
                    if value in (b"W", b"Q", b"D"):
                        self.denied = value == b"D"
                if first:
                    self.record(b"?", time.time())
                    if not once:
                        log("No reply from FIELD-04 Status. Check that macOS can open the helper.")
            finally:
                self.channel, self.requested, self.names = None, False, ()
                stream.close()
                try:
                    proc.wait(timeout=3)
                except subprocess.TimeoutExpired:
                    proc.kill()
                    proc.wait()

    def watch(self, once=False):
        # A stalled or unavailable helper must never delay the bridge, Code scans or alerts.
        while True:
            if load_config().get("claude_desktop", True) and os.path.isdir(self.app):
                try:
                    self.read(once)
                except OSError:
                    if not once:
                        log("Could not start FIELD-04 Status. Retrying in 15 seconds.")
            else:
                self.sample = (None, 0, 0)
            if once:
                return
            time.sleep(15)


class Claude:
    def __init__(self):
        self.cache, self.limits, self.read_at = {}, {}, 0

    @staticmethod
    def model(m):
        p = re.match(r"claude-([a-z]+)-(\d+)(?:-(\d{1,2}))?(?:-|$)", m or "")
        return f"{p[1].title()} {p[2]}{'.' + p[3] if p[3] else ''}" if p else (m or "")

    @staticmethod
    def desktop_titles(chats):
        """Claude Code's desktop wrapper keeps its saved names outside the transcript.
        Parse only top-level fields from the small metadata prefix, never a nested title.
        """
        if not MAC or not chats:
            return
        base = glob.escape(f"{HOME}/Library/Application Support/Claude/claude-code-sessions")
        decoder = json.JSONDecoder()
        for _, path in recent(f"{base}/*/*/*.json"):
            try:
                with open(path, "rb") as stream:
                    data = stream.read(8192).decode("utf-8", "ignore").lstrip()
                if not data.startswith("{"):
                    continue
                meta, data = {}, data[1:].lstrip()
                while data.startswith('"'):
                    key, end = decoder.raw_decode(data)
                    data = data[end:].lstrip()
                    if not data.startswith(":"):
                        break
                    data = data[1:].lstrip()
                    value, end = decoder.raw_decode(data)
                    if key in ("sessionId", "cliSessionId", "title", "titleSource", "originCwd"):
                        meta[key] = value
                    if "cliSessionId" in meta and meta["cliSessionId"] not in chats:
                        break
                    if "cliSessionId" in meta and meta.get("sessionId") == Path(path).stem:
                        # Desktop has a separate local_ ID. A transcript's UUID alone
                        # cannot identify a Desktop window.
                        chats[meta["cliSessionId"]]["desktop_id"] = meta["sessionId"]
                    if "titleSource" in meta and "title" in meta and "cliSessionId" in meta:
                        chat = chats[meta["cliSessionId"]]
                        if meta["titleSource"] in ("auto", "manual", "user") and isinstance(meta["title"], str):
                            chat["thread"] = chat["thread"] or meta["title"]
                            chat["project"] = folder(meta.get("originCwd")) or chat["project"]
                        break
                    data = data[end:].lstrip()
                    if not data.startswith(","):
                        break
                    data = data[1:].lstrip()
            except (OSError, TypeError, ValueError):
                continue

    def parse(self, path):
        r, working = {}, None
        for d in tail_json(path, 1_500_000):
            if not isinstance(d, dict):
                continue
            t = d.get("type")
            if d.get("isSidechain") or d.get("isMeta"):
                continue
            if t in ("user", "assistant") and "at" not in r and stamp(d):
                r["at"] = stamp(d)
            if not r.get("cwd") and d.get("cwd"):
                r["cwd"] = d["cwd"]
            if t == "user" and "start" not in r:
                body = (d.get("message") or {}).get("content")
                if not (isinstance(body, list) and any(isinstance(x, dict) and x.get("type") == "tool_result" for x in body)):
                    r["start"] = stamp(d)
            if t == "custom-title" and "title" not in r:
                r["title"] = d.get("customTitle")
            elif t == "ai-title" and not r.get("title"):
                r["title"] = d.get("aiTitle")
            elif t == "user" and working is None:
                c = (d.get("message") or {}).get("content")
                txt = c if isinstance(c, str) else " ".join(x.get("text", "") for x in c or [] if isinstance(x, dict))
                r["end"] = None
                working = not txt.startswith(("[Request interrupted", "<local-command", "<command-name"))
                is_result = isinstance(c, list) and any(isinstance(x, dict) and x.get("type") == "tool_result" for x in c)
                if working and not is_result:
                    # A fresh prompt can switch models. Wait for its assistant
                    # metadata before assigning it the previous turn's desk.
                    r["model"], r["ctx"] = "Claude", -1
                    r["app"] = d.get("entrypoint") == "claude-desktop"
            elif t == "assistant":
                m = d.get("message") or {}
                # A tool result can already have arrived at the two-second
                # scan. Look back to its tool call, never across a new prompt.
                if "cue" not in r and "start" not in r:
                    call = next((v for v in reversed(m.get("content") or []) if isinstance(v, dict)
                                 and v.get("type") == "tool_use"), None)
                    r["cue"] = (office.tool_cue(call.get("name"), call.get("input")) if call else 0), stamp(d)
                if working is None:
                    r["failed"] = bool(d.get("isApiErrorMessage"))
                    asks = any(isinstance(x, dict) and x.get("type") == "tool_use" and x.get("name") in QUESTIONS for x in m.get("content") or [])
                    working = not asks and not d.get("isApiErrorMessage") and m.get("stop_reason") not in (
                        "end_turn", "stop_sequence", "refusal", "max_tokens", "model_context_window_exceeded")
                    done = m.get("stop_reason") in ("end_turn", "stop_sequence") and not d.get("isApiErrorMessage")
                    r["end"] = "ask" if asks else "done" if done else None
                u = m.get("usage")
                if "model" not in r and m.get("model") and m.get("model") != "<synthetic>":
                    r["model"], r["app"] = m["model"], d.get("entrypoint") == "claude-desktop"
                    if not u and working:
                        r["ctx"] = -1
                if u and "ctx" not in r and m.get("model") != "<synthetic>":
                    # A turn can hold several steps whose counts are added up; the last one is the real context size.
                    u = next((i for i in reversed(u.get("iterations") or []) if i.get("type") == "message"), u)
                    r["ctx"] = sum(u.get(k) or 0 for k in ("input_tokens", "cache_read_input_tokens", "cache_creation_input_tokens", "output_tokens"))
                    r["model"], r["app"] = m.get("model"), d.get("entrypoint") == "claude-desktop"
            if "ctx" in r and "title" in r and working is not None and "start" in r:
                break
        if "at" not in r or working is None:
            return None
        # A new conversation can be busy before its first usage record.
        if "ctx" not in r and not working and r.get("end") != "ask" and not r.get("failed"):
            return None
        return {"ctx": -1, "model": "Claude", "cwd": "", "app": False, **r, "working": working}

    def sessions(self):
        cfg = load_config()
        out, seen, desktop = [], {}, {}
        for m, p in recent(f"{glob.escape(HOME)}/.claude/projects/*/*.jsonl"):
            c = self.cache.get(p)
            if not c or c[0] != m:
                try:
                    c = (m, self.parse(p))
                except (OSError, ValueError, TypeError, AttributeError):
                    continue
            seen[p] = c
            if c[1] and time.time() - c[1]["at"] < RECENT:
                s, m = c[1], c[1]["at"]
                age = time.time() - m
                win = (cfg.get("claude_context_windows", {}).get("app" if s["app"] else "terminal") or {}).get(s["model"], 0)
                name = self.model(s["model"])
                out.append({"a": 0, "id": p, "busy": s["working"], "end": s.get("end"), "at": m, "m": mood_of(s["working"], age, s.get("end")), "ctx": s["ctx"], "win": win, "model": name,
                            "failed": s.get("failed", False), "cue": s.get("cue"),
                            "project": folder(s["cwd"]), "thread": s.get("title"), "source": "Claude Code", "start": s.get("start"),
                            "t": s.get("title") or os.path.basename(s["cwd"] or "") or "Claude session",
                            "u": f"{name} \u00b7 {os.path.basename(s['cwd'] or '')}"})
                if s["app"]:
                    desktop[Path(p).stem] = out[-1]
        self.cache = seen
        self.desktop_titles(desktop)
        return sorted(out, key=lambda s: -s["at"])

    def poll(self):
        exe = tool("claude")
        if not exe:
            return
        env = {k: v for k, v in os.environ.items() if not k.startswith(("CLAUDE", "ANTHROPIC"))}
        d = os.path.join(tempfile.gettempdir(), f"field04-empty{MINE}")  # one fixed folder, so Claude Code's records don't pile up
        os.makedirs(d, exist_ok=True)
        txt = run(exe, "-p", "/usage", "--output-format", "json", "--no-session-persistence", "--strict-mcp-config", timeout=60, cwd=d, env=env)
        try:
            txt = json.loads(txt)["result"]
        except (ValueError, KeyError, TypeError):
            return log("could not read Claude's usage; keeping the last figures")
        new = {}
        for key, name in (("h5", "Current session"), ("wk", "Current week (all models)")):
            m = re.search(re.escape(name) + r":\s*(\d+)% used(.*)", txt)
            if m:
                new[key] = (int(m[1]), self.reset(m[2]))
        if new:
            self.limits, self.read_at = new, time.time()
        else:
            log("Claude's usage text has changed; keeping the last figures")

    @staticmethod
    def reset(s):
        m = re.search(r"resets (?:(\w{3}) (\d+)(?:, (\d{4}))? at )?(\d+)(?::(\d+))?(am|pm) \(([^)]+)\)", s)
        if not m:
            return None
        tz = ZoneInfo(m[7]); now = datetime.now(tz)
        h = int(m[4]) % 12 + (12 if m[6] == "pm" else 0)
        mon = datetime.strptime(m[1], "%b").month if m[1] else now.month
        t = datetime(int(m[3] or now.year), mon, int(m[2] or now.day), h, int(m[5] or 0), tzinfo=tz)
        if not m[1] and t < now:
            t += timedelta(days=1)  # A five-hour window can end just after midnight.
        elif t.timestamp() < now.timestamp() - 86400 and not m[3]:
            t = t.replace(year=now.year + 1)
        return t.timestamp()


def open_session_files(names, folder):
    """For quiet turns only, check whether the original app still has this log open."""
    files = {}
    prefix = os.path.normcase(os.path.join(HOME, folder, ""))
    try:
        for p in psutil.process_iter(["name"]):
            if (p.info["name"] or "").lower().removesuffix(".exe") not in names:
                continue
            try:
                started = p.create_time()
                for f in p.open_files():
                    path = os.path.normcase(f.path)
                    if path.startswith(prefix):
                        files[path] = min(started, files.get(path, started))
            except (OSError, psutil.Error):
                pass
    except (OSError, psutil.Error):
        pass  # Process inspection is optional.
    return files


class Codex:
    MARKERS = {"task_started", "task_complete", "turn_aborted", "turn_failed", "task_failed"}
    TAIL = 3_000_000

    def __init__(self):
        self.cache, self.limits, self.read_at = {}, {}, 0

    @staticmethod
    def marker_time(d):
        # A restored log can have today's envelope timestamp on every old event.
        p = d["payload"]
        when = p.get("started_at" if p["type"] == "task_started" else "completed_at")
        return when if isinstance(when, (float, int)) and when > 0 else stamp(d)

    def parse(self, path):
        with open(path, encoding="utf-8") as f:
            meta = json.loads(f.readline()).get("payload") or {}
        # Review workers and subagents have their own logs. They aren't separate user threads.
        if (not isinstance(meta.get("source"), str) or meta["source"] == "subagent" or
                meta.get("thread_source") in ("guardian_review", "subagent")):
            return None
        r = {"id": meta.get("id") or path, "cwd": meta.get("cwd") or "", "working": None,
             "source": "CLI" if meta["source"] == "cli" else ""}
        for d in tail_json(path, self.TAIL):
            if not isinstance(d, dict) or not isinstance(d.get("payload"), dict):
                continue
            p = d["payload"]
            t = p.get("type") if d.get("type") == "event_msg" else d.get("type")
            if t == "response_item" and p.get("type") == "configuration_update":
                continue
            if "cue" not in r and r["working"] is None:
                if t == "response_item" and p.get("type") in ("function_call", "custom_tool_call", "web_search_call"):
                    op = office.tool_cue(p.get("name") or p["type"], p.get("arguments", p.get("input")))
                    r["cue"] = op, stamp(d)
                elif t in ("exec_command_begin", "patch_apply_begin", "web_search_begin"):
                    r["cue"] = office.tool_cue("web_search" if t == "web_search_begin" else t, p), stamp(d)
            if "at" not in r and t in ("item_completed", "response_item", "agent_message", "agent_reasoning", "user_message") and stamp(d):
                r["at"] = stamp(d)
            if t in self.MARKERS and r["working"] is None and self.marker_time(d):
                r["failed"] = t in ("turn_failed", "task_failed")
                r["working"], r["end"] = t == "task_started", "done" if t == "task_complete" else None
                r["turn"] = p.get("turn_id")
                if r["working"]:
                    r["start"] = self.marker_time(d)
                # Settings edits and token refreshes must not replay a completion.
                if not r["working"] or "at" not in r:
                    r["at"] = self.marker_time(d)
            elif t == "turn_context" and "model" not in r:
                # Do not use an earlier turn's model while the current one
                # is still starting, even when both contexts are in the tail.
                if not r["working"] or (r.get("turn") and p.get("turn_id") == r["turn"]):
                    r["model"], r["model_turn"] = p.get("model"), p.get("turn_id")
            elif t == "token_count":
                info = p.get("info") or {}
                used = (info.get("last_token_usage") or {}).get("total_tokens")
                if "ctx" not in r and isinstance(used, int):
                    r["ctx"], r["win"] = used, info.get("model_context_window") or 0
                rl = p.get("rate_limits")
                if "rl" not in r and isinstance(rl, dict) and rl.get("limit_id") in (None, "codex"):
                    r["rl"] = (stamp(d), rl)
            if {"ctx", "model", "rl"} <= r.keys() and r["working"] is not None:
                break
        return r

    def older_marker(self, path, s, indexed_turn=None):
        """A large tool result can push both the marker and model out of the tail.

        For an indexed turn, only look for its explicit model and bound the
        extra read. Otherwise use the same scan that recovers the real marker.
        """
        with open(path, "rb") as f:
            pos, carry = f.seek(0, 2), b""
            limit = max(0, pos - 16_000_000) if indexed_turn else 0
            while pos > limit:
                n = min(256 * 1024, pos)
                pos -= n
                f.seek(pos)
                lines = f.read(n).split(b"\n")
                lines[-1] += carry
                carry = lines[0][:self.TAIL] if pos else b""
                for line in reversed(lines[1:] if pos else lines):
                    if b'"event_msg"' not in line and b'"turn_context"' not in line:
                        continue
                    try:
                        d = json.loads(line)
                        p = d.get("payload") or {}
                        kind = p.get("type")
                        if d.get("type") == "turn_context" and "model" not in s:
                            if indexed_turn and p.get("turn_id") != indexed_turn:
                                return None, 0
                            s["model"], s["model_turn"] = p.get("model"), p.get("turn_id")
                            if indexed_turn:
                                return None, 0
                        if d.get("type") == "event_msg" and kind in self.MARKERS and self.marker_time(d):
                            if not indexed_turn:
                                s["turn"] = p.get("turn_id")
                            return kind, self.marker_time(d)
                    except (ValueError, AttributeError, TypeError):
                        continue
        return None, 0

    @staticmethod
    def history():
        # Read only the indexed turn state. Do not copy the (potentially gigabyte-sized)
        # item history, and never create a database on an older Codex installation.
        path = Path(HOME) / ".codex" / "thread_history_1.sqlite"
        try:
            if path.is_file():
                return sqlite3.connect(path.as_uri() + "?mode=ro", uri=True, timeout=0.025)
        except (OSError, sqlite3.Error, ValueError):
            pass
        return None

    @staticmethod
    def indexed_turn(db, s, size):
        # The index can lag the log. Never let an older turn override a new one.
        row = db.execute("""SELECT t.turn_id, t.status, t.started_at, t.completed_at
            FROM thread_turns t JOIN thread_history_projection_state p USING(thread_id)
            WHERE t.thread_id = ? AND p.next_rollout_byte_offset = ?
            ORDER BY t.rollout_ordinal DESC LIMIT 1""", (s["id"], size)).fetchone()
        if row and (not s.get("turn") or row[0] == s["turn"]):
            return row

    def activity(self, path, size, s, turn):
        at = s.get("at", 0)
        if turn:
            _, status, start, finish = turn
            if status == "inProgress":
                if turn[0] and "model" not in s and size > self.TAIL and s.get("checked_model") != turn[0]:
                    self.older_marker(path, s, turn[0])
                    s["checked_model"] = turn[0]
                return max(at, start or 0), True, None
            if status in ("completed", "failed", "interrupted"):
                return finish or at or start or 0, False, "done" if status == "completed" else None
        if s["working"] is None and size > self.TAIL:
            if "older" not in s:
                s["older"] = self.older_marker(path, s)
            kind, marker_at = s["older"]
            if marker_at and (kind != "task_started" or not at):
                at = marker_at
            return at, kind == "task_started", "done" if kind == "task_complete" else None
        return at, s["working"], s.get("end")

    @staticmethod
    def project_names(chats):
        """Use Codex's display names, including custom project names for folders.
        The threads.title column often contains the first prompt. Never select it.
        """
        path = Path(HOME) / ".codex" / "state_5.sqlite"
        try:
            if not chats or not path.is_file():
                return
            with closing(sqlite3.connect(path.as_uri() + "?mode=ro", uri=True, timeout=0.025)) as db:
                projects = dict(db.execute("SELECT id, name FROM projects WHERE name <> ''"))
                roots = {os.path.normcase(os.path.normpath(root)): projects[pid]
                         for pid, root in db.execute("SELECT project_id, path FROM project_roots")
                         if pid in projects and root}
                for cid, s in chats.items():
                    row = db.execute("SELECT name, project_id, cwd FROM threads WHERE id = ?", (cid,)).fetchone()
                    if not row:
                        continue
                    name, pid, cwd = row
                    s["thread"] = name or s["thread"]
                    root = os.path.normcase(os.path.normpath(cwd or ""))
                    label = projects.get(pid) or roots.get(root)
                    if label:
                        s["project"] = folder(label)
        except (sqlite3.Error, OSError, TypeError, ValueError):
            pass  # Older apps still have the session index and working folder.

    def sessions(self):
        names = {}
        try:
            with open(f"{HOME}/.codex/session_index.jsonl", encoding="utf-8") as f:
                for line in f:
                    try:
                        d = json.loads(line)
                        names[d["id"]] = d["thread_name"]
                    except (ValueError, KeyError, TypeError):
                        continue
        except (OSError, ValueError):
            pass
        now, out, seen, best = time.time(), {}, {}, (self.read_at, None)
        db, writers = self.history(), None
        try:
            for _, path in recent(f"{glob.escape(HOME)}/.codex/sessions/*/*/*/*.jsonl"):
                try:
                    stat = os.stat(path)
                    key = (stat.st_mtime_ns, stat.st_size, stat.st_ino)
                    c = self.cache.get(path)
                    if not c or c[0] != key:
                        c = (key, self.parse(path))
                    seen[path], s = c, c[1]
                    if not s:
                        continue
                    if s.get("rl") and s["rl"][0] > best[0]:
                        best = s["rl"]
                    turn = None
                    if db is not None:
                        try:
                            turn = self.indexed_turn(db, s, stat.st_size)
                        except sqlite3.Error:
                            db.close()
                            db = None
                    at, working, end = self.activity(path, stat.st_size, s, turn)
                    failed = turn[1] == "failed" if turn else s.get("failed", s.get("older", (None,))[0] in ("turn_failed", "task_failed"))
                    if not at or now - at >= RECENT:
                        continue
                    if end and now - at >= 60:
                        end = None  # Don't alert on a turn that finished while the computer slept.
                    mood = mood_of(working, now - at, end)
                    if working and mood != WORKING and turn and turn[1] == "inProgress":
                        if writers is None:
                            writers = open_session_files({"codex"}, ".codex/sessions")
                        if writers.get(os.path.normcase(path), float("inf")) <= at + 1:
                            mood = WORKING
                    turn_id = turn[0] if turn else s.get("turn")
                    label = s.get("model")
                    if working and turn_id and s.get("model_turn") and s["model_turn"] != turn_id:
                        label = None
                    model = re.sub(r"^Gpt", "GPT", (label or "Codex").replace("-", " ").title())
                    cid = s["id"]
                    if cid in out and (at, not working) <= (out[cid]["at"], not out[cid]["busy"]):
                        continue
                    out[cid] = {"a": 1, "id": f"codex:{cid}", "busy": mood == WORKING, "end": end, "at": at, "m": mood,
                                "failed": failed, "cue": s.get("cue") if not turn or turn_id == s.get("turn") else None,
                                "project": folder(s["cwd"]), "thread": names.get(cid), "source": s["source"],
                                "start": turn[2] if turn else s.get("start") or s.get("older", (None, 0))[1],
                                "ctx": s.get("ctx", -1), "win": s.get("win", 0), "model": model,
                                "t": names.get(cid) or os.path.basename(s["cwd"]) or "Codex chat",
                                "u": f"{model} \u00b7 {os.path.basename(s['cwd'])}"}
                except (OSError, ValueError, KeyError, TypeError, AttributeError, OverflowError):
                    continue  # A file may have just been created or archived during this scan.
        finally:
            if db is not None:
                db.close()
        self.cache = seen
        if best[1]:
            limits, spans = {"h5": (NONE, None), "wk": (NONE, None)}, {}
            for w in (best[1].get("primary"), best[1].get("secondary")):
                if isinstance(w, dict) and isinstance(w.get("window_minutes"), (int, float)) and isinstance(w.get("used_percent"), (int, float)):
                    key = "h5" if w["window_minutes"] <= 1440 else "wk"
                    limits[key] = (round(w["used_percent"]), w.get("resets_at"))
                    spans[key] = w["window_minutes"] * 60
            self.read_at, self.limits, self.spans = best[0], limits, spans
        self.project_names(out)
        return sorted(out.values(), key=lambda s: -s["at"])


def proto(b, depth=0):
    """Walk an undocumented protobuf message, yielding (field path, number or text)."""
    def varint(i):
        v = s = 0
        while True:
            c = b[i]; i += 1; v |= (c & 127) << s; s += 7
            if c < 128:
                return v, i
    out, i = [], 0
    while i < len(b):
        k, i = varint(i)
        f, w = k >> 3, k & 7
        if w == 0:
            v, i = varint(i); out.append(((f,), v))
        elif w in (1, 5):
            i += 8 if w == 1 else 4
        elif w == 2 and f:
            n, i = varint(i)
            if i + n > len(b):
                raise ValueError("not a message")
            x = b[i:i + n]; i += n
            out.append(((f,), x))
            if depth < 3 and n > 1:
                try:
                    out += [((f,) + p, v) for p, v in proto(x, depth + 1)]
                except (ValueError, IndexError):
                    pass
        else:
            raise ValueError("not a message")
    return out


def copy_db(src, dst):
    for x in ("", "-wal"):
        if os.path.exists(src + x):
            shutil.copyfile(src + x, dst + x)


def db_key(path):
    # Both the main file and the write-ahead log can change independently.
    key = []
    for p in (path, path + "-wal"):
        try:
            st = os.stat(p)
            key.append((p, st.st_mtime_ns, st.st_size, st.st_ino))
        except OSError:
            if p == path:
                return []
    return key


class Gemini:
    ROOTS = ("antigravity", "antigravity-cli")
    STOPPED = {"CANCELLED", "CANCELED", "ABORTED", "ERROR", "FAILED", "STOPPED", "KILLED"}

    def __init__(self):
        self.running, self.finished, self.latest = {}, {}, {}
        self.workspaces = {}
        self.rows, self.key, self.limits, self.read_at, self.cache = [], None, {}, 0, {}
        self.checked, self.scan_number = {}, 0

    def chat_dbs(self, cid):
        if not re.fullmatch(r"[\w-]+", cid):
            return []
        return [f"{HOME}/.gemini/{root}/conversations/{cid}.db" for root in self.ROOTS]

    def context(self, cid):
        """(tokens used, window, model) from a chat's newest step, or (-1, 0, "Antigravity")."""
        res = (-1, 0, "Antigravity")
        options = [db_key(path) for path in self.chat_dbs(cid)]
        key = max(options, key=lambda option: max((k[1] for k in option), default=0), default=[])
        if not key:
            return res
        if self.cache.get(cid, (None,))[0] != key:
            try:
                with tempfile.TemporaryDirectory() as d:
                    copy_db(key[0][0], f"{d}/c.db")
                    with closing(sqlite3.connect(f"{d}/c.db")) as c:
                        row = c.execute("select data from gen_metadata order by idx desc limit 1").fetchone()
                got = {}
                for path, v in proto(row[0]) if row else []:
                    got.setdefault(path, v)
                used, win, name = got.get((1, 9, 10, 1)), got.get((1, 9, 10, 4)), got.get((1, 21), b"")
                # A model label can arrive before the token counters.
                if isinstance(name, bytes):
                    label = re.sub(r"^Gemini ", "", name.decode("utf-8", "ignore"))
                    if label and len(label) <= 96 and label.isprintable():
                        res = (-1, 0, label)
                if isinstance(used, int) and isinstance(win, int) and 0 < used <= win and 8000 <= win <= 20_000_000:
                    res = (used, win, res[2])
            except (sqlite3.Error, ValueError, IndexError, AttributeError, OSError, TypeError):
                pass
            self.cache[cid] = (key, res)
        return self.cache[cid][1]

    @staticmethod
    def timestamp(when):
        d = datetime.fromisoformat(str(when).replace(" +", "+").replace("Z", "+00:00"))
        return (d if d.tzinfo else d.replace(tzinfo=timezone.utc)).timestamp()

    @staticmethod
    def read_rows(path):
        # The CLI and app have different schema versions. Only parentage identifies
        # child conversations reliably (the CLI can label even roots non_top_level).
        with tempfile.TemporaryDirectory() as d:
            copy_db(path, f"{d}/summary.db")
            with closing(sqlite3.connect(f"{d}/summary.db")) as c:
                cols = {row[1] for row in c.execute("PRAGMA table_info(conversation_summaries)")}
                fields = ["conversation_id", "title", "step_count", "last_modified_time", "status",
                          "not_fully_idle", "killed", "app_data_dir", "workspace_uris", "source"]
                select = ", ".join(name if name in cols else "NULL" for name in fields)
                where = ["coalesce(nesting_depth, 0) = 0"]
                if "parent_conversation_id" in cols:
                    where.append("coalesce(parent_conversation_id, '') = ''")
                return c.execute(f"SELECT {select} FROM conversation_summaries WHERE {' AND '.join(where)}").fetchall()

    def summaries(self):
        dbs = [f"{HOME}/.gemini/{root}/conversation_summaries.db" for root in self.ROOTS]
        key = [item for path in dbs for item in db_key(path)]
        if key == self.key:
            return self.rows
        rows, ranks, workspaces, now = {}, {}, {}, time.time()
        for root, path in zip(self.ROOTS, dbs):
            if not os.path.isfile(path):
                continue
            try:
                source = self.read_rows(path)
            except (OSError, sqlite3.Error) as e:
                log("could not read the Antigravity list:", root, type(e).__name__)
                key = None  # Retry even if the database hasn't changed.
                continue
            for cid, title, steps, when, status, busy, killed, origin, uris, kind in source:
                try:
                    at, steps = self.timestamp(when), int(steps or 0)
                except (ValueError, OverflowError, TypeError, OSError):
                    continue
                if not isinstance(cid, str) or not cid or now - at >= RECENT:
                    continue
                status = str(status).upper().removeprefix("CASCADE_RUN_STATUS_")
                if str(killed).lower() in ("1", "true"):
                    status = "KILLED"
                # The same ID often occurs in both lists. An older mirror must
                # never erase new work or bring back an already finished turn.
                owner = os.path.basename(os.path.normpath(str(origin))) == root
                rank = (at, status in self.STOPPED, owner, steps, status == "RUNNING")
                if cid not in ranks or rank > ranks[cid]:
                    ranks[cid] = rank
                    rows[cid] = (cid, title, steps, at, status, busy)
                    cli = folder(origin or root) == "antigravity-cli" or kind == "CORTEX_TRAJECTORY_SOURCE_CLI"
                    workspaces[cid] = (workspace_name(uris), "CLI" if cli else "Antigravity")
        # If a source disappears, don't revive a stale RUNNING mirror or
        # mistake its older IDLE record for a completion.
        for cid, rank in ranks.items():
            if rank[0] < self.latest.get(cid, 0):
                del rows[cid]
            else:
                self.latest[cid] = rank[0]
        self.latest = {cid: at for cid, at in self.latest.items() if now - at < RECENT}
        self.workspaces = workspaces
        self.rows, self.key = list(rows.values()), key
        return self.rows

    def sessions(self):
        now, out, running, finished = time.time(), [], {}, {}
        writers = None
        for cid, title, steps, at, status, busy in self.summaries():
            if now - at >= RECENT:
                continue
            active = status == "RUNNING" or str(busy).lower() in ("1", "true")
            working = active and status not in self.STOPPED and now - at < QUIET
            if status == "RUNNING" and not working:
                # Summaries can stall while steps continue in the individual chat.
                # Neither an open idle tab nor a recent file touch alone counts.
                if writers is None:
                    writers = open_session_files({"language_server", "agy", "antigravity"}, ".gemini")
                for path in self.chat_dbs(cid):
                    if writers.get(os.path.normcase(path), float("inf")) <= at + 1:
                        updated = max((k[1] / 1e9 for k in db_key(path)), default=0)
                        if now - updated < QUIET:
                            working = True
                            break
            if working:
                running[cid] = now
            elif not active and status in ("IDLE", "COMPLETED", "SUCCEEDED"):
                # A status change may reuse the last step timestamp. Time the
                # animation from observation, unless we missed it during sleep.
                if cid in self.running and now - self.running[cid] < 30:
                    finished[cid] = (at, now)
                elif cid in self.finished and self.finished[cid][0] == at:
                    finished[cid] = self.finished[cid]
            end = "done" if cid in finished else None
            if end:
                at = finished[cid][1]
            mood = WORKING if working else mood_of(False, now - at, end)
            project, source = self.workspaces.get(cid, ("", "Antigravity"))
            out.append({"a": 2, "id": cid, "busy": working, "end": end, "at": at, "m": mood,
                        "failed": status in ("ERROR", "FAILED"),
                        "project": project, "thread": title, "source": source,
                        "ctx": -1, "win": 0, "model": "Antigravity", "t": title or "Antigravity chat", "u": "", "steps": steps})
        self.running, self.finished = running, finished
        # Keep the seven-database budget. Always refresh the priority thread,
        # then rotate through other active roots, even beyond the Sessions page.
        ordered = sorted(out, key=session_order)
        targets = [s for i, s in enumerate(ordered) if i < 7 or s["m"] in (WORKING, WAITING)]
        self.scan_number += 1
        queue = targets[:1] + sorted(targets[1:], key=lambda s: self.checked.get(s["id"], 0))
        refresh = {s["id"] for s in queue[:7]}
        self.checked = {s["id"]: self.scan_number if s["id"] in refresh else self.checked.get(s["id"], 0)
                        for s in targets}
        for s in targets:
            cid = s["id"]
            if cid in refresh:
                s["ctx"], s["win"], s["model"] = self.context(cid)
            elif cid in self.cache:
                s["ctx"], s["win"], s["model"] = self.cache[cid][1]
            s["u"] = f"{s['model']} \u00b7 {s['steps']} steps"
        self.cache = {s["id"]: self.cache[s["id"]] for s in out if s["id"] in self.cache}
        return sorted(out, key=lambda s: -s["at"])

    def poll(self):
        exe = tool("agy")
        if not exe:
            return
        try:
            groups = json.loads(run(exe, "usage", "--json", timeout=45, cwd=tempfile.gettempdir()))["command"]["data"]["groups"]
            new = {}
            for b in next(g for g in groups if g["name"].startswith("Gemini"))["buckets"]:
                ts = datetime.fromisoformat(b["reset_time"].replace("Z", "+00:00")).timestamp() if b.get("reset_time") else None
                new["h5" if b["window"] == "5h" else "wk"] = (round(100 * (1 - b["remaining_fraction"])), ts)
            self.limits, self.read_at = new, time.time()
        except (ValueError, KeyError, TypeError, StopIteration):
            log("could not read Gemini's usage; keeping the last figures")


INBOX = len(NAMES)  # a separate view, never an agent index
ATTENTION = INBOX + 1
MAX_FINISHES = 64


class WorkHistory:
    """Access under Alerts.lock. Read receipts expire with the inbox, totals don't."""
    def __init__(self, path=None):
        self.path, self.totals, self.entries = path, [0] * len(NAMES), []
        self.news = office.Newsroom()
        if not path:
            return
        try:
            with open(path, encoding="utf-8") as f:
                data = json.load(f)
            totals, entries = data["totals"], data["entries"]
            if (not isinstance(totals, list) or len(totals) != len(NAMES) or
                    any(type(n) is not int or n < 0 for n in totals) or not isinstance(entries, list)):
                raise ValueError
            last = sum(totals) + 1
            for e in entries:
                if (type(e["a"]) is not int or not 0 <= e["a"] < len(NAMES) or
                        type(e["id"]) is not int or not 0 < e["id"] < last or
                        not re.fullmatch("[0-9a-f]{32}", e["chat"]) or type(e["at"]) is not int or
                        type(e["new"]) is not bool):
                    raise ValueError
                last = e["id"]
            self.totals, self.entries = totals, entries[:MAX_FINISHES]
            self.entries = [e for e in self.entries if time.time() - e["at"] < RECENT]
            self.news.restore(data, self.entries, totals, time.time())
        except FileNotFoundError:
            pass
        except (OSError, ValueError, KeyError, TypeError):
            log("Cannot read office history. Leaving it intact and keeping this run in memory.")
            self.path = None

    def save(self):
        if not self.path:
            return
        tmp = None
        try:
            with tempfile.NamedTemporaryFile(mode="w", encoding="utf-8", dir=os.path.dirname(self.path),
                                             prefix=".office-", delete=False) as f:
                tmp = f.name
                json.dump({"totals": self.totals, "entries": self.entries,
                           "days": self.news.days, "styles": self.news.styles}, f)
            os.replace(tmp, self.path)
        except OSError as e:
            log("Cannot save office history:", type(e).__name__)
            if tmp:
                try:
                    os.unlink(tmp)
                except OSError:
                    pass

    def trim(self, now):
        remaining = [e for e in self.entries if now - e["at"] < RECENT]
        if self.news.trim(now) or len(remaining) != len(self.entries):
            self.entries = remaining
            self.save()

    def finish(self, s, now):
        a = s["a"]
        self.totals[a] += 1
        event = sum(self.totals)
        self.entries.insert(0, {"a": a, "id": event, "chat": fingerprint(a, s["id"]), "at": int(now), "new": True})
        self.news.finish(self.entries[0], self.totals[a])
        del self.entries[MAX_FINISHES:]
        self.save()
        return event

    def read(self, event, through=False):
        changed = False
        for e in self.entries:
            if e["new"] and (e["id"] == event or (through and e["id"] < event)):
                e["new"], changed = False, True
        if changed:
            self.save()


def attention_items(sessions, cols, build, now):
    """Collect every agent before the Sessions cutoff. Silence never implies a failure."""
    items = []
    for chats in sessions:
        for s in chats:
            age = now - s["at"]
            if s["m"] == WAITING:
                kind = 1
            elif s.get("failed") and not s["busy"] and 0 <= age < 86400:
                kind = 2
            elif s["m"] == WORKING and age >= office.QUIET_SECONDS:
                kind = 4
            else:
                continue
            a = s["a"]
            items.append((kind, s["at"], a, s, {"p": clean(s.get("project"), 64) or NAMES[a],
                          "t": clean(s.get("thread") or s.get("t"), 90) or "Untitled thread",
                          "g": ago(max(0, age)), "src": NAMES[a]}))
    if build["s"] == office.BROKEN:
        items.append((3, now, 0, None, {"p": build["repo"], "t": build.get("job") or build["flow"],
                                        "key": build["key"], "src": "GitHub", "g": "Open"}))
    for a, col in enumerate(cols):
        for k, label in (("h5", "5-hour"), ("wk", "Weekly")):
            used, forecasted = col.get(k, NONE), col.get(k + "f", 0)
            if used < 90 and forecasted >= 0:
                continue
            msg = f"{label} limit at {used}%"
            if forecasted < 0 and used < 100:
                msg += " - full in ~" + duration(-forecasted * 60)
            items.append((5, -used, a, None, {"p": NAMES[a], "t": msg, "g": "View", "src": "Usage"}))
    return sorted(items, key=lambda item: item[:3])


def attention_page(items, request, target):
    _, _, page, token = request
    page = min(page, max(0, (len(items) - 1) // THREAD_ROWS))
    rows = []
    for kind, _, agent, chat, row in items[page * THREAD_ROWS:(page+1) * THREAD_ROWS]:
        if chat:
            row.update(target(agent, chat))
        rows.append(dict(row, a=agent, reason=kind))
    return {"a": ATTENTION, "tab": 0, "p": page, "id": token, "active": len(items), "rows": rows}


def inbox_page(entries, sessions, request, now, target):
    _, tab, page, token = request
    unread = [e for e in entries if e["new"]]
    selected = unread if tab else entries
    page = min(page, max(0, (len(selected) - 1) // THREAD_ROWS))
    by_chat = {fingerprint(a, s["id"]): s for a, chats in enumerate(sessions) for s in chats if "id" in s}
    rows = []
    for e in selected[page * THREAD_ROWS:(page + 1) * THREAD_ROWS]:
        a = e["a"]
        s = by_chat.get(e["chat"], {})
        title = clean(s.get("thread"), 128) or (f"Untitled thread · {e['chat'][:5].upper()}" if s else "Thread no longer available")
        rows.append({**target(a, s, e["id"]), "a": a, "new": int(e["new"]), "m": FINISHED,
                     "p": clean(s.get("project"), 64) or NAMES[a], "t": title,
                     "src": NAMES[a] if s.get("project") else "", "g": ago(max(0, now - e["at"]))})
    return {"a": INBOX, "tab": tab, "p": page, "id": token, "active": len(entries), "recent": len(unread),
            "through": entries[0]["id"] if entries else 0, "rows": rows}


UUID_TEXT = r"[0-9a-fA-F]{8}-(?:[0-9a-fA-F]{4}-){3}[0-9a-fA-F]{12}"


def thread_url(agent, chat):
    """Only the bridge can construct a URL, exclusively from local records."""
    if agent == 1:
        cid = str(chat.get("id", ""))
        if re.fullmatch("codex:" + UUID_TEXT, cid):
            return "codex://threads/" + cid[6:]
    if agent == 0 and MAC:
        cid = chat.get("desktop_id")
        if isinstance(cid, str) and re.fullmatch("local_" + UUID_TEXT, cid):
            return "claude://code/" + cid
    return None


def open_chat(computer, agent, chat):
    url = thread_url(agent, chat)
    if url:
        try:
            if MAC:
                apps = ("ChatGPT", "Codex") if agent == 1 else ("Claude",)
                for app in apps:
                    if subprocess.run(["/usr/bin/open", "-a", app, url], timeout=3, capture_output=True).returncode == 0:
                        return f"Opening {NAMES[agent]} thread", True
            elif sys.platform == "win32":
                os.startfile(url)
                return "Opening Codex thread", True
            elif pc.run("xdg-mime", "query", "default", "x-scheme-handler/codex") and pc.run("xdg-open", url) is not None:
                return "Opening Codex thread", True
        except (OSError, subprocess.TimeoutExpired):
            pass
    return computer.handle({"cmd": "app", "name": APPS[agent]})


class TapTargets:
    """Short, opaque handles for one display. A recycled row number is never a destination."""
    def __init__(self):
        self.serial, self.keys, self.visible = uuid.uuid4().int & 0x7fffffff, {}, {}

    def begin(self):
        self.visible = {}

    def add(self, agent, chat, event=0):
        # Preserve identity across pagination, without retaining sidebar names.
        identity = fingerprint(agent, chat.get("id")), event
        key = self.keys.pop(identity, None)
        if not key:
            self.serial = self.serial % 0x7fffffff + 1
            key = self.serial
        if len(self.keys) >= 4096:
            del self.keys[next(iter(self.keys))]
        self.keys[identity] = key
        self.visible[key] = agent, chat, event
        return {"key": key, "exact": 1} if thread_url(agent, chat) else {"key": key}


class Alerts:
    """Notices the moment a chat finishes or asks something. What was already so when the bridge started doesn't count."""
    def __init__(self, path=None):
        self.since, self.asked, self.active, self.n, self.started = {}, {}, [], 0, False
        self.lock = threading.Lock()
        self.history = WorkHistory(path)

    def add(self, s, kind, now, event=0):
        self.n += 1
        self.active.append({"id": self.n, "chat": (s["a"], s["id"]), "a": s["a"], "k": kind,
                            "t": s["t"], "made": now, "shown": None, "target": s, "event": event})

    def scan(self, chats, now=None):
        now, cfg = now or time.time(), load_config()
        with self.lock:
            self.history.trim(now)
            state = {(s["a"], s["id"]): "busy" if s["busy"] else s["end"] for s in chats}
            # An alert is over once its chat has moved on.
            self.active = [x for x in self.active if state.get(x["chat"]) == x["k"]]
            for s in chats:
                i, t = (s["a"], s["id"]), None
                if s["busy"]:
                    self.since.setdefault(i, now)
                else:
                    t = self.since.pop(i, None)
                if state[i] == "ask":
                    if self.asked.get(i) != s["at"] and self.started and cfg.get("alert_needs_input", True):
                        self.add(s, "ask", now)
                    self.asked[i] = s["at"]
                elif state[i] == "done" and t is not None:
                    event = self.history.finish(s, now)
                    if now - t >= cfg.get("alert_after_seconds", 20) and cfg.get("alert_finished", True):
                        self.add(s, "done", now, event)
            self.since = {i: t for i, t in self.since.items() if i in state}
            self.asked = {i: t for i, t in self.asked.items() if i in state}
            self.started = True

    def current(self, now=None):
        """The one to show: a question first, then the oldest. "Finished" goes away by itself after 15 seconds."""
        now = now or time.time()
        with self.lock:
            self.active = [x for x in self.active if now - x["made"] < (1800 if x["k"] == "ask" else 60) and
                           not (x["k"] == "done" and x["shown"] and now - x["shown"] > 15)]
            x = min(self.active, key=lambda x: (x["k"] != "ask", x["id"]), default=None)
            if x:
                x["shown"] = x["shown"] or now
            return {"id": x["id"], "a": x["a"], "k": int(x["k"] == "ask"), "t": clean(x["t"], 63)} if x else None

    def take(self, n):
        with self.lock:
            x = next((x for x in self.active if type(n) is int and x["id"] == n), None)
            self.active = [y for y in self.active if y is not x]
            return x

    def dismiss(self, n):
        """Which agent it was about, or None if it's already gone."""
        x = self.take(n)
        return x and x["a"]


class AI:
    def __init__(self, history_path=None):
        self.alerts = Alerts(history_path)
        self.taps = TapTargets()
        self.builds = office.BuildWatch(clean)
        self.office = OfficeSeats()
        self.desktop = ClaudeDesktop() if MAC else None
        self.src, self.all, self.shown = [Claude(), Codex(), Gemini()], [[], [], []], []
        self.lock = threading.Lock()
        self.found = [time.monotonic() if installed(i) else -100 for i in range(3)]  # when each agent was last seen; this clock stops while the Mac sleeps

    def present(self, i):
        """Recent chats count too, for an agent installed somewhere unusual. The minute's grace covers an app being updated."""
        return bool(self.all[i]) or time.monotonic() - self.found[i] < 60

    def scan(self):
        for i, s in enumerate(self.src):
            if installed(i):
                self.found[i] = time.monotonic()
            try:
                ss = s.sessions()
                with self.lock:
                    self.all[i] = ss
            except Exception as e:
                log("could not scan", NAMES[i], repr(e))
        self.alerts.scan([s for ss in self.all for s in ss])
        return {}

    def poll(self):
        for i in (0, 2):
            try:
                self.src[i].poll()
            except Exception as e:  # trouble with one agent mustn't stop the other
                log("could not read the limits for", NAMES[i], repr(e))
        return {}

    def limit(self, i, key):
        s = self.src[i]
        pct, ts = s.limits.get(key, (UNKNOWN, None))
        # A reset that has passed, or a poll that has failed for an hour, makes the figure untrue.
        if pct >= 0 and ((ts and ts < time.time()) or (i != 1 and time.time() - s.read_at > 3600)):
            return UNKNOWN, ""
        return pct, until(ts) if ts and pct >= 0 else ""

    def shown_app(self, idx):
        with self.lock:
            return APPS[self.shown[idx]["a"]] if 0 <= idx < len(self.shown) else None

    def snapshot(self, request=None):
        now = time.time()
        with self.lock:
            all_ss = [list(ss) for ss in self.all]
        with self.alerts.lock:
            entries = [dict(e) for e in self.alerts.history.entries]
            totals = self.alerts.history.totals.copy()
            since = self.alerts.since.copy()
            styles = self.alerts.history.news.styles.copy()
            paper = self.alerts.history.news.paper(all_ss, now, clean) if not request else None
        self.taps.begin()
        limited = self.desktop and self.desktop.merge(all_ss[0], now)
        cols = []
        tasks = {}
        for i in range(3):
            ss = all_ss[i]
            if not ss and not self.present(i):  # "off" hides it; the rest is for boards with firmware older than 1.2
                cols.append({"off": 1, "m": ASLEEP, "s": "Not installed", "md": "", "c": -1, "w": -1, "n": "",
                             "h5": NONE, "h5r": "", "wk": NONE, "wkr": ""})
                continue
            d = {"m": ASLEEP, "s": "No recent chats", "md": "", "c": -1, "w": -1, "n": "context not\navailable" if ss else "no recent\nchats"}
            if ss:
                s = min(ss, key=session_order)
                tasks[i] = s
                d.update(activity(ss))
                if office.current_cue(s, now) == office.FAILED:
                    d["s"] = "Failed"
                d["md"] = clean(s["model"], 23)
            if i == 0 and limited and d["m"] in (IDLE, ASLEEP):
                d["s"] = "Code idle " + ago(time.time() - s["at"]) if ss and d["m"] == IDLE else "Code only"
            for k in ("h5", "wk"):
                d[k], d[k + "r"] = self.limit(i, k)
                src = self.src[i]
                span = getattr(src, "spans", {}).get(k, 18000 if k == "h5" else 604800)
                pace = forecast(d[k], src.limits.get(k, (None, None))[1], span, src.read_at, now)
                if pace:
                    d[k + "f"] = pace
            cols.append(d)
        rows = sorted((s for ss in all_ss for s in ss), key=session_order)[:7]
        ses = [{"a": s["a"], "m": s["m"], "p": round(100 * s["ctx"] / s["win"]) if s["ctx"] >= 0 and s["win"] else -1,
                "c": round(s["ctx"] / 1000) if s["ctx"] >= 0 else -1, "t": clean(s["t"], 63), "u": clean(s["u"], 47),
                "g": "Failed" if office.current_cue(s, now) == office.FAILED else ago(now - s["at"]),
                **self.taps.add(s["a"], s)} for s in rows]
        with self.lock:
            self.shown = rows
            seats, guests = self.office.arrange(cols, all_ss, tasks)
        al = self.alerts.current()
        result = {"ai": cols, "ses": ses, "browse": 1, "wins": totals, "unread": sum(e["new"] for e in entries)}
        cfg = load_config()
        build = self.builds.snapshot(cfg)
        items = attention_items(all_ss, cols, build, now)
        season, weather = office.scenery(now, cfg)
        result.update(styles=styles, gh=build, due=len(items), season=season, weather=weather)
        if paper:
            result["paper"] = paper
        bubbles = []
        for i, s in tasks.items():
            op = office.current_cue(s, now)
            if s["m"] not in (WORKING, WAITING, FINISHED) and op != office.FAILED:
                continue
            a = s["a"]
            start = s.get("start") or since.get((a, s.get("id")))
            if s["m"] == WORKING:
                age = ago(now - start) if isinstance(start, (float, int)) and 0 < start <= now else "Live"
            else:
                age = "Ask" if s["m"] == WAITING else "Failed" if op == office.FAILED else "Done"
            bubbles.append({"i": i, "a": a, "p": clean(s.get("project") or s.get("source") or NAMES[a], 31),
                            "t": clean(s.get("thread"), 47) or cols[a]["s"], "g": age, "op": op, **self.taps.add(a, s)})
        if bubbles:
            result["tasks"] = bubbles
        if seats:
            result["seats"] = seats
        if al:
            result["al"] = al
        if request:
            who = request[0]
            if who == ATTENTION:
                result["view"] = attention_page(items, request, self.taps.add)
                return result
            if who == INBOX:
                result["view"] = inbox_page(entries, all_ss, request, now, self.taps.add)
                return result
            chats = all_ss[who]
            seat = None
            if len(request) == 5:
                seat = next((d["i"] for d in seats if d["a"] == who and d["r"] == request[4]), None)
                if seat is None:
                    return result  # Stale tap. Don't send a different occupant's names.
            if who == 0 and self.desktop and not request[1] and seat in (None, who):
                # Match the sidebar against *all* Code threads before filtering.
                chats = self.desktop.details(chats, time.time())
            multiple = len({model_name(s).casefold() for s in chats if model_name(s)}) > 1
            if seat is not None:
                chats = [s for s in chats if guests.get((who, model_name(s).casefold()), who) == seat]
            if multiple:
                chats = [dict(s, source=" · ".join(filter(None, (s.get("model"), s.get("source")))))
                         if model_name(s) else s for s in chats]
            result["view"] = thread_page(chats, request[:4], now, self.taps.add)
        return result


# ---------- Mac readings ----------
def top_apps():
    use = {} if MAC else pc.busiest()
    for line in run("ps", "-axo", "pcpu=,comm=").splitlines() if MAC else ():
        p = line.split(None, 1)
        if len(p) == 2:
            m = re.search(r"/([^/]+)\.app/", p[1])
            name = m[1] if m else os.path.basename(p[1])
            use[name] = use.get(name, 0) + float(p[0])
    n = psutil.cpu_count() or 1
    return {"top": [[clean(k, 27), round(v / n)] for k, v in sorted(use.items(), key=lambda x: -x[1])[:4]]}


def now_playing():
    try:
        d = json.loads(run("osascript", "-l", "JavaScript", "-e", NOW_PLAYING) or "{}") if MAC else pc.computer().now_playing()
    except ValueError:
        d = {}
    return {"mt": clean(d.get("mt"), 63), "ma": clean(d.get("ma") or d.get("ms"), 47), "mp": d.get("mp", 0)}


class Readings:
    """Slow readings run in background threads so the once-a-second stream stays steady."""
    def __init__(self, mac, history_path=None):
        self.data, self.mac, self.ai, self.net = {}, mac, AI(history_path), (time.time(), psutil.net_io_counters())
        self.lock = threading.Lock()
        psutil.cpu_percent()

    def update(self, d):
        if d:
            with self.lock:
                self.data |= d

    def start(self):
        threading.Thread(target=self.ai.builds.poll, args=(load_config, log), daemon=True).start()
        if self.ai.desktop:
            threading.Thread(target=self.ai.desktop.watch, daemon=True).start()
        for fn, every in ((self.mac.controls, 2), (now_playing, 3), (top_apps, 3), (self.ai.scan, 2), (self.ai.poll, USAGE_EVERY)):
            threading.Thread(target=self.loop, args=(fn, every), daemon=True).start()

    def loop(self, fn, every):
        while True:
            try:
                self.update(fn())
            except Exception as e:
                log("reading failed:", fn.__name__, repr(e))
            time.sleep(every)

    def snapshot(self, request=None):
        with self.lock:
            d = dict(self.data)
        now, vm, bat = datetime.now(), psutil.virtual_memory(), psutil.sensors_battery()
        t0, n0 = self.net
        n1, t1 = psutil.net_io_counters(), time.time()
        self.net, dt = (t1, n1), max(t1 - t0, 0.05)
        return ({} if MAC else {"pc": 1}) | {"dim": night_level(now), "time": now.strftime("%H:%M"), "date": f"{now:%A} {now.day} {now:%B}", **self.ai.snapshot(request),
                "mac": {"cpu": round(psutil.cpu_percent()), "ram": round(vm.percent),
                        "rt": f"{(vm.total - vm.available) / 2**30:.1f} of {vm.total / 2**30:.0f} GB",
                        "dsk": round(psutil.disk_usage("/System/Volumes/Data" if MAC else os.path.splitdrive(HOME)[0] + "/").percent),
                        "bat": round(bat.percent) if bat else 100, "ac": int(bat.power_plugged) if bat else 1,
                        "up": round(max(0, n1.bytes_sent - n0.bytes_sent) / dt / 1024),
                        "dn": round(max(0, n1.bytes_recv - n0.bytes_recv) / dt / 1024), "top": d.get("top", [])},
                "ctl": {"vol": d.get("vol", 0), "mic": d.get("mic", 0), "mut": int(d.get("mut", 0)), "mm": int(d.get("mm", 0)),
                        "bri": d.get("bri", -1), "caf": int(self.mac.caffeinated()), "mp": d.get("mp", 0),
                        "mt": d.get("mt", ""), "ma": d.get("ma", "")}}


# ---------- link ----------
def find_port():
    return next((p.device for p in list_ports.comports() if (p.vid, p.pid) == (VID, PID)), None)


def open_port(dev, restart=False):
    s = serial.Serial()
    s.port, s.baudrate, s.timeout, s.write_timeout = dev, 115200, 0.05, 2
    # Both on = keep running. Both off makes the ESP32-S3's USB port restart the board.
    s.dtr = s.rts = not restart
    s.exclusive = True
    s.open()
    return s


def usb_reconnect():
    """Like unplugging and replugging, for when the USB link itself is stuck. Windows doesn't allow it."""
    if sys.platform == "win32":
        return
    import libusb_package, usb.core
    d = list(usb.core.find(find_all=True, idVendor=VID, idProduct=PID, backend=libusb_package.get_libusb1_backend()))
    if len(d) == 1:
        d[0].reset()


class Stuck(Exception):
    pass


# ---------- Bluetooth ----------
# Mac only for now. Off unless config.json has "bluetooth": true. The Mac then makes a random key and gives it to the board over the USB
# cable, once. After that the two find and recognise each other by radio with it; firmware/src/wireless.h has the details.
# The cable is always used when it's plugged in, and only the cable can carry new firmware or a new key.
KEY_FILE = os.path.join(HERE, ".bluetooth-key")
TO_BOARD, TO_MAC = "f1e1d04a-6b0c-4f53-9a55-0d2c5e1b7a01", "f1e1d04a-6b0c-4f53-9a55-0d2c5e1b7a02"


def load_key():
    try:
        with open(KEY_FILE) as f:
            k = bytes.fromhex(f.read().strip())
        return k if len(k) == 32 else None
    except (OSError, ValueError):
        return None


def make_key():
    k = os.urandom(32)
    with open(os.open(KEY_FILE, os.O_WRONLY | os.O_CREAT | os.O_TRUNC, 0o600), "w") as f:
        f.write(k.hex())
    return k


def sign(key, label, data=b""):
    return hmac.digest(key, label.encode() + data, "sha256")


def board_id(key):
    """What the board with this key advertises."""
    return str(uuid.UUID(bytes=sign(key, "field04 id")[:16]))


class Untrusted(Exception):
    pass


class Private:
    """The Mac's side of the encrypted conversation in firmware/src/wireless.h."""
    def __init__(self, key):
        self.key, self.mine, self.keys = key, os.urandom(16), None
        self.buf, self.sent, self.got = b"", 0, 0

    def hello(self):
        return b"\1" + self.mine

    def feed(self, chunk):
        """Takes one chunk. Returns a complete message, b"" once the board has proved itself, or None."""
        self.buf += chunk[1:]
        if len(self.buf) > 9000 or chunk[:1] not in (b"\0", b"\1"):
            raise Untrusted("it sent something unreadable")
        if chunk[0] == 0:
            return None
        from Crypto.Cipher import AES
        b, self.buf = self.buf, b""
        if not self.keys:
            both = self.mine + b[1:17]
            if len(b) != 49 or b[0] != 2 or not hmac.compare_digest(b[17:], sign(self.key, "field04 board", both)):
                raise Untrusted("it doesn't have this Mac's key")
            self.keys = sign(self.key, "field04 to board", both), sign(self.key, "field04 to mac", both)
            return b""
        c = AES.new(self.keys[1], AES.MODE_GCM, nonce=self.got.to_bytes(12, "big")); self.got += 1
        try:
            return c.decrypt_and_verify(b[:-16], b[-16:])
        except ValueError:
            raise Untrusted("a message was damaged") from None

    def seal(self, b):
        from Crypto.Cipher import AES
        c = AES.new(self.keys[0], AES.MODE_GCM, nonce=self.sent.to_bytes(12, "big")); self.sent += 1
        return b"".join(c.encrypt_and_digest(b))


async def radio():
    """One Bluetooth connection, in a process of its own: stdin goes to the board, and what the board says to stdout."""
    from bleak import BleakClient, BleakScanner
    def out(b):
        sys.stdout.buffer.write(b + b"\n"); sys.stdout.buffer.flush()
    key, loop, inbox, gone = load_key(), asyncio.get_running_loop(), asyncio.Queue(), asyncio.Event()
    want, lines = board_id(key), asyncio.Queue()
    def reader():
        for line in sys.stdin.buffer:
            loop.call_soon_threadsafe(lines.put_nowait, line.rstrip(b"\n"))
        os._exit(0)  # the bridge has gone, or has finished with Bluetooth
    threading.Thread(target=reader, daemon=True).start()
    dev = None
    while not dev:
        dev = await BleakScanner.find_device_by_filter(lambda d, a: want in (u.lower() for u in a.service_uuids), timeout=30, service_uuids=[want])
    async with BleakClient(dev, disconnected_callback=lambda _: loop.call_soon_threadsafe(gone.set)) as c:
        p = Private(key)
        size = max(20, min(c.mtu_size - 3, 512)) - 1
        async def put(b):
            for i in range(0, len(b), size):
                await c.write_gatt_char(TO_BOARD, bytes([i + size >= len(b)]) + b[i:i + size], response=True)
        await c.start_notify(TO_MAC, lambda _, b: loop.call_soon_threadsafe(inbox.put_nowait, bytes(b)))
        await put(p.hello())
        async def receive():
            while True:
                m = p.feed(await inbox.get())
                if m == b"":
                    out(b'{"evt":"radio"}'); ready.set()
                elif m:
                    out(m)
        async def transmit():
            await asyncio.wait_for(ready.wait(), 10)
            while True:
                await put(p.seal(await lines.get()))
        ready = asyncio.Event()
        jobs = [asyncio.ensure_future(x) for x in (receive(), transmit(), gone.wait())]
        done, _ = await asyncio.wait(jobs, return_when=asyncio.FIRST_COMPLETED)
        for j in jobs:
            j.cancel()
        for j in done:
            j.result()


def radio_main():
    why = None
    try:
        asyncio.run(radio())
    except ImportError as e:
        why = f"a part is missing ({e.name}). Run the installer again, or: uv pip install bleak pycryptodome"
    except Untrusted as e:
        why = f"refused the board: {e}"
    except Exception as e:
        why = f"{e}" or type(e).__name__
    if why:
        print(json.dumps({"evt": "radio", "err": why}), flush=True)
    os._exit(0)  # a normal exit would trip over the thread that is still waiting for stdin


class RadioPort:
    """The Bluetooth process behind the few serial-port methods that Link uses. If macOS stops it, USB still works."""
    in_waiting, radio = 1, True

    def __init__(self):
        self.p = subprocess.Popen([sys.executable, os.path.abspath(__file__), "--radio"], stdin=subprocess.PIPE, stdout=subprocess.PIPE, bufsize=0)
        self.got, self.cond, self.ended = b"", threading.Condition(), False
        self.t = threading.Thread(target=self._collect, daemon=True); self.t.start()

    def _collect(self):
        while b := self.p.stdout.read(4096):
            with self.cond:
                self.got += b; self.cond.notify()
        with self.cond:
            self.ended = True; self.cond.notify()

    def state(self):
        """"up", "looking", or why it stopped."""
        with self.cond:
            first = self.got.split(b"\n", 1)[0] if b"\n" in self.got else b""
            if first:
                return json.loads(first).get("err") or "up"
            return f"it stopped (code {self.p.wait()})" if self.ended else "looking"

    def read(self, _):
        with self.cond:
            if not self.got and not self.ended:
                self.cond.wait(0.05)
            if not self.got and self.ended:
                raise serial.SerialException("Bluetooth connection lost")
            b, self.got = self.got, b""
            return b

    def write(self, b):
        try:
            self.p.stdin.write(b)
        except OSError:
            raise serial.SerialException("Bluetooth connection lost") from None

    def close(self):
        self.p.kill(); self.p.wait(); self.p.stdin.close(); self.t.join(); self.p.stdout.close()

    def __enter__(self):
        return self

    def __exit__(self, *_):
        self.close()


class Radio:
    """Decides when to look for the board by Bluetooth: it's turned on, this Mac has a key, and no cable is plugged in."""
    def __init__(self):
        self.port, self.next, self.fails, self.said = None, 0, 0, None

    def stop(self):
        if self.port:
            self.port.close(); self.port = None

    def poll(self):
        """The connected port, once there is one."""
        if not MAC or load_config().get("bluetooth") is not True or not load_key():
            return self.stop()
        if not self.port:
            if time.time() < self.next:
                return None
            self.port = RadioPort()
        s = self.port.state()
        if s == "up":
            self.fails, self.said = 0, None
            port, self.port = self.port, None
            return port
        if s != "looking":
            self.stop(); self.retry()
            if s != self.said:
                log("Bluetooth:", s); self.said = s

    def retry(self):
        self.fails += 1
        self.next = time.time() + min(60, 2 ** self.fails)


# ---------- board firmware ----------
# The installer puts the matching board firmware next to this file. A board with older firmware gets it over USB.
# Nothing is downloaded here, and a copy run from the source folder has no such file, so it leaves the board alone.
FIRMWARE = os.path.join(HERE, "field04-board.bin")
TRIES = os.path.join(HERE, ".board-update.json")  # so firmware that doesn't work isn't sent over and over


def version_of(name):
    """(1, 3) for "field04-ai 1.3", or None for anything else."""
    m = re.fullmatch(r"field04-ai (\d+)\.(\d+)", name or "")
    return (int(m[1]), int(m[2])) if m else None


def load_firmware(path):
    """(version, contents) of a complete, undamaged board firmware file, or None if there isn't one."""
    try:
        with open(path, "rb") as f:
            b = f.read()
    except FileNotFoundError:
        return None
    except OSError as e:
        return log("could not read the board firmware:", e)
    m = re.search(rb"\0(field04-ai \d+\.\d+)\0", b)
    # 0xE9 starts an ESP32 program, 9 is the ESP32-S3, and the last 32 bytes are the checksum of the rest.
    if len(b) < 1000 or b[0] != 0xE9 or b[12:14] != b"\x09\0" or not m or hashlib.sha256(b[:-32]).digest() != b[-32:]:
        return log("the board firmware file is damaged or isn't for this board, so it was not used:", path)
    return version_of(m[1].decode()), b


def tries(version, add=0):
    """How many times this version has been sent, after adding to it."""
    key = "%d.%d" % version
    try:
        with open(TRIES) as f:
            n = int(json.load(f).get(key, 0))
    except (OSError, ValueError, TypeError, AttributeError):
        n = 0
    if add:
        n += add
        with open(TRIES, "w") as f:
            json.dump({key: n}, f)
    return n


class UpdateFailed(Exception):
    pass


class Link:
    def __init__(self, port, mac, readings):
        self.s, self.mac, self.r = port, mac, readings
        self.buf, self.q, self.acked, self.bad, self.toast, self.dirty = b"", 0, 0, 0, {}, False
        self.quiet_until, self.last_ack = time.time() + 1.5, None
        self.fw, self.can_update, self.ota, self.checked = None, False, None, False
        self.told = 0
        self.thread_request = None
        self.thread_expiry = 0
        self.inbox_through = 0
        self.targets = {}
        self.build_key, self.last_prank = None, None
        self.radio, self.answered = getattr(port, "radio", False), 0
        self.bt, self.key_sent, self.key_ok, self.bt_told = None, 0, None, False

    def _refresh_media(self):
        time.sleep(0.25)
        try:
            self.r.update(now_playing())
            self.dirty = True
        except Exception:
            pass

    def send(self, d):
        self.q += 1
        def wire():
            return json.dumps({"q": self.q} | d, separators=(",", ":"), ensure_ascii=False).encode() + b"\n"
        packet = wire()
        # The same 8 KiB line limit applies to USB and Bluetooth. In extreme
        # escaped-text frames give the open drawer priority over background text.
        if "ai" in d and len(packet) > 8191:
            for row in d.get("ses", []):
                row["u"] = clean(row.get("u"), 18)
                row["t"] = clean(row.get("t"), 36)
            if "ctl" in d:
                d["ctl"].update(mt="", ma="")
            packet = wire()
            while len(packet) > 8191 and d.get("ses"):
                d["ses"].pop()
                packet = wire()
        try:
            self.s.write(packet)
        except serial.SerialTimeoutException:
            raise Stuck from None
        if self.last_ack is None:
            self.last_ack = time.time()

    def pump(self, seconds):
        end = time.time() + seconds
        while time.time() < end:
            self.buf += self.s.read(self.s.in_waiting or 1)
            while b"\n" in self.buf:
                line, self.buf = self.buf.split(b"\n", 1)
                self.line(line)
        if self.last_ack and time.time() - self.last_ack > 6:
            raise Stuck

    def navigate(self, command):
        """Only a visible handle can launch a chat. No IDs, paths or URLs from the board."""
        ai = self.r.ai
        inbox = (self.thread_request and self.thread_request[0] == INBOX and
                 self.thread_expiry > time.monotonic())
        if command["cmd"] == "seen":
            alert = ai.alerts.take(command.get("id"))
            if not alert or command.get("open") != 1:
                return
            agent, chat, event = alert["a"], alert["target"], alert["event"]
        elif command["cmd"] == "read" and "through" in command:
            through = command["through"]
            if inbox and type(through) is int and 0 < through <= self.inbox_through:
                with ai.alerts.lock:
                    ai.alerts.history.read(through, through=True)
            return
        else:
            key = command.get("key")
            if type(key) is not int or key not in self.targets:
                return "This thread has moved", False
            agent, chat, event = self.targets[key]
            if event and not inbox:
                return "Inbox has closed", False
        result = None
        if command["cmd"] != "read":
            result = open_chat(self.mac, agent, chat)
        if event and (not result or result[1]):
            with ai.alerts.lock:
                ai.alerts.history.read(event)
        return result

    def line(self, line):
        if line.startswith(b"ESP-ROM"):
            self.quiet_until = time.time() + 2  # starting up: data sent now can jam it
        try:
            m = json.loads(line)
        except ValueError:
            return
        if not isinstance(m, dict):
            return
        e = m.get("evt")
        if e == "ack":
            self.acked, self.last_ack = self.acked + 1, time.time()
            self.fw, self.can_update = version_of(m.get("fw")), bool(m.get("ota"))  # firmware before 1.3 says neither
            self.bt, self.answered = m.get("bt"), m.get("q", 0)  # firmware before 1.7 has no Bluetooth
        elif e == "key":
            self.key_ok = m.get("ok")
        elif e == "ota":
            self.ota, self.last_ack = m, time.time()
        elif e == "bad":
            self.bad += 1; self.answered = self.q; log("the board could not read a message:", m.get("why"))
        elif e == "boot":
            self.thread_request = None
            self.targets = {}
            self.build_key, self.last_prank = None, None
            log("board started:", m.get("fw")); self.quiet_until = time.time() + 0.5
        elif e == "prank":
            n = m.get("n")
            if type(n) is int and 0 < n <= 0x7fffffff and n != self.last_prank:
                self.last_prank = n
                with self.r.ai.alerts.lock:
                    history = self.r.ai.alerts.history
                    history.news.prank(time.time())
                    history.save()
                self.dirty = True
        elif e == "error":
            log("board error:", m.get("why"))
        elif m.get("cmd") == "style":
            a, style = m.get("a"), m.get("style")
            if type(a) is int and 0 <= a < len(NAMES) and type(style) is int:
                with self.r.ai.alerts.lock:
                    history = self.r.ai.alerts.history
                    if 0 <= style <= office.unlocked(history.totals[a]) + 1 and history.news.styles[a] != style:
                        history.news.styles[a] = style
                        history.save()
                        self.dirty = True
        elif m.get("cmd") == "build":
            key = m.get("key")
            if type(key) is int and self.build_key == key:
                message, ok = self.r.ai.builds.open(key, load_config())
            else:
                message, ok = "Build changed. Tap again", False
            self.toast, self.dirty = {"toast": message, "ok": ok}, True
        elif m.get("cmd") == "attention":
            page, token = m.get("p"), m.get("id")
            if type(page) is int and type(token) is int and 0 <= page <= 65535 and 1 <= token <= 65535:
                values = ATTENTION, 0, page, token
                self.dirty |= self.thread_request != values
                self.thread_request, self.thread_expiry = values, time.monotonic() + 12
        elif m.get("cmd") == "inbox":
            tab, page, token = (m.get(key) for key in ("tab", "p", "id"))
            if (all(type(x) is int for x in (tab, page, token)) and tab in (0, 1)
                    and 0 <= page < MAX_FINISHES // THREAD_ROWS and 1 <= token <= 65535):
                values = INBOX, tab, page, token
                self.dirty |= self.thread_request != values
                self.thread_request, self.thread_expiry = values, time.monotonic() + 12
        elif m.get("cmd") == "threads":
            # A display request must never become a host command or enter the button log.
            values = tuple(m.get(key) for key in ("a", "tab", "p", "id"))
            who, tab, page, token = values
            if "r" in m:
                if type(m["r"]) is not int or not 1 <= m["r"] <= 0x7fffffff:
                    return
                values += (m["r"],)
            if type(who) is int and who == -1:
                self.thread_request, self.dirty = None, True
            elif (all(type(x) is int for x in values) and 0 <= who < len(NAMES) and tab in (0, 1)
                  and 0 <= page <= 65535 and 1 <= token <= 65535):
                self.dirty |= self.thread_request != values
                self.thread_request, self.thread_expiry = values, time.monotonic() + 12
        elif m.get("cmd") in ("seen", "go", "read"):
            self.dirty = True
            try:
                result = self.navigate(m)
                if result:
                    self.toast = {"toast": clean(result[0], 60), "ok": bool(result[1])}
            except Exception as x:
                log("cannot open thread:", type(x).__name__)
                self.toast = {"toast": "Could not open thread", "ok": False}
        elif "cmd" in m:
            log("button:", m)
            try:
                if m["cmd"] == "open":
                    name = self.r.ai.shown_app(int(m.get("i", -1)))
                    m = {"cmd": "app", "name": name} if name else {}
                r = self.mac.handle(m) if m is not None else None
                m = m or {}
                if r:
                    msg = r[0].capitalize() if r[0].isupper() else r[0]
                    self.toast = {"toast": clean(msg, 60), "ok": bool(r[1])}
                cmd = m.get("cmd")
                if cmd in ("vol", "mic", "mute", "mic_mute"):
                    self.r.update(self.mac.volume())
                    self.dirty = True
                elif cmd == "bright":
                    self.r.update(self.mac.brightness())
                    self.dirty = True
                elif cmd == "sys" and m.get("act") == "caffeinate":
                    self.dirty = True
                elif cmd == "media":
                    threading.Thread(target=self._refresh_media, daemon=True).start()
            except Exception as x:
                log("command failed:", m, repr(x)); self.toast = {"toast": "That didn't work", "ok": False}

    def ask(self, d, seconds=15):
        """Send one part of an update and wait for the board's answer."""
        self.ota = None
        self.send(d)
        end = time.time() + seconds
        while self.ota is None:
            if time.time() > end:
                raise UpdateFailed("the board didn't answer")
            self.last_ack = time.time()  # this has its own, longer time limit
            self.pump(0.005)
        if "err" in self.ota:
            raise UpdateFailed(self.ota["err"])
        return self.ota

    def update_board(self, fw):
        """Send new firmware. The board keeps its old one until the new one has started and heard from this Mac."""
        self.ask({"ota": "begin", "size": len(fw)})
        for at in range(0, len(fw), 4096):
            piece = fw[at:at + 4096]
            if self.ask({"ota": "data", "at": at, "b": base64.b64encode(piece).decode()}).get("at") != at + len(piece):
                raise UpdateFailed("the board lost its place")
        self.ask({"ota": "end"})

    def check_board(self, bundled):
        """Once for each connection: bring the board's firmware up to date, if this Mac has newer."""
        self.checked = True
        if not bundled or load_config().get("update_board", True) is False:
            return
        new, name = bundled[0], "%d.%d" % bundled[0]
        if not self.can_update:
            log("the board's firmware is too old to update itself; run: field04 flash")
            self.toast = {"toast": "Update this display: field04 flash", "ok": True}
        elif self.fw is None or self.fw > new:
            return
        elif self.fw == new:
            if tries(new):
                log("the board is now on firmware", name)
                os.remove(TRIES)
                self.toast = {"toast": f"Display updated to {name}", "ok": True}
        elif tries(new) >= 3:
            log(f"firmware {name} didn't work on this board, so it was left on {'%d.%d' % self.fw}")
        else:
            tries(new, add=1)
            log("updating the board to firmware", name)
            self.update_board(bundled[1])
            log("the board has the new firmware and is restarting")

    def check_bluetooth(self):
        """Over the cable: give the board this Mac's key when Bluetooth is turned on, and take it back when it's turned off."""
        if not MAC or self.radio or not self.acked:
            return
        on, key = load_config().get("bluetooth") is True, load_key()
        if on and key and self.bt == board_id(key):
            if not self.bt_told:  # it says this only after restarting with the key, once Bluetooth has started
                self.bt_told = True
                log("Bluetooth is on. You can unplug the cable")
        elif time.time() - self.key_sent < 10:
            return
        elif self.bt is None:
            if on and not self.bt_told:
                self.bt_told = True
                log("Bluetooth needs board firmware 1.7 or newer")
        elif on and self.bt == "failed":
            if not self.bt_told:
                self.bt_told = True
                log("the board couldn't start Bluetooth, so it only works over USB")
        elif on:
            self.give_key((key or make_key()).hex(), "the board has the key and is restarting")
        elif not on and key and self.bt in (board_id(key), "failed"):
            if self.give_key("", "Bluetooth is off, and the board has forgotten the key"):
                os.remove(KEY_FILE)
        else:
            self.bt_told = False

    def give_key(self, text, done):
        self.key_sent, self.key_ok = time.time(), None
        self.send({"key": text})
        end = time.time() + 3
        while self.key_ok is None and time.time() < end:
            self.pump(0.05)
        log(done if self.key_ok else "the board didn't save the Bluetooth setting; trying again")
        return self.key_ok

    def step(self, every=1.0):
        if time.time() < self.quiet_until:
            return self.pump(0.1)
        self.check_bluetooth()
        # Stop sending project names if a Back command is lost in transit.
        if self.thread_request and time.monotonic() >= self.thread_expiry:
            self.thread_request = None
        d = self.r.snapshot(self.thread_request) if self.thread_request else self.r.snapshot()
        if "wins" in d:
            self.targets = self.r.ai.taps.visible
            self.build_key = d.get("gh", {}).get("key")
            self.inbox_through = d.get("view", {}).get("through", 0)
        al = d.get("al")
        if al and self.acked and (self.fw or (1, 2)) < (1, 4) and al["id"] > self.told and not self.toast:
            # Firmware before 1.4 can't draw alerts, so it gets a short message instead.
            self.told = al["id"]
            self.toast = {"toast": f"{NAMES[al['a']]} {'needs your answer' if al['k'] else 'finished'}: {clean(al['t'], 30)}", "ok": True}
        d, self.toast, self.dirty = d | self.toast, {}, False
        self.send(d)
        t = time.time() + every
        # Bluetooth is slower than USB, so the next message also waits until this one has been answered.
        while (time.time() < t and not self.toast and not self.dirty) or (self.radio and self.answered < self.q):
            self.pump(0.05)

    def shot(self, path):
        """Save the exact picture the board is showing."""
        self.send({"shot": True})
        raw, end = b"", time.time() + 15
        while time.time() < end:
            raw += self.s.read(65536)
            i = raw.find(b'{"evt":"shot"')
            j = raw.find(b"\n", i) + 1 if i >= 0 else 0
            if j and len(raw) >= j + 768000:
                px = struct.unpack("<384000H", raw[j:j + 768000])
                self.buf, self.last_ack = raw[j + 768000:], time.time()
                break
        else:
            raise Stuck
        rows = bytearray()
        for y in range(480):
            rows.append(0)
            for v in px[y * 800:y * 800 + 800]:
                rows += bytes(((v >> 11) * 255 // 31, (v >> 5 & 63) * 255 // 63, (v & 31) * 255 // 31))
        c = lambda t, b: struct.pack(">I", len(b)) + t + b + struct.pack(">I", zlib.crc32(t + b))
        with open(path, "wb") as f:
            f.write(b"\x89PNG\r\n\x1a\n" + c(b"IHDR", struct.pack(">IIBBBBB", 800, 480, 8, 2, 0, 0, 0)) + c(b"IDAT", zlib.compress(bytes(rows))) + c(b"IEND", b""))


def use_radio(port, mac, readings, air):
    """Runs the display by Bluetooth until that ends, is turned off, or the cable is plugged in."""
    with port:
        log("connected on Bluetooth")
        k = Link(port, mac, readings)
        try:
            while not find_port() and load_config().get("bluetooth") is True:
                k.step()
        except (Stuck, serial.SerialException) as e:
            log("link lost, retrying:", str(e) or "the board stopped answering")
            air.retry()


def only_one():
    """Hold a lock for as long as this runs, or stop if another bridge has it."""
    f = open(os.path.join(tempfile.gettempdir(), f"field04-bridge{MINE}.lock"), "w")
    try:
        if sys.platform == "win32":
            import msvcrt
            msvcrt.locking(f.fileno(), msvcrt.LK_NBLCK, 1)
        else:
            import fcntl
            fcntl.flock(f, fcntl.LOCK_EX | fcntl.LOCK_NB)
    except OSError:
        sys.exit("The FIELD-04 bridge is already running.")
    return f


def main():
    if "--radio" in sys.argv:
        return radio_main()
    if not MAC:
        pc.log = log
    mac = Mac() if MAC else pc.computer()
    readings = Readings(mac, os.path.join(HERE, ".office.json"))
    if "--print" in sys.argv:
        readings.ai.builds.refresh(load_config())
        readings.ai.poll(); readings.ai.scan()
        readings.update(mac.controls() | now_playing() | top_apps())
        if readings.ai.desktop:
            readings.ai.desktop.watch(once=True)
        time.sleep(1)
        return print(json.dumps(readings.snapshot(), indent=1, ensure_ascii=False))
    chosen = None
    if "--update-board" in sys.argv:
        chosen = load_firmware(sys.argv[-1]) or sys.exit("That isn't a usable firmware file. It should be PlatformIO's firmware.bin.")
    lock = only_one()
    if chosen:
        with open_port(find_port() or sys.exit("Board not found.")) as s:
            k = Link(s, mac, readings)
            k.pump(1.5)
            k.send({}); k.pump(1)
            if not k.can_update:
                sys.exit("The board's firmware is too old for this. Flash it once with firmware/flash.sh.")
            print("Updating the board...", flush=True)
            try:
                k.update_board(chosen[1])
            except UpdateFailed as e:
                sys.exit(f"The update stopped: {e}. The board keeps its old firmware.")
        return print("Sent. The board is restarting. It goes back to its old firmware unless the bridge reaches it, so start the bridge now.")
    readings.start()
    if "--selftest" in sys.argv:
        out = sys.argv[-1]
        os.makedirs(out, exist_ok=True)
        time.sleep(12)
        with open_port(find_port() or sys.exit("Board not found.")) as s:
            k, end = Link(s, mac, readings), time.time() + 30
            while time.time() < end:
                k.step(0.2)
            k.pump(1)
            print(f"sent {k.q}, acknowledged {k.acked}, unreadable {k.bad}", flush=True)
            pages = ["ai", "sessions", "mac", "controls"]
            if k.fw and k.fw >= (1, 15):
                pages.extend(("office", "inbox", "forecast", "awards"))
            for i, n in enumerate(pages):
                k.send({"page": i})
                k.step(0.6)
                if k.dirty:  # The Inbox requests its first page after it appears.
                    k.step(0.6)
                k.shot(f"{out}/{n}.png")
            k.send({"page": 0}); k.pump(0.5)
        return
    denied = False
    waiting, stuck, bundled, air = False, 0, load_firmware(FIRMWARE), Radio()
    while True:
        dev = find_port()
        if not dev:
            if not waiting:
                log("waiting for the board to be plugged in"); waiting = True
            port = air.poll()
            if port:
                use_radio(port, mac, readings, air); waiting = False
            else:
                time.sleep(1)
            continue
        air.stop()
        try:
            with open_port(dev) as s:
                log("connected on", dev); waiting = False
                k = Link(s, mac, readings)
                while True:
                    k.step()
                    if k.acked > 5:
                        stuck = 0
                        if not k.checked:
                            k.check_board(bundled)
        except UpdateFailed as e:
            log("the board update stopped:", e, "- it keeps its old firmware")
            time.sleep(5)
        except Stuck:
            stuck += 1
            log("the board stopped answering; reconnecting USB")
            try:  # a plain restart doesn't clear a jammed link, a USB reconnect does
                if stuck > 1:
                    open_port(dev, restart=True).close()
                usb_reconnect()
            except Exception as e:
                log("recovery step failed:", repr(e))
            time.sleep(min(30, 2 * stuck))
        except (serial.SerialException, OSError) as e:
            if getattr(e, "errno", 0) == 13 and not MAC:
                if not denied:
                    log("this account isn't allowed to use the board yet, or another program is using it. On Linux, run: field04 allow-usb")
                denied = True
            else:
                log("link lost, retrying:", e)
            time.sleep(2)


def background(path):
    """For Windows, where nothing else keeps a log or starts the bridge again after a problem."""
    big = os.path.exists(path) and os.path.getsize(path) > 2_000_000
    sys.stdout = sys.stderr = open(path, "w" if big else "a", encoding="utf-8", buffering=1)
    while True:
        try:
            return main()
        except Exception:
            traceback.print_exc()
            time.sleep(10)


if __name__ == "__main__":
    try:
        if "--log" in sys.argv:
            background(sys.argv[sys.argv.index("--log") + 1])
        else:
            main()
    except KeyboardInterrupt:
        print()
