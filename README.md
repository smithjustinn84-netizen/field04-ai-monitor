# FIELD-04 AI monitor

A desk screen for your Mac. It shows how much of your Claude, Codex and Gemini limits you've used, which chats are working or waiting for you, and how your Mac is doing. It also has touch buttons for volume, media, brightness and more.

![The AI page, showing usage for Claude, Codex and Gemini](preview/ai.png)

| Sessions | Mac | Controls |
| --- | --- | --- |
| ![Recent chats](preview/sessions.png) | ![CPU, memory, disk and network](preview/mac.png) | ![Volume, media and shortcut buttons](preview/controls.png) |

It has two parts: a **board** with a touchscreen, and a small **bridge** program on the Mac that sends it data over USB.

## What you need

- A [Waveshare ESP32-S3-Touch-LCD-4.3B](https://www.waveshare.com/esp32-s3-touch-lcd-4.3b.htm) board with this project's firmware on it (see [Set up the board](#set-up-the-board))
- A Mac, and a USB cable that carries data

## Install on the Mac

Open Terminal, paste this line and press Return:

```bash
curl -fsSL https://raw.githubusercontent.com/smithjustinn84-netizen/field04-ai-monitor/main/install.sh | bash
```

Then plug in the board. The bridge starts by itself every time you log in. You don't need a password, and it downloads its own copy of Python.

Run the same line again to update. Your `config.json` is kept.

**Prefer to download it yourself?** Get [FIELD-04-Installer.zip](https://github.com/smithjustinn84-netizen/field04-ai-monitor/releases/latest/download/FIELD-04-Installer.zip), unpack it and follow "Read me first.txt".

### Which AI agents it shows

You don't need all three. The screen shows only the agents on this Mac, and gives them the whole width. If you install another one later, it appears by itself.

| | Shown when the Mac has |
| --- | --- |
| Claude | the Claude app or the `claude` command |
| Codex | the `codex` command, or a ChatGPT or Codex app that includes it |
| Gemini | the Antigravity app or the `agy` command. Google's separate Gemini app doesn't count |

An agent with chats from the last two days is shown too, wherever it's installed.

Boards with firmware older than 1.2 keep three columns and say "Not installed" instead. To get the new layout, [update the firmware](#set-up-the-board).

### AI usage limits

Context and recent chats show up by themselves. For the usage limits, the Mac needs:

| | |
| --- | --- |
| Claude | the `claude` command (Claude Code), signed in |
| Gemini | the `agy` command (Antigravity), signed in |
| Codex | nothing extra; the numbers update when you use Codex |

If you install `claude` or `agy` later and its limits don't appear within a few minutes, run the install line again.

### Uninstall

```bash
bash ~/Library/Application\ Support/FIELD-04/Uninstall\ FIELD-04.command
```

## Set up the board

The Mac installer doesn't put the firmware on the board. Do that once, with [PlatformIO](https://docs.platformio.org/en/latest/core/installation/index.html) and [esptool](https://docs.espressif.com/projects/esptool/en/latest/esp32s3/installation.html).

1. Get the code:

   ```bash
   git clone https://github.com/smithjustinn84-netizen/field04-ai-monitor.git
   ```

2. Plug in the board and find its port, which looks like `/dev/cu.usbmodem2101`:

   ```bash
   ls /dev/cu.usbmodem*
   ```

3. Save what's on the board now, so you can go back. Use your own port here. Keep this file private, because it can contain saved Wi-Fi details.

   ```bash
   esptool --port /dev/cu.usbmodem2101 read-flash 0 0x1000000 field04-original.bin
   ```

4. Build the firmware and put it on the board:

   ```bash
   pio run -d field04-ai-monitor/firmware -t upload
   ```

   If you have several USB devices, add `--upload-port` and your port.

If the bridge is already running, [stop it](#start-stop-and-logs) before steps 3 and 4, because it holds the USB port.

To put the original contents back:

```bash
esptool --port /dev/cu.usbmodem2101 write-flash 0 field04-original.bin
```

## Privacy

The bridge reads usage and chat titles from files that Claude Code, Codex and Antigravity keep on your Mac, and sends them only to the board, over USB. It doesn't read your login tokens. To get the limits, it runs `claude -p "/usage"` and `agy usage --json`, which use your existing sign-ins.

## Start, stop and logs

Stop:

```bash
launchctl bootout gui/$(id -u)/local.field04-bridge
```

Start:

```bash
launchctl bootstrap gui/$(id -u) ~/Library/LaunchAgents/local.field04-bridge.plist
```

Restart:

```bash
launchctl kickstart -k gui/$(id -u)/local.field04-bridge
```

The log is `~/Library/Logs/field04-bridge.log`.

`config.json`, in `~/Library/Application Support/FIELD-04`, holds the context window size of each Claude model, separately for the desktop app and the terminal. Models that aren't listed show tokens without a percentage.

## Work on it

- `field04_bridge.py`: the Mac program. With [uv](https://docs.astral.sh/uv/), `uv run --script field04_bridge.py --print` shows the data without needing a board.
- `firmware/`: the board's program (PlatformIO, LVGL).
- `firmware/sim/preview.sh OUT`: draws every page on the Mac, without the board. Run `pio run` in `firmware/` once first, to download LVGL.
- `installer/`: the Mac installer. If the bridge needs a new Python package, add it to `requirements.txt` with its hashes (`uv pip compile --universal --generate-hashes`).
- `install.sh`: the one-line install, which downloads the latest release.

### Publish a new version

Commit and push your changes, then run this with the new version number:

```bash
installer/release.sh v1.0.1
```

It builds the installer and publishes it as a GitHub release. The install line and download link always use the latest release.

## License

The code is under the [MIT License](LICENSE). The Barlow font is under the [SIL Open Font License](firmware/fonts/OFL.txt).
