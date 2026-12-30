"""Local FIELD-04 desk cues, daily paper and read-only Actions monitor.

Labels sent to the panel never include a command, argument, URL or raw session id.
The bridge retains ownership of the private office file and the display link.
"""
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import threading
import time
import uuid
from datetime import datetime, timedelta
from pathlib import Path
from urllib.parse import urlencode


# Wire values shared with firmware/src/ui.h. A tool cue describes the last
# *observed* operation. An unrecognized tool clears it, even within a turn.
READ, WRITE, TEST, SEARCH, ASK, FAILED = range(1, 7)
CUE_SECONDS = 25
QUIET_SECONDS = 5 * 60
UNLOCKS = (1, 5, 20, 50, 100)
TOOL_CUES = {
    "read": READ, "read_file": READ, "view_image": READ, "grep": READ, "glob": READ,
    "list_directory": READ, "list_dir": READ, "read_many_files": READ,
    "write": WRITE, "edit": WRITE, "multiedit": WRITE, "notebookedit": WRITE,
    "write_file": WRITE, "edit_file": WRITE, "apply_patch": WRITE, "patch_apply_begin": WRITE,
    "websearch": SEARCH, "webfetch": SEARCH, "web_search": SEARCH, "web_search_call": SEARCH,
    "web__run": SEARCH, "google_web_search": SEARCH, "web_fetch": SEARCH,
    "run_tests": TEST, "test": TEST,
}


def command_cue(line):
    """Only recognize a command in executable position. Never run or store it."""
    if not isinstance(line, str):
        return 0
    command = re.sub(r"^(?:[A-Za-z_]\w*=\S+\s+)+", "", line[:512].lstrip())
    command = re.sub(r"^(?:[./\w-]+/)", "", command)
    if re.match(r"(?:pytest|jest|vitest|ctest|rspec|test_\w+\.py|run\.sh|"
                r"(?:python[\d.]*\s+(?:-m\s+(?:unittest|pytest)|(?:[\w./-]*/)?test_\w+\.py))|"
                r"(?:npm|pnpm|yarn|bun|go|cargo|swift|make|dart|flutter|gradlew?|dotnet)\s+(?:run\s+)?test"
                r"|xcodebuild\s+test|mvn\s+test)(?:\s|$)", command):
        if not command.startswith("run.sh") or "tests/run.sh" in line[:512]:
            return TEST
    if re.match(r"(?:cat|less|head|tail|ls|find|rg|grep|stat|wc|nl|sed\s+-n|git\s+(?:log|show|diff|status))(?:\s|$)", command):
        return READ
    if re.match(r"(?:apply_patch|patch|tee|sed\s+-i)(?:\s|$)", command):
        return WRITE
    return 0


def tool_cue(name, args=None):
    name = str(name or "").lower().split(".")[-1]
    if name in TOOL_CUES:
        return TOOL_CUES[name]
    if name in ("bash", "exec_command", "shell", "run_shell_command", "exec_command_begin"):
        if isinstance(args, str) and len(args) < 65536:
            try:
                args = json.loads(args)
            except ValueError:
                return 0
        if isinstance(args, dict):
            cmd = args.get("cmd") or args.get("command")
            if isinstance(cmd, list) and all(isinstance(x, str) for x in cmd):
                cmd = cmd[-1] if len(cmd) >= 3 and cmd[-2] in ("-c", "-lc") else " ".join(cmd)
            return command_cue(cmd)
    if name == "exec" and isinstance(args, str):
        # Codex can wrap a tool in a JS call. Match only a direct invocation.
        call = re.match(r"\s*(?:// @exec:[^\n]*\n\s*)?(?:(?:const|let|var)\s+\w+\s*=\s*|text\(\s*)?"
                        r"await\s+tools\.(\w+)\s*\(", args[:512])
        if call:
            if call[1] == "exec_command":
                m = re.match(r"""\s*\{\s*['"]?cmd['"]?\s*:\s*['"\x60]([^'"\x60\n]+)""", args[call.end():call.end()+512])
                return command_cue(m[1]) if m else 0
            return TOOL_CUES.get(call[1], 0)
    return 0


def current_cue(chat, now):
    if chat.get("end") == "ask":
        return ASK
    if chat.get("failed") and not chat.get("busy") and 0 <= now - chat["at"] < 60:
        return FAILED
    cue, at = chat.get("cue") or (0, 0)
    if chat.get("busy") and 0 <= now - at < CUE_SECONDS and at >= (chat.get("start") or 0):
        return cue
    return 0


def fingerprint(agent, chat_id):
    return hashlib.sha256(f"{agent}:{chat_id}".encode()).hexdigest()[:32]


def unlocked(turns):
    return sum(turns >= n for n in UNLOCKS)


def editions(now):
    local = datetime.fromtimestamp(now).date()
    return [str(local), str(local - timedelta(days=1))]


def empty_day():
    return {"turns": [0, 0, 0], "refs": {}, "awards": [0, 0, 0], "pranks": 0}


def valid_day(row):
    def number(n):
        return type(n) is int and 0 <= n <= 0x7fffffff
    try:
        return (number(row["pranks"]) and len(row["refs"]) <= 256 and
                all(re.fullmatch("[0-9a-f]{32}", k) and number(n) for k, n in row["refs"].items()) and
                all(isinstance(row[k], list) and len(row[k]) == 3 and all(map(number, row[k]))
                    for k in ("turns", "awards")) and max(row["awards"]) < 32)
    except (ValueError, KeyError, TypeError, AttributeError):
        return False


class Newsroom:
    """Two local calendar days, independent of the 64-item inbox. No names on disk."""
    def __init__(self):
        self.days = {}
        self.styles = [0, 0, 0]  # automatic, classic, then one theme per milestone

    def restore(self, data, entries, totals, now):
        styles = data.get("styles", [])
        if isinstance(styles, list) and len(styles) == 3:
            self.styles = [s if type(s) is int and 0 <= s <= 1 + unlocked(t) else 0
                           for t, s in zip(totals, styles)]
        if "days" in data:
            for day in editions(now):
                row = data["days"].get(day) if isinstance(data["days"], dict) else None
                if valid_day(row):
                    self.days[day] = row
        else:
            # A 1.15 upgrade can recover retained finishes without replaying
            # alerts or counting them a second time toward lifetime totals.
            counts = totals.copy()
            for e in entries:
                agent = e["a"]
                self.finish(e, counts[agent])
                counts[agent] -= 1
        self.trim(now)

    def trim(self, now):
        keep = editions(now)
        old = [key for key in self.days if key not in keep]
        for key in old:
            del self.days[key]
        return bool(old)

    def finish(self, event, total):
        row = self.days.setdefault(editions(event["at"])[0], empty_day())
        agent, ref = event["a"], event["chat"]
        row["turns"][agent] += 1
        if ref in row["refs"] or len(row["refs"]) < 256:
            row["refs"][ref] = row["refs"].get(ref, 0) + 1
        if total in UNLOCKS:
            row["awards"][agent] |= 1 << UNLOCKS.index(total)

    def prank(self, now):
        self.trim(now)
        self.days.setdefault(editions(now)[0], empty_day())["pranks"] += 1

    def paper(self, sessions, now, clean):
        by_ref = {fingerprint(a, s["id"]): s.get("project") for a, chats in enumerate(sessions)
                  for s in chats if s.get("id") and s.get("project")}
        papers = []
        for date in editions(now):
            row = self.days.get(date) or empty_day()
            projects = {}
            for ref, count in row["refs"].items():
                if ref in by_ref:
                    name = by_ref[ref]
                    projects[name] = projects.get(name, 0) + count
            leaders = sorted(projects, key=lambda p: (-projects[p], p.casefold()))[:2]
            papers.append({"date": date, "wins": row["turns"][:], "aw": row["awards"][:],
                           "jokes": row["pranks"], "top": [[clean(p, 28), projects[p]] for p in leaders]})
        return papers


def scenery(now, config):
    # Decorative weather for the pixel city. No location or weather service.
    today = datetime.fromtimestamp(now)
    season = today.month % 12 // 3  # winter, spring, summer, autumn
    weather = ((2, 2, 0), (3, 1, 3), (0, 0, 1), (4, 4, 1))[season][(today.toordinal() + today.hour // 4) % 3]
    return season, {"clear": 0, "rain": 1, "snow": 2, "petals": 3, "leaves": 4}.get(str(config.get("weather")), weather)


# Wire states for the little server. A timeout or lost sign-in must never
# leave a green lamp on indefinitely.
OFF, CHECKING, RUNNING, PASSED, BROKEN, STOPPED, OFFLINE, EMPTY = range(8)
REPO = re.compile(r"[A-Za-z0-9][A-Za-z0-9-]{0,38}/[A-Za-z0-9_][A-Za-z0-9_.-]{0,99}")


def checkout_repo():
    """This project's own development checkout opts into its public main.
    Packaged installations and other checkouts make no requests by default.
    """
    config = Path(__file__).resolve().parent / ".git" / "config"
    try:
        if config.is_file() and re.search(
                r"(?im)^\s*url\s*=\s*(?:https://github\.com/|git@github\.com:)"
                r"smithjustinn84-netizen/field04-ai-monitor(?:\.git)?\s*$", config.read_text()):
            return "smithjustinn84-netizen/field04-ai-monitor"
    except (OSError, UnicodeError):
        pass
    return None


def monitor_target(setting):
    if isinstance(setting, str):
        setting = {"repo": setting}
    if not isinstance(setting, dict):
        return None
    repo, branch = setting.get("repo"), setting.get("branch", "main")
    if (isinstance(repo, str) and REPO.fullmatch(repo) and isinstance(branch, str)
            and re.fullmatch(r"[A-Za-z0-9_][A-Za-z0-9_./-]{0,99}", branch) and ".." not in branch):
        return repo, branch
    return None


def gh_read(path):
    # gh retains the credentials. No shell, mutations, repo discovery or
    # external URLs from the display. Avoid interactive sign-in in a login job.
    exe = shutil.which("gh")
    if not exe:
        raise FileNotFoundError
    args = [exe, "api", "--hostname", "github.com", "--method", "GET", path]
    opts = {"creationflags": subprocess.CREATE_NO_WINDOW} if sys.platform == "win32" else {}
    result = subprocess.run(args, timeout=9, check=True, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                            stderr=subprocess.DEVNULL, env={**os.environ, "GH_PROMPT_DISABLED": "1"}, **opts)
    return json.loads(result.stdout)


def build_status(target, clean, read=gh_read):
    repo, branch = target
    base = f"repos/{repo}/actions/runs"
    data = read(base + "?" + urlencode({"branch": branch, "per_page": 5}))
    runs = [r for r in data["workflow_runs"] if r.get("head_branch") == branch and
            (r.get("head_repository") or {}).get("full_name", repo).lower() == repo.lower()]
    summary = {"repo": clean(repo.split("/")[1], 34), "branch": clean(branch, 22)}
    if not runs:
        return {**summary, "s": EMPTY}, None
    run = runs[0]  # most recent run on the selected branch
    run_id = run["id"]
    if type(run_id) is not int or run_id <= 0:
        raise ValueError
    state = RUNNING
    if run["status"] == "completed":
        state = {"success": PASSED, "failure": BROKEN, "timed_out": BROKEN,
                 "action_required": BROKEN, "startup_failure": BROKEN}.get(run.get("conclusion"), STOPPED)
    url = f"https://github.com/{repo}/actions/runs/{run_id}"
    summary.update(s=state, flow=clean(run.get("name"), 44), sha=clean(run.get("head_sha"), 7),
                   n=int(run.get("run_number") or 0))
    try:
        jobs = read(f"{base}/{run_id}/jobs?filter=latest&per_page=100")
        rows = jobs["jobs"]
        bad = next((j for j in rows if j.get("conclusion") in ("failure", "timed_out", "action_required")), None)
        live = next((j for j in rows if j["status"] == "in_progress"), None)
        done = sum(j["status"] == "completed" for j in rows)
        summary.update(done=done, total=int(jobs["total_count"]))
        job = bad or live or next((j for j in rows if j["status"] != "completed"), None)
        if job:
            summary["job"] = clean(job["name"], 40)
            if bad and type(job.get("id")) is int and job["id"] > 0:
                url += "/job/" + str(job["id"])
                summary["s"] = BROKEN
    except (OSError, ValueError, KeyError, TypeError, subprocess.SubprocessError):
        pass  # The workflow status and run link are useful even without job details.
    return summary, url


def launch_run(url):
    if sys.platform == "win32":
        os.startfile(url)
    else:
        subprocess.run(["/usr/bin/open" if sys.platform == "darwin" else "xdg-open", url],
                       timeout=4, check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)


class BuildWatch:
    def __init__(self, clean):
        self.clean = clean
        self.default = checkout_repo()
        self.lock = threading.Lock()
        self.target, self.url, self.last, self.row = None, None, 0, {"s": OFF}
        self.key = uuid.uuid4().int & 0x7fffffff

    def configured(self, cfg):
        return monitor_target(cfg.get("github", self.default))

    def refresh(self, cfg):
        target, url = self.configured(cfg), None
        if target:
            try:
                row, url = build_status(target, self.clean)
            except (ValueError, KeyError, TypeError, AttributeError, OSError, subprocess.SubprocessError):
                row = {"s": OFFLINE, "repo": self.clean(target[0].split("/")[1], 34), "branch": self.clean(target[1], 22)}
        else:
            row = {"s": OFF}
        with self.lock:
            if url != self.url or target != self.target:
                self.key = self.key % 0x7fffffff + 1
            if url:
                row["key"] = self.key
            self.row, self.url, self.target, self.last = row, url, target, time.monotonic()
        return 15 if row["s"] == RUNNING else 60

    def poll(self, load, log=None):
        states = ("off", "checking", "running", "passed", "failed", "stopped", "unavailable", "no runs")
        previous = (OFF, 0, 0)
        while True:
            cfg = load()
            target = self.configured(cfg)
            delay = self.refresh(cfg)
            row = self.snapshot(cfg)
            status = row["s"], row.get("done", 0), row.get("total", 0)
            if log and previous != status:
                state, done, total = status
                log("GitHub Actions", states[state], f"({done}/{total} jobs)" if total else "")
            previous = status
            for _ in range(delay):
                time.sleep(1)
                if self.configured(load()) != target:
                    break

    def snapshot(self, cfg):
        target = self.configured(cfg)
        with self.lock:
            if not target:
                return {"s": OFF}
            if target != self.target:
                return {"s": CHECKING}
            if time.monotonic() - self.last > 100:
                return {"s": OFFLINE}
            return self.row.copy()

    def open(self, key, cfg):
        with self.lock:
            if (type(key) is not int or key != self.key or not self.url or
                    self.target != self.configured(cfg) or time.monotonic() - self.last > 100):
                return "Build changed. Tap again", False
            url = self.url
        try:
            launch_run(url)
            return "Opening GitHub Actions", True
        except (OSError, subprocess.SubprocessError):
            return "Could not open the build", False
