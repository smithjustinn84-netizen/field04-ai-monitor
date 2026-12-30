# FIELD-04 AI monitor

A desk screen for your Mac, Linux or Windows computer. It shows how much of your Claude, Codex and Gemini limits you've used, which chats are working or waiting for you, and how your computer is doing. It also has touch buttons for volume, media, brightness and more.

![The AI page, showing usage for Claude, Codex and Gemini](preview/ai.png)

| Sessions | Mac | Controls |
| --- | --- | --- |
| ![Recent chats](preview/sessions.png) | ![CPU, memory, disk and network](preview/mac.png) | ![Volume, media and shortcut buttons](preview/controls.png) |

It has two parts: a **board** with a touchscreen, and a small **bridge** program on the computer that sends it data over USB, or [over Bluetooth](#use-it-without-the-usb-cable) if you turn that on (Mac only for now).

## What you need

- A [Waveshare ESP32-S3-Touch-LCD-4.3B](https://www.waveshare.com/esp32-s3-touch-lcd-4.3b.htm) board
- A Mac, Linux or Windows computer, and a USB cable that carries data

## 1. Set up the board

Do this first so the Mac bridge isn't holding the USB port while you flash.

### Option A: One-click in the browser (no tools needed)

Plug the board into your Mac and open the [FIELD-04 Web Flasher](https://smithjustinn84-netizen.github.io/field04-ai-monitor/) in Chrome or Edge. Click **Connect & Flash FIELD-04** and choose the `usbmodem…` port.

This erases everything on the board, including the software it came with, without asking first. To be able to go back, save a backup with Option B before you flash.

### Option B: From Terminal (`firmware/flash.sh`)

`firmware/flash.sh` auto-detects the USB port, pauses `local.field04-bridge` if it's already running, and restarts it afterwards. It uses `esptool` from your PATH or PlatformIO's bundled copy automatically (no separate `esptool` install required when PlatformIO is installed).

```bash
git clone https://github.com/smithjustinn84-netizen/field04-ai-monitor.git
cd field04-ai-monitor

# Optional: back up the board's current 16 MB flash first (keep this file private)
firmware/flash.sh --backup field04-original.bin

# Flash the pre-built firmware from the latest GitHub release:
firmware/flash.sh --release

# Or compile from source with PlatformIO and upload:
firmware/flash.sh
```

To restore a saved backup later:

```bash
firmware/flash.sh --restore field04-original.bin
```

## 2. Install on the Mac

Open Terminal, paste this line and press Return:

```bash
curl -fsSL https://raw.githubusercontent.com/smithjustinn84-netizen/field04-ai-monitor/main/install.sh | bash
```

Then plug in the board. The bridge starts by itself every time you log in. You don't need a password, and it downloads its own copy of Python. It also adds a small `field04` helper command at `~/.local/bin/field04`. If Terminal can't find `field04` by name, the installer shows a line to paste that fixes it.

Run the same line again to update. Your `config.json` is kept.

### Board updates

Updating the Mac also updates the board, over the same USB cable. Its screen goes dark for about a minute, then it starts by itself. The old firmware stays on the board until the new one has started and heard from the Mac. If that doesn't happen, the board goes back to the old one the next time it restarts.

- Boards with firmware older than 1.3 can't do this yet. [Flash them once more](#1-set-up-the-board).
- The firmware comes inside the installer. The bridge doesn't download any, and the board accepts it only over USB.
- To turn it off, add `"update_board": false` to `config.json`.

**Prefer to download it yourself?** Get [FIELD-04-Installer.zip](https://github.com/smithjustinn84-netizen/field04-ai-monitor/releases/latest/download/FIELD-04-Installer.zip), unpack it and follow "Read me first.txt".

### Use it without the USB cable

The board can get its data by Bluetooth instead. It doesn't join any Wi-Fi network. It still needs power, from any USB charger. This needs board firmware 1.7 or newer, and a Mac: Linux and Windows still need the cable.

1. Plug the board into the Mac and run `field04 bluetooth on`.
2. When it says "Done", move the board to a charger. It connects by itself, usually within a minute.
3. If macOS asks whether "python" may use Bluetooth, allow it.

- **Only your Mac can use your board.** During step 1 the Mac makes a random key and gives it to the board through the cable. The two use it to recognise each other and to encrypt everything they send. Someone nearby can tell that a FIELD-04 board is there, but can't read it or control it.
- A board has one Mac at a time. To move it, plug it into the other Mac and run `field04 bluetooth on` there.
- When the board is plugged into the Mac, the cable is used. Firmware updates and setup only work over the cable.
- `field04 bluetooth off` stops it. The board forgets the key the next time it's plugged into that Mac.
- The key is in `.bluetooth-key`, next to `config.json`, and in the board's memory. Before you give the board away, turn Bluetooth off while it's plugged in.

### Linux and Windows

These are new, and haven't been tried with a real board yet. Set up the board with [Option A](#option-a-one-click-in-the-browser-no-tools-needed) first.

**Linux** uses the same line as the Mac. It needs a system with systemd. Most systems also need your permission before a program can use the board, so run this once: `field04 allow-usb`.

**Windows** 10 or 11: open PowerShell, paste this line and press Enter. It needs no administrator rights.

```powershell
irm https://raw.githubusercontent.com/smithjustinn84-netizen/field04-ai-monitor/main/install.ps1 | iex
```

Usage, chats, alerts and night dimming work the same way. The buttons use what the system offers:

| | Linux | Windows |
| --- | --- | --- |
| Volume and microphone | yes, with PipeWire or PulseAudio | yes |
| Play, next, previous | needs `playerctl` | yes |
| Name of what's playing | needs `playerctl` | no |
| Brightness, laptops only | yes | yes |
| Plain paste | needs `wl-clipboard` or `xclip` | yes |
| Hide others | no | yes, minimizes them |
| Keep awake, screenshot, lock | yes | yes |

The settings file and log are in `~/.local/share/field04` on Linux and `%LOCALAPPDATA%\FIELD-04` on Windows. `field04 uninstall` removes everything. Agents that run inside WSL aren't seen by the Windows version.

### Which AI agents it shows

You don't need all three. The screen shows only the agents on this Mac, and gives them the whole width. If you install another one later, it appears by itself.

| | Shown when the Mac has |
| --- | --- |
| Claude | the Claude app or the `claude` command |
| Codex | the `codex` command, or a ChatGPT or Codex app that includes it |
| Gemini | the Antigravity app or the `agy` command. Google's separate Gemini app doesn't count |

An agent with chats from the last two days is shown too, wherever it's installed.

Boards with firmware older than 1.2 keep three columns and say "Not installed" instead. To get the new layout, [update the firmware](#1-set-up-the-board).

### Multiple projects and threads

The bridge counts active threads across projects before choosing the seven chats to show. Two busy threads in the same project also show **2 working**. When one finishes, the avatar keeps working until the last one stops. Each thread can still send its own completion alert.

With firmware 1.10 and the updated bridge, tap a character or its nameplate in **Office** to see that agent's projects and threads. You can also tap the portrait on an AI card or in a Sessions row.

**Active** puts questions first, then groups work by project. **Recent** lists finished and inactive threads from the last two days. The bridge sends four entries at a time, so even a thread outside the seven main Sessions rows can appear here. Use **Previous** and **Next** to page through the list. Tap a row to read its longer title. The bottom-left button returns to the list or the page you came from. The list closes after 90 seconds without a touch.

- **Claude Code** uses the project folder and saved session name, including names the Mac desktop app stores separately. Claude Desktop Chat and Projects can show visible running sidebar labels with the optional helper below.
- **Codex** uses the local session logs and checks the read-only turn index when it matches the log. Internal reviews and subagents don't add extra threads. The logs also work on their own if the index is missing or behind.
- **Gemini** covers Antigravity projects and `agy` CLI conversations. The bridge uses the newest update for each conversation ID across the two lists. A mirrored chat counts once. Nested tasks don't add to the count.

These checks use local activity, including background projects. A remote thread needs a local activity record to appear. A tab left open by itself doesn't count as work. A short tag distinguishes unnamed threads and threads with the same title in the same project. If a workspace name is missing, the row shows the app or CLI when known.

### Jump to a thread

Firmware **1.15** and the matching bridge add shortcuts from Office, Sessions, alerts and the Inbox. Tap a speech bubble, the text of a Sessions row or an alert to open its conversation. From an agent's thread list, tap a row to see its title, then choose **Open thread**. Tapping the portrait still takes you to the list. The upper part of an AI card outside the portrait opens the app.

- Local Codex threads use the computer's Codex link handler. On Mac the bridge tries ChatGPT and Codex.
- On Mac, Claude Code sessions with matching Claude Desktop metadata use the desktop session link. Terminal-only sessions and the aggregate Claude Desktop activity indicator don't have that link.
- For Antigravity and other chats without a supported link, the detail button says **Open app**. If the computer rejects a link, the bridge also tries opening the app. An app can accept a link but fail to find an archived conversation.

The board only returns a temporary number for a displayed conversation. If a different task replaces it during a tap, try the new row or bubble.

### Claude desktop Chat and Projects on a Mac

Claude Code writes activity to local files. Desktop chats and project threads can run without updating those files. To include them, run `field04 claude-status` and enable **FIELD-04 Status** under **System Settings → Privacy & Security → Device Control and Data Access**. On older macOS versions this is called **Accessibility**. If the app isn't listed, click **+**, press ⇧⌘G and enter `~/Library/Application Support/FIELD-04/FIELD-04 Status.app`. The bridge picks up the change automatically. Leave Python's permissions unchanged.

If the switch is on but `field04 logs` still says **Claude Desktop unavailable** after a rebuild, macOS may have kept permission for an earlier build. Remove just the **FIELD-04 Status** entry with **−** and use **+** to add the installed copy again. Look for **Claude Desktop status connected** in the log while Claude is open.

The helper checks the English **Running** marker in Claude's sidebar and the Stop button in the reply controls every two seconds. Leave the thread selected or its running row visible in the sidebar. A project hidden in a collapsed section with no visible activity control can go undetected. The helper doesn't cover browser tabs or another computer's screen. **Code idle** or **Code only** means the bridge can't currently see the desktop controls.

Desktop activity appears as a single **Claude Desktop** row in Sessions. If Claude Code also reports work, its rows and context take precedence to avoid counting the same thread twice. A pending Code question always wins. When you open Claude's **Active** list, FIELD-04 Status 1.1 or later can provide visible running sidebar names. This can take a couple of seconds. A project label may be the only name the app exposes. A Stop button alone doesn't identify a chat. Desktop sidebar names aren't kept in Recent, and clearing the indicator doesn't send a completion alert. Disable the helper by setting `"claude_desktop": false` in `config.json`. You can also revoke its Accessibility access in System Settings.

### The office

![Claude, Codex and Gemini at their desks at dusk](preview/office.png)

Tap **Office** in the top bar to visit the crew. It also opens after three minutes without a touch while the board is connected and there is no active focus timer or alert. Tap the center footer to return to the previous page. The skyline follows your computer's local time, with daylight from 08:00 to 17:00, twilight on either side, and night from 20:00 to 06:00.

On **1.15**, the bubble over each busy desk shows its priority project, saved task name and elapsed time. A question takes priority over running work. When several tasks are running, the bubble follows the one whose context is on the desk. The clock starts at the recorded turn start when available, otherwise when the bridge saw work begin. **Live** means there's no start time yet. **Ask** and **Done** identify waiting and just-finished turns. Bubbles get out of the way during scenes and previews.

On **1.16**, open **Life** in the office footer. **Bonds** shows how Claude, Codex and Gemini get along and who the kitten likes best. Tap a pair for a preview. **Scenes** has ten chapters, including **Friends & rivals** and **Rare events**. Choose a scene, then use **Replay**, **Next** or **Done**. The preview cast can act out a full office even while a desk is empty. The plates and meters below still show the real occupants. Questions and alerts take priority.

| Bonds after four simulated days | Secret handshake preview |
| --- | --- |
| ![Claude and Codex are rivals and both are best friends with Gemini](preview/bonds.png) | ![Claude and Codex do their secret handshake with sample readings below](preview/handshake.gif) |

**Play guide** shows the gestures. Start in the upper window beside the clock when a regular is awake. Tap to knock, repeat to annoy the crew, hold and drag to give Claude a red dot to chase, pull down quickly to drop a snack, or swipe across to send a plane between desks. Tap a visiting kitten to pet it. Leaving during mischief and returning within a minute can catch the culprit.

Only spontaneous interactions that reach their key moment count toward bonds. Friends and rivals take at least two different days together. Best friends and archrivals need at least three. Favors, pranks and apologies can change the relationship, and time apart softens it. A guest never inherits a regular's bond. The board remembers the kitten's favorites and keeps small souvenirs such as doodles and a party photo. It saves the first memory locally, then batches changes every 30 minutes to limit flash wear. A sudden power loss can forget that last interval. These counters contain no project names, chat text or thread IDs.

**Guest bonds** arrive in firmware **1.18**. Open **Life → Bonds → Guest bonds**. Each card shows the guest's strongest connection. Tap it to compare all three coworkers. Tap a pair, then **Next** to sample their interactions. **‹ Bonds** takes you back to that guest. Previews, invitations and manual pranks leave relationship scores alone.

Sonnet can be Claude's best friend and Codex's archrival at the same time. A guest remembers the same coworkers after changing desks or flying back. Friends reach up for a high five. Rivals tug on a trophy or race at their keyboards. Each guest brings a different gift, and someone who went too far can offer a truce. The eight regular visitors have permanent places in the album. **Other models** holds four more, replacing an inactive guest only when a new one actually interacts. These entries use the provider and a fingerprint of the displayed model name. Custom names appear only while the guest is seated.

| Guest album with sample history | Sonnet's three relationships |
| --- | --- |
| ![The eight guests and their closest connections](preview/guest-roster.png) | ![Sonnet is best friends with Claude, rivals with Codex and warming up to Gemini](preview/guest-bonds.png) |

The clock sets the office routine. Weather is simulated locally. Extra arms require multiple active Codex jobs. Claude's paper pile grows after five minutes of reported work. A streak starts on the second new completion observed for the same agent within twelve minutes. Reconnecting establishes a fresh baseline. The crew starts rationing supplies at 85% of a known five-hour or weekly limit. Scenes never send commands to your AI apps.

Tap **Awards** in the footer to see what each agent has earned. The first completed turn puts a sprout on the desk. Five earn a pennant, and the trophy changes from bronze at 20 to silver at 50 and gold at 100. A guest earns credit for its home agent. Borrowed desks put away the owner's decorations until the owner returns. Pranks and previews don't earn anything.

| Office with a guest | Awards |
| --- | --- |
| ![A separate project and running time for each desk](preview/guest-work.png) | ![The crew's earned items and progress toward the next one](preview/awards.png) |

Starting with firmware 1.11, Claude's mugs, Codex's batteries and Gemini's flasks fill as usage rises. **CTX** shows the context used by the priority chat at that desk. If the window size is unknown, it shows the token count when available. **5 HR** and **WEEK** show the share of each limit used. Numbers turn amber at 75% and coral at 90%. **None** means no cap and **--** means no reading. Tap any meter to open that desk's threads.

**Guest desks** need firmware 1.12 and a matching bridge. When one app has multiple identified model families working or waiting for input, an extra model can borrow an empty or sleeping desk. Idle and just-finished owners keep their places. An owner returning to activity immediately gets the desk back. The guest's work stays accessible through its own app. A thread list closes if its desk changes hands.

Tap a model or its plaque to see its active and recent threads. Each guest has a separate context reading. **Shared** points to the app whose desk shows the account limits. The home desk keeps unassigned threads and uses the regular avatar if it represents several models. The AI and Sessions pages still group work by app.

Sonnet, Opus, Fable, Neon, Carbon, Astra and Sol have individual animations. Other named models get a visitor robot with their own name on the plaque. The thread list also shows model details when several models are in use. Effort settings such as Neon (High) and Neon (Low) share a desk. A thread without a reliable model label, including Claude Desktop Chat and Projects, stays with its regular agent.

**Hold the office clock** to preview all eight animated portraits above the live desks. Tap **Next** to change pages or **Done** to close. On firmware 1.13, tap a portrait to play a scene even when every desk is occupied. Tap the partner's name on the right to try a different coworker. **Reply** lets that coworker take the lead. **Replay** starts the scene again and **Cast** returns to the portraits. The preview never changes real assignments or prank history. It closes after 20 seconds of inactivity.

**Hold an avatar or its name** while a guest is seated and no scene is playing to start that character's prank. A short tap still opens threads. Sonnet draws a moustache, Neon charges up a coworker's hair and Fable's frog steals a biscuit. Opus conducts a dance, Carbon makes too much popcorn, Astra turns off gravity and Sol grows a flower that attracts a bee. The silver visitor robot copies a coworker's face. Claude can send a rocket-powered espresso, Codex builds a spring-loaded patting machine and Gemini delivers ducks by bubble.

**Flying visits** start in firmware 1.14. Even with all three desks occupied, a guest can swoop in on a little named saucer, prank an awake regular and fly away. The office shuffles all eight guests and skips anyone already seated. The saucer is part of the animation. All three desks keep their real work, meters and thread links.

![Carbon flies in above three occupied desks on a FIELD-04 running 1.15 with sample readings](preview/flyby.png)

**Hold Prank** to invite a guest immediately. If only one regular is available and nobody else can play, tap **Visit**. Otherwise, visits share the normal 45–120 second timer with the crew's pranks. After the first visit, one to three other pranks usually land between visits. A coworker who recognizes a returning culprit can send a paper plane after them. They remember a hit across office visits until the plane connects, twelve more visiting pranks land or the board restarts.

**Tap the clock** to cycle through the available stories. A kitten claims Codex's keyboard, Codex sends Claude coffee on a tiny cart, and Gemini trades hearts with a passing saucer. The stories also appear between pranks. The pilot visits automatically at night and can be called with the clock at any hour. Each scene needs its regular characters awake and available. The clock opens the guest preview if no story can play.

Look out the window for swallows and a balloon by day, an airship at twilight and a tiny visitor among the shooting stars at night. The background pauses during pranks, alerts and pending questions.

With at least two agents working or idle, tap **Prank** for a surprise or **Toss plane** for air mail. Tap **Boss!** mid-prank to catch the crew slacking. Tapping empty space below the upper window returns to the previous page, with a brief double take if you catch them playing ball.

On firmware 1.9 the crew also plays on its own after 45–120 seconds of quiet in the office. Claude will do almost anything for coffee. Codex can build a paper-plane launcher. Gemini can grab a cursor or put a coworker in a bubble. Some scenes need all three agents, and the disco ball only drops at night.

Look for a tiny portrait before payback. The crew remembers who actually got hit, even if you leave the office. A catch earns no grudge. Scores fade after twelve other pranks, clear on reboot and never chain off a retaliation. Visitors keep a separate score during a split. A desk changing hands clears any visiting scores involving that desk. Friendly stories leave both sets of scores alone. Only working and idle agents participate. An alert or a pending question stops the action. The jokes never send commands or change agent status.

The office and dashboard share the same live state. **Your turn** means a recorded question or plan approval. It takes priority over work in another chat. A completed turn gets a **Finished** animation for 30 seconds. For Gemini, the bridge must see a running chat return to idle or report success. Known failures and cancellations don't trigger a finish.

Ordinarily a quiet task becomes idle after 15 minutes and falls asleep after six hours. A quiet Codex turn can stay active if the current index still says it's running and the original process still has that log open. An Antigravity chat with a delayed running status also needs recent writes to its open chat database. An unresolved recorded question stays visible while the chat remains on the recent list.

The office requires board firmware 1.8 or later. Update the bridge too so finished and idle chats get their correct labels.

### Review, Build, Desks and Daily

Firmware **1.17** and the matching bridge add four tabs. Tap **Review** in the dashboard header, or tap **Review** or **Daily** in the upper right of the office.

**Live work.** The crew turns pages, types, runs tests or uses a magnifying glass when the bridge recognizes the corresponding tool. Each cue fades after 25 seconds. Other tools keep the normal working animation. A recorded question raises a hand. An explicitly failed turn gets a smoking terminal for one minute. A cancellation or a quiet stretch never counts as a failure. To see all six, tap **Desks → Try motions → Next**. The examples leave your tasks and totals alone.

**Review** collects questions, confirmed failures from the last 24 hours, a broken GitHub build, working threads silent for at least five minutes and usage limits at 90% or projected to fill before reset. It checks beyond the seven rows on Sessions. Tap a row to open the thread or its app, the failed build, or the usage forecast.

**Build** follows the newest GitHub Actions run on one branch. The little server at the top left shows job progress, turns green on success and flashes red on failure. Tap a red server to open the failed job on your computer, or the run if job details are unavailable. Other colors open the details page.

This project's source checkout watches its own public `main` branch. Installer copies start with monitoring off. To watch a different project, sign in to the GitHub CLI (`gh`) on the bridge computer and add `"github": {"repo": "owner/repository", "branch": "main"}` to `config.json`. Use `"github": false` to disable it. The bridge reads run and job status every 15 seconds during a run and every minute otherwise. Credentials stay with `gh`. The board can open the current result but cannot start or retry a workflow.

**Desks** lets you cycle each agent's furniture. Auto shows the latest unlock. The lamp, arcade, bookshelf, orrery and royal desk unlock at 1, 5, 20, 50 and 100 completed turns. The visiting kitten grows at 5, 25 and 100 combined turns. The skyline uses local time and Northern Hemisphere seasons. Weather is decorative and uses no location services. Set `"weather"` to `"clear"`, `"rain"`, `"snow"`, `"petals"` or `"leaves"` to override it.

**Daily** prints today's and yesterday's completed turns, leading projects, awards and pranks. Project names come from chats still available locally. The evening edition appears once between 6 and 10 pm after three minutes without a touch when there is news and the office is quiet. It returns to the office after 20 seconds. On upgrade, the paper can recover finishes still in your inbox. Prank totals start with this version.

The animation below uses the firmware simulator. The four screens come from a FIELD-04 running 1.17. All use fictional tasks and builds.

![The six work animations, a passing kitten and the server display](preview/office-tools.gif)

| Needs attention | GitHub Actions |
| --- | --- |
| ![Question, failed turn, failed job and quiet task](preview/review.png) | ![The server tracks a deployment in progress](preview/build-progress.png) |
| **Desk workshop** | **The Office Daily** |
| ![Individual furniture choices and the cat's growth](preview/desk-workshop.png) | ![The evening edition with leading projects and awards](preview/daily.png) |

### Alerts

A banner appears across the top of the screen when an agent finishes a task or needs an answer. Tap it to [jump to the thread](#jump-to-a-thread) where supported, or tap **OK** to close it. A "Finished" banner goes away after 15 seconds. A question banner can stay for up to 30 minutes. Dismissing it keeps the question on the agent and session until answered.

| | Finished | Needs your answer |
| --- | --- | --- |
| Claude Code | yes | questions and plans to approve |
| Claude desktop Chat and Projects | no | no |
| Codex | yes | no, it doesn't record this |
| Gemini | yes | no, it doesn't record this |

There's no alert when an agent waits for permission to run a command, because none of them record that. A banner doesn't wake a screen you turned off with **Sleep**.

These settings go in `config.json`, and changes apply straight away:

| Setting | Normally | |
| --- | --- | --- |
| `"alert_finished"` | `true` | |
| `"alert_needs_input"` | `true` | |
| `"alert_after_seconds"` | `20` | shorter tasks finish without an alert |

Boards with firmware older than 1.4 show a short message at the bottom instead.

### Completion inbox

Tap **Inbox** on the dashboard or in Office to see the latest 64 completed turns from the past two days. The number on the button counts unread finishes. **All** includes read items. **Unread** shows what still needs review. Tap an entry for the full title and the **Open** and **Mark read** controls. **Mark all read** covers every page up to the newest finish shown when you tapped it.

Opening an item from its banner or the Inbox marks it read when the computer accepts the request. **OK** on a banner only dismisses the banner. The inbox and awards count successful turns the bridge sees go from working to finished, even with alerts disabled or the display disconnected. They start with the updated bridge. Earlier history, interrupted work, failures, questions and the Claude Desktop activity flag don't count. Several turns in one chat can each earn credit.

![Completion inbox with read and unread turns](preview/inbox.png)

### Night dimming

From 22:00 to 07:00 the screen is dimmed to 40%. Touch it for full brightness, and it dims again 20 seconds after the last touch. Alerts still appear, at the dimmed level.

To change this, add a line to `config.json`. Changes apply straight away:

```json
"night": {"from": "23:30", "to": "06:00", "brightness": 25}
```

- `"brightness": 0` turns the screen off at night. A touch wakes it, and alerts don't.
- `"night": false` turns dimming off.

The board's backlight can only be on or off, so dimming darkens the picture and a faint glow stays. In a very dark room, `0` works better. This needs firmware 1.5 or newer on the board.

### AI usage limits

Context and recent chats show up by themselves. For the usage limits, the Mac needs:

| | |
| --- | --- |
| Claude | the `claude` command (Claude Code), signed in |
| Gemini | the `agy` command (Antigravity), signed in: `curl -fsSL https://antigravity.google/cli/install.sh \| bash` |
| Codex | nothing extra; the numbers update when you use Codex |

If you install `claude` or `agy` later, sign in and run `field04 restart` (or re-run the installer if the command lives outside `~/.local/bin`).

### Usage forecast

Tap **Forecast** in the top bar or either limit on an AI card. During a focus session, the timer occupies the top shortcut, so use the limits. The solid bar shows the percentage already used. The lighter extension shows projected use at reset. If you could reach the cap first, both the card and the forecast show the estimated time remaining in amber.

The estimate assumes your average rate since the start of that allowance continues. It uses the reported reset time and window length, including Codex's own window lengths. A burst of use or a long break can change it. The bridge needs about ten minutes of a five-hour window or an hour of a week before estimating. Missing resets, stale readings over an hour old or an estimate whose deadline has already passed give no prediction. **No cap**, **No reading** and **No use yet** are separate states.

![Five-hour and weekly projections, reset times and limits at risk](preview/forecast.png)

## Day-to-day commands (`field04`)

The installer adds the `field04` helper command to `~/.local/bin/field04`:

```bash
field04 status      # bridge state, USB board detection, and recent log lines
field04 logs -f     # follow ~/Library/Logs/field04-bridge.log live
field04 restart     # restart the bridge (e.g. after installing agy or claude)
field04 claude-status  # request access for the optional Mac desktop activity helper
field04 stop        # pause the bridge
field04 start       # start the bridge
field04 print       # print the live JSON payload without touching the board
field04 bluetooth on   # use the board without the USB cable (or: off)
field04 flash       # pause bridge, flash latest release binary, and restart
field04 uninstall   # remove FIELD-04 from this Mac
```

Under the hood, the LaunchAgent is `~/Library/LaunchAgents/local.field04-bridge.plist` and the log is `~/Library/Logs/field04-bridge.log`.

`config.json`, in `~/Library/Application Support/FIELD-04`, holds the context window size of each Claude model, separately for the desktop app and the terminal. Models that aren't listed show tokens without a percentage.

### Uninstall

```bash
field04 uninstall
# or:
bash ~/Library/Application\ Support/FIELD-04/Uninstall\ FIELD-04.command
```

## Privacy

The private `.office.json` beside `config.json` holds lifetime counts, desk choices and a bounded inbox of completion times, read flags, agent numbers, event numbers and hashed chat references. It keeps two calendar days of totals, awards, prank counts and up to 256 hashed chat references per day for the paper. The bridge looks up titles and projects in local records. No message text, titles, paths or raw thread IDs are saved in that file. If a chat disappears, its entry can still be marked read. Stop the bridge and delete just `.office.json` to reset the inbox, awards, desks and paper together.

The bridge reads usage and chat titles from files that Claude Code, Codex and Antigravity keep on your Mac, and sends them only to the board, over USB or, if you turn it on, encrypted over Bluetooth. It doesn't read your login tokens. To get the limits, it runs `claude -p "/usage"` and `agy usage --json`, which use your existing sign-ins.

Accessibility is a broad macOS permission. Only the separate FIELD-04 Status app needs it. The app checks Claude's control labels locally and normally sends one activity flag through a private channel. While Claude's Active list is open, the bridge can request visible sidebar names marked Running. The helper doesn't request message bodies, input values, window titles or URLs. It stops when the bridge disconnects. The thread view uses saved display names and workspace labels. It doesn't substitute a first message for a missing title or send full local folder paths.

## Work on it

- `field04_office.py` handles tool cues, the daily editions, seasonal scenery and the optional GitHub Actions monitor. Keep it next to `field04_bridge.py`.
- `field04_pc.py`: the Linux and Windows versions of the controls. `installer/build-pc.sh OUT` packages both systems' installers.
- `field04_bridge.py`: the main program. With [uv](https://docs.astral.sh/uv/), `uv run --script field04_bridge.py --print` shows the data without needing a board.
- `macos/build-status.sh` builds the optional Mac helper beside the bridge using Apple command line tools. Run `open -ng "./FIELD-04 Status.app" --args --request` once to request permission for a source checkout. The Mac installer build includes this helper automatically.
- `firmware/`: the board's program (PlatformIO, LVGL) and `firmware/flash.sh`. When you change it, raise `FW` in `main.cpp`: boards are only sent a higher version.
- `tests/run.sh`: tests concurrent agent activity, alerts, night dimming, Bluetooth and updates with a stand-in board. Run `pio run` in `firmware/` once first.
- Run `firmware/sim/preview.sh OUT` after building the firmware to render each page and test touches, all six throw directions, scheduling, grudge expiry, alerts, seat handoffs and frame cleanup.
- Run `FIELD04_SOAK=1 firmware/sim/preview.sh OUT` to simulate 14 office hours over seven dates with two restarts. Set `FIELD04_PLUS=1` too to exercise the live desk animations, server and seasonal weather. Add `FIELD04_SPLITS=1` to alternate between full offices and visitors changing desks. It saves the album at the end of each day.
- With Pillow installed, run `python3 firmware/sim/life_gallery.py OUT/sim OUT/life` to make an offline `index.html`, two highlights and a GIF for each of the 67 scenes. Allow about 5 GB of temporary space. To record a smaller raw sample, run `(cd OUT && FIELD04_LIFE=48 FIELD04_LAST=57 ./sim)` for the ten rare events.
- With Pillow installed, `python3 firmware/sim/office_gif.py OUT/sim OUT/office-tools.gif --tools` records all six work cues with sample data.
- With Pillow installed, `python3 firmware/sim/office_gif.py OUT/sim OUT/office.gif` captures three exchanges without waiting for the automatic timer. Use `python3 firmware/sim/office_gif.py OUT/sim OUT/pranks --reel` for the original crew's pranks and a reproducible revenge sequence.
- Run `python3 firmware/sim/office_gif.py OUT/sim OUT/duets --duets` for eight guest pranks, three crew replies, the clock preview and a delayed payback. Use `FIELD04_DUETS=1 firmware/sim/preview.sh OUT` for the same clips as raw RGB565LE streams. Allow about 1.8 GB of temporary space for the raw recordings.
- Run `python3 firmware/sim/office_gif.py OUT/sim OUT/flybys --flybys` for all eight flying guests and a returning guest who gets a paper plane back. The simulator uses three occupied desks and synthetic readings. Allow about 1.4 GB of temporary space.
- Run `python3 firmware/sim/office_gif.py OUT/sim OUT/bonds --bonds` for the guest album, all eight gifts, friendly and competitive visits, and two desk exchanges. Allow about 1.6 GB of temporary space. The example histories and tasks are fictional.
- Use `FIELD04_GUESTS=1 firmware/sim/preview.sh OUT` to also record the guest handoffs, preview and three stories as 800 × 480 RGB565LE streams at 55 ms per frame. These use fictional projects.
- `docs/`: the zero-install WebSerial flasher deployed to GitHub Pages by `.github/workflows/release-firmware.yml`.
- `installer/`: the Mac installer and `field04` CLI helper. If the bridge needs a new Python package, add it to `requirements.txt` with its hashes (`uv pip compile --universal --generate-hashes`).
- `install.sh`: the one-line install, which downloads the latest release.

### Publish a new version

Commit and push your changes, then run this with the new version number:

```bash
installer/release.sh v1.0.2
```

It builds the Mac installer, takes `field04-firmware.bin` from GitHub's own build of the same commit (waiting for it if needed), publishes both to a GitHub release, and starts the GitHub Actions run that updates the WebSerial flasher page. The page always offers the latest release, not unreleased changes on `main`.

## License

The code is under the [MIT License](LICENSE). The Barlow font is under the [SIL Open Font License](firmware/fonts/OFL.txt).
