"""The FIELD-04 bridge's Linux and Windows parts: volume, brightness, media, apps and the other buttons.

field04_bridge.py uses this instead of its Mac parts. Whatever a computer doesn't have is left out or
answered with a short message on the display; it never stops the bridge.
"""
import _ctypes, ctypes, glob, os, re, shutil, subprocess, sys, time, webbrowser

import psutil

WINDOWS = sys.platform == "win32"
SITES = {"Claude": "https://claude.ai", "ChatGPT": "https://chatgpt.com", "Antigravity": "https://antigravity.google"}
QUIET = {"creationflags": 0x08000000} if WINDOWS else {}  # no console window flashing up
log = print  # the bridge puts its own here


def run(*argv, timeout=5, **kw):
    """The command's output, or None if it's missing, failed or took too long."""
    try:
        r = subprocess.run(argv, capture_output=True, encoding="utf-8", errors="replace", timeout=timeout,
                           **({} if "input" in kw else {"stdin": subprocess.DEVNULL}), **QUIET, **kw)
        return r.stdout.strip() if r.returncode == 0 else None
    except (subprocess.TimeoutExpired, OSError):
        return None


def spawn(*argv, **kw):
    """Start something and leave it running."""
    try:
        return subprocess.Popen(argv, stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, **QUIET, **kw)
    except OSError:
        return None


def number(s, otherwise=None):
    m = re.search(r"-?\d+(?:\.\d+)?", s or "")
    return float(m[0]) if m else otherwise


_seen = {}


def busiest():
    """{app: share of one processor}, since the last time this was called."""
    use, now = {}, {}
    for p in psutil.process_iter(["name"]):
        try:
            t, name = sum(p.cpu_times()[:2]), re.sub(r"\.exe$", "", p.info["name"] or "", flags=re.I)
        except (psutil.Error, OSError):
            continue
        if name in ("", "System Idle Process"):
            continue
        now[p.pid] = (time.monotonic(), t)
        if p.pid in _seen and t >= _seen[p.pid][1]:
            dt = now[p.pid][0] - _seen[p.pid][0]
            use[name] = use.get(name, 0) + 100 * (t - _seen[p.pid][1]) / max(dt, 0.1)
    _seen.clear(); _seen.update(now)
    return use


class Pc:
    """What the buttons do. The two systems fill in the rest."""
    def __init__(self):
        self.mic_restore = 60

    def volume(self):
        out, mic = self.level("out"), self.level("mic")
        if not out:
            return {}
        if mic and mic[0] and not mic[1]:
            self.mic_restore = mic[0]
        return {"vol": out[0], "mut": out[1], "mic": mic[0] if mic else 0, "mm": not mic or mic[1] or not mic[0]}

    def brightness(self):
        v = self.get_bright()
        return {"bri": -1 if v is None else round(v)}

    def controls(self):
        return self.volume() | self.brightness()

    def handle(self, c):
        """Run one board command. Returns (message, ok) to show on the board, or None."""
        cmd, no_sound = c.get("cmd"), ("No sound device", False)
        if cmd in ("vol", "mic"):
            v = min(100, max(0, int(c["val"])))
            return None if self.set_level("out" if cmd == "vol" else "mic", v) else no_sound
        if cmd == "mute":
            now = self.level("out")
            return None if now and self.set_mute("out", not now[1]) else no_sound
        if cmd == "mic_mute":
            now = self.level("mic")
            if not now:
                return "No microphone", False
            off = now[1] or not now[0]
            if off and not now[0]:
                self.set_level("mic", self.mic_restore)
            return None if self.set_mute("mic", not off) else no_sound
        if cmd == "bright":
            d, b = int(c["delta"]), self.get_bright()
            if b is None:
                return "No built-in display", False
            return None if self.set_bright(min(100, max(1, b + (d if abs(d) > 1 else d * 6)))) else ("Brightness failed", False)
        if cmd == "media":
            if c.get("act") not in ("playpause", "next", "prev"):
                return "Media unavailable", False
            return self.media(c["act"])
        if cmd == "app":
            name = c.get("name")
            if name not in SITES:
                return "App not allowed", False
            if self.open_app(name):
                return f"Opened {name}", True
            return ("Opened its website", True) if webbrowser.open(SITES[name]) else (f"Cannot open {name}", False)
        if cmd == "notify":
            self.notify(str(c.get("title", ""))[:80], str(c.get("msg", ""))[:200])
            return None
        if cmd == "sys" and c.get("act") in ("screenshot", "caffeinate", "lock", "plain_paste", "hide_others"):
            return getattr(self, c["act"])()
        log("ignored unknown command:", c)
        return "Unknown command", False

    def caffeinate(self):
        on = not self.caffeinated()
        return ("Keep awake on" if on else "Keep awake off", True) if self.keep_awake(on) else ("Cannot keep it awake", False)


class Linux(Pc):
    def __init__(self):
        super().__init__()
        self.caf = None

    def handle(self, c):
        # The bridge can start before the desktop does, and then doesn't know which screen to use.
        if not os.environ.get("DISPLAY") and not os.environ.get("WAYLAND_DISPLAY"):
            for l in (run("systemctl", "--user", "show-environment") or "").splitlines():
                k, _, v = l.partition("=")
                if k in ("DISPLAY", "WAYLAND_DISPLAY", "XAUTHORITY", "XDG_CURRENT_DESKTOP", "XDG_DATA_DIRS") and not v.startswith("$'"):
                    os.environ[k] = v
        return super().handle(c)

    # sound: wpctl comes with PipeWire, pactl with PulseAudio
    def level(self, which):
        if shutil.which("wpctl"):
            t = run("wpctl", "get-volume", "@DEFAULT_AUDIO_SINK@" if which == "out" else "@DEFAULT_AUDIO_SOURCE@")
            return (min(100, round(number(t, 0) * 100)), "[MUTED]" in t) if t else None
        kind = "sink" if which == "out" else "source"
        utf8 = {"env": os.environ | {"LC_ALL": "C"}}  # the words are translated otherwise
        t = run("pactl", f"get-{kind}-volume", f"@DEFAULT_{kind.upper()}@", **utf8)
        m = re.search(r"(\d+)%", t or "")
        return (min(100, int(m[1])), (run("pactl", f"get-{kind}-mute", f"@DEFAULT_{kind.upper()}@", **utf8) or "").endswith("yes")) if m else None

    def set_level(self, which, v):
        return self.sound(which, "volume", f"{v}%")

    def set_mute(self, which, on):
        return self.sound(which, "mute", str(int(on)))

    @staticmethod
    def sound(which, what, value):
        kind = "sink" if which == "out" else "source"
        if shutil.which("wpctl"):
            return run("wpctl", f"set-{what}", f"@DEFAULT_AUDIO_{kind.upper()}@", value) is not None
        return run("pactl", f"set-{kind}-{what}", f"@DEFAULT_{kind.upper()}@", value) is not None

    # brightness of a built-in display
    @staticmethod
    def light():
        for d in sorted(glob.glob("/sys/class/backlight/*")):
            try:
                with open(f"{d}/brightness") as f, open(f"{d}/max_brightness") as g:
                    return d, int(f.read()), int(g.read())
            except (OSError, ValueError):
                pass

    def get_bright(self):
        x = self.light()
        return 100 * x[1] / x[2] if x and x[2] else None

    def set_bright(self, v):
        d, _, top = self.light()
        # The login service may change it without a password, for whoever is signed in at the screen.
        return run("busctl", "call", "org.freedesktop.login1", "/org/freedesktop/login1/session/auto", "org.freedesktop.login1.Session",
                   "SetBrightness", "ssu", "backlight", os.path.basename(d), str(round(v * top / 100))) is not None

    # media: any player that supports the desktop's media keys
    def media(self, act):
        if not shutil.which("playerctl"):
            return "Install playerctl for this", False
        return None if run("playerctl", {"playpause": "play-pause", "next": "next", "prev": "previous"}[act]) is not None else ("Nothing to control", False)

    @staticmethod
    def now_playing():
        t = run("playerctl", "metadata", "--format", "{{title}}\n{{artist}}\n{{playerName}}\n{{status}}") if shutil.which("playerctl") else None
        p = (t or "").split("\n") + [""] * 4
        return {"mt": p[0], "ma": p[1], "ms": p[2], "mp": int(p[3] == "Playing")}

    @staticmethod
    def entry(name):
        """The menu entry for an app with this name."""
        home = os.path.expanduser("~")
        dirs = [os.environ.get("XDG_DATA_HOME") or f"{home}/.local/share", f"{home}/.local/share/flatpak/exports/share", "/var/lib/flatpak/exports/share",
                "/var/lib/snapd/desktop", *(os.environ.get("XDG_DATA_DIRS") or "/usr/local/share:/usr/share").split(":")]
        for f in (f for d in dirs for f in sorted(glob.glob(f"{glob.escape(d)}/applications/*.desktop"))):
            try:
                with open(f, encoding="utf-8", errors="replace") as h:
                    if re.search(rf"^Name={re.escape(name)}\s*$", h.read(), re.M):
                        return f
            except OSError:
                pass

    def open_app(self, name):
        f = self.entry(name)
        return bool(f) and run("gtk-launch", os.path.basename(f)[:-8]) is not None

    def has_app(self, i):
        return bool(self.entry(("Claude", "Codex", "Antigravity")[i]))

    def notify(self, title, msg):
        run("notify-send", "--", title, msg)

    def screenshot(self):
        # The desktop's own dialog, which also works where programs may not look at the screen by themselves.
        ok = run("gdbus", "call", "--session", "--dest", "org.freedesktop.portal.Desktop", "--object-path", "/org/freedesktop/portal/desktop",
                 "--method", "org.freedesktop.portal.Screenshot.Screenshot", "", "{'interactive': <true>}") is not None
        return ("Choose what to capture", True) if ok else ("Cannot open screenshot", False)

    def caffeinated(self):
        return self.caf is not None and self.caf.poll() is None

    def keep_awake(self, on):
        if not on:
            self.caf.terminate(); self.caf.wait(5)
            return True
        # tail stops when the bridge does, so the computer is never kept awake by accident
        for what in ("idle:sleep", "idle"):  # blocking sleep outright isn't always allowed
            self.caf = spawn("systemd-inhibit", f"--what={what}", "--who=FIELD-04", "--why=Keep awake is on", "tail", f"--pid={os.getpid()}", "-f", "/dev/null")
            time.sleep(0.3)
            if self.caffeinated():
                return True
        return False

    def lock(self):
        for c in (["loginctl", "lock-session"], ["xdg-screensaver", "lock"]):
            if run(*c) is not None:
                return "Locked", True
        return "Cannot lock the screen", False

    def plain_paste(self):
        wl = os.environ.get("WAYLAND_DISPLAY") and shutil.which("wl-copy")
        if not wl and not shutil.which("xclip"):
            return "Install wl-clipboard or xclip", False
        kinds = run(*(["wl-paste", "--list-types"] if wl else ["xclip", "-selection", "clipboard", "-o", "-t", "TARGETS"])) or ""
        if "text/uri-list" in kinds:
            return "Files left as they are", False
        try:  # as bytes, so nothing in the text changes
            text = subprocess.run(["wl-paste", "--no-newline"] if wl else ["xclip", "-selection", "clipboard", "-o"], capture_output=True, timeout=5).stdout
            if not text or not re.search(r"text/plain|STRING|TEXT", kinds):
                return "No text on clipboard", False
            # The program stays running to serve the clipboard, so its output mustn't be waited for.
            subprocess.run(["wl-copy", "--type", "text/plain"] if wl else ["xclip", "-selection", "clipboard", "-i"], input=text,
                           stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=5)
        except (OSError, subprocess.TimeoutExpired):
            return "Clipboard failed", False
        return "Clipboard is plain text", True

    def hide_others(self):
        return "Not available on Linux", False


# What the sound library raises when there is no speaker or microphone. Windows' own error type isn't an OSError.
NO_DEVICE = (OSError, AttributeError, ValueError, getattr(_ctypes, "COMError", OSError))


class Windows(Pc):
    def __init__(self):
        super().__init__()
        self.awake, self.bri, self.bri_at, self.apps = False, None, 0, None

    @staticmethod
    def ps(script, timeout=15, **env):
        """Windows PowerShell. Values go in as environment variables, so they can't be run as code."""
        exe = os.path.join(os.environ.get("SystemRoot", r"C:\Windows"), r"System32\WindowsPowerShell\v1.0\powershell.exe")
        utf8 = "$ProgressPreference='SilentlyContinue'; [Console]::OutputEncoding=[Text.Encoding]::UTF8; $ErrorActionPreference='Stop'; "
        return run(exe, "-NoProfile", "-NonInteractive", "-STA", "-Command", utf8 + script, timeout=timeout, env=os.environ | env)

    @staticmethod
    def endpoint(which):
        import comtypes
        comtypes.CoInitialize()  # each thread needs this; repeating it does no harm
        from pycaw.pycaw import AudioUtilities, IAudioEndpointVolume
        d = AudioUtilities.GetSpeakers() if which == "out" else AudioUtilities.GetMicrophone()
        d = getattr(d, "_dev", d)
        return d.Activate(IAudioEndpointVolume._iid_, comtypes.CLSCTX_ALL, None).QueryInterface(IAudioEndpointVolume)

    def level(self, which):
        try:
            e = self.endpoint(which)
            return round(e.GetMasterVolumeLevelScalar() * 100), bool(e.GetMute())
        except NO_DEVICE:  # no such device
            return None

    def set_level(self, which, v):
        try:
            self.endpoint(which).SetMasterVolumeLevelScalar(v / 100, None)
            return True
        except NO_DEVICE:
            return False

    def set_mute(self, which, on):
        try:
            self.endpoint(which).SetMute(int(on), None)
            return True
        except NO_DEVICE:
            return False

    def get_bright(self):
        if not self.bri_at or time.monotonic() - self.bri_at > 60:  # starting PowerShell is slow, so not every time
            self.bri = number(self.ps("(Get-CimInstance -Namespace root/WMI -ClassName WmiMonitorBrightness)[0].CurrentBrightness"))
            self.bri_at = time.monotonic()
        return self.bri

    def set_bright(self, v):
        ok = self.ps("Get-CimInstance -Namespace root/WMI -ClassName WmiMonitorBrightnessMethods | "
                     "Invoke-CimMethod -MethodName WmiSetBrightness -Arguments @{Timeout=0; Brightness=[byte]$env:F4_V} | Out-Null", F4_V=str(round(v))) is not None
        if ok:
            self.bri = v
        return ok

    def media(self, act):
        key = {"playpause": 0xB3, "next": 0xB0, "prev": 0xB1}[act]
        ctypes.windll.user32.keybd_event(key, 0, 1, 0); ctypes.windll.user32.keybd_event(key, 0, 3, 0)

    @staticmethod
    def now_playing():
        return {}

    def start_apps(self):
        if self.apps is None:
            t = self.ps("Get-StartApps | ForEach-Object { $_.Name + \"`t\" + $_.AppID }") or ""
            self.apps = dict(l.split("\t", 1) for l in t.splitlines() if "\t" in l)
        return self.apps

    def open_app(self, name):
        self.apps = None  # it may have been installed since
        app = self.start_apps().get(name)
        return bool(app) and spawn("explorer.exe", "shell:AppsFolder\\" + app) is not None

    def has_app(self, i):
        return ("Claude", "Codex", "Antigravity")[i] in self.start_apps()

    def notify(self, title, msg):
        self.ps("[Windows.UI.Notifications.ToastNotificationManager,Windows.UI.Notifications,ContentType=WindowsRuntime] | Out-Null; "
                "$x=[Windows.UI.Notifications.ToastNotificationManager]::GetTemplateContent('ToastText02'); $t=$x.GetElementsByTagName('text'); "
                "$t[0].AppendChild($x.CreateTextNode($env:F4_T)) | Out-Null; $t[1].AppendChild($x.CreateTextNode($env:F4_M)) | Out-Null; "
                "[Windows.UI.Notifications.ToastNotificationManager]::CreateToastNotifier('{1AC14E77-02E7-4E5D-B744-2EB1AE5198B7}\\WindowsPowerShell\\v1.0\\powershell.exe')"
                ".Show([Windows.UI.Notifications.ToastNotification]::new($x))", F4_T=title, F4_M=msg)

    def screenshot(self):
        try:
            os.startfile("ms-screenclip:")
            return "Choose what to capture", True
        except OSError:
            return "Cannot open screenshot", False

    def caffeinated(self):
        return self.awake

    def keep_awake(self, on):
        # Lasts until it's changed or the bridge stops. Buttons are always handled on the main thread, which this needs.
        ok = bool(ctypes.windll.kernel32.SetThreadExecutionState(ctypes.c_uint(0x80000003 if on else 0x80000000)))
        self.awake = on if ok else self.awake
        return ok

    def lock(self):
        return ("Locked", True) if ctypes.windll.user32.LockWorkStation() else ("Cannot lock the screen", False)

    def plain_paste(self):
        r = self.ps("if (Get-Clipboard -Format FileDropList) { 'files' } else { $t = Get-Clipboard -Raw; if ($t) { Set-Clipboard -Value $t; 'ok' } else { 'none' } }")
        return {"ok": ("Clipboard is plain text", True), "files": ("Files left as they are", False), "none": ("No text on clipboard", False)}.get(r, ("Clipboard failed", False))

    def hide_others(self):
        u = ctypes.windll.user32
        front, seen = u.GetForegroundWindow(), []
        kind = ctypes.WINFUNCTYPE(ctypes.c_bool, ctypes.c_void_p, ctypes.c_void_p)
        u.EnumWindows(kind(lambda w, _: seen.append(w) or True), None)
        for w in seen:
            w = ctypes.c_void_p(w)
            # windows a person would see in the taskbar: visible, with a title, not a tool window
            if w.value != front and u.IsWindowVisible(w) and not u.IsIconic(w) and u.GetWindowTextLengthW(w) and not u.GetWindowLongW(w, -20) & 0x80 and not u.GetWindow(w, 4):
                u.ShowWindowAsync(w, 7)  # minimize without changing which window is in front
        return "Other windows minimized", True


_one = None


def computer():
    global _one
    _one = _one or (Windows() if WINDOWS else Linux())
    return _one
