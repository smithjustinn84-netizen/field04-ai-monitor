"""Render real panel animations. Use --reel, --duets, --flybys or --bonds for sets of scenes."""
import argparse
import os
import subprocess
import tempfile
from pathlib import Path

from PIL import Image

SIZE = 800, 480
STRIDE = 800 * 480 * 2
SCENES = (
    "coffee", "fishing", "laser", "bubble", "sticky-note", "snack", "unplugged",
    "tickle", "paper-war", "boss", "rave", "photocopier", "conspiracy", "resignation",
    "catch", "duck", "air-mail", "bubble-fox", "launcher",
)
DUETS = (
    "sonnet", "neon", "fable", "opus", "carbon", "astra", "sol", "visitor",
    "claude", "codex", "gemini", "guest-theatre", "guest-payback",
)
FLYBYS = DUETS[:8] + ("return-mail",)


def read(stream):
    raw = stream.read(STRIDE)
    if not raw:
        return None
    return Image.frombytes("RGB", SIZE, raw, "raw", "BGR;16")


def encode(paths, output):
    # One palette per clip keeps the sky still. Sample the whole action,
    # including small colored props, dimmed lights and the final expression.
    strip = Image.new("RGB", (400, len(paths) * 8 * 240))
    for index, path in enumerate(paths):
        count = path.stat().st_size // STRIDE
        with path.open("rb") as stream:
            for i in range(8):
                stream.seek(i * count // 8 * STRIDE)
                thumb = read(stream).resize((400, 240), Image.Resampling.NEAREST)
                strip.paste(thumb, (0, 240 * (index * 8 + i)))
    palette = strip.quantize(255)
    frames, durations = [], []
    for path in paths:
        with path.open("rb") as stream:
            while frame := read(stream):
                frames.append(frame.quantize(palette=palette, dither=Image.Dither.NONE))
                # Half beats take 55 ms on the panel. GIF stores centiseconds.
                durations.append(60 if len(frames) % 2 else 50)
    frames[0].save(output, save_all=True, append_images=frames[1:], duration=durations,
                   loop=0, optimize=False)


def render(sim, output, reel=False, duets=False, flybys=False, tools=False, bonds=False):
    output = Path(output)
    with tempfile.TemporaryDirectory() as tmp:
        folder = Path(tmp)
        if bonds:
            subprocess.run([str(Path(sim).resolve())], env={**os.environ, "FIELD04_GUEST_BONDS": "1"},
                           cwd=tmp, check=True)
            output.mkdir(parents=True, exist_ok=True)
            for name in ("album", "roster", "bonds"):
                with (folder / f"guest-{name}.raw").open("rb") as screen:
                    read(screen).save(output / f"guest-{name}.png")
            for path in sorted(folder.glob("guest-*.rgb565")):
                name = path.stem
                if name.startswith("guest-flight-"):
                    name = DUETS[int(name.split("-")[-1]) - 1] + "-gift"
                encode([path], output / (name + ".gif"))
            encode([folder / f"guest-{name}.rgb565" for name in ("handshake", "trophy")],
                   output / "guest-friends.gif")
            return
        if tools:
            env = {**os.environ, "FIELD04_BULLETIN": "1", "FIELD04_TOOLS": "1"}
            subprocess.run([str(Path(sim).resolve())], env=env, cwd=tmp, check=True)
            encode([folder / "work-tools.rgb565", folder / "work-alerts.rgb565"], output)
            return
        if flybys:
            mode = "FIELD04_FLYBYS"
        else:
            mode = "FIELD04_DUETS" if duets else "FIELD04_REEL" if reel else "FIELD04_OFFICE"
        subprocess.run([str(Path(sim).resolve())], env={**os.environ, mode: "1"}, cwd=tmp, check=True)
        if duets or flybys:
            output.mkdir(parents=True, exist_ok=True)
            names, pattern = (FLYBYS, "flyby-*.rgb565") if flybys else (DUETS, "duet-*.rgb565")
            for name, path in zip(names, sorted(folder.glob(pattern)), strict=True):
                encode([path], output / (name + ".gif"))
            return
        if not reel:
            encode([folder / "office.rgb565"], output)
            return
        output.mkdir(parents=True, exist_ok=True)
        paths = sorted(folder.glob("scene-*.rgb565"))
        for name, path in zip(SCENES, paths, strict=True):
            encode([path], output / (name + ".gif"))
        encode(paths[-3:], output / "revenge.gif")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("sim")
    parser.add_argument("output", help="GIF path, or an output directory for a set of scenes")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--reel", action="store_true")
    mode.add_argument("--duets", action="store_true")
    mode.add_argument("--flybys", action="store_true")
    mode.add_argument("--bonds", action="store_true", help="Guest album, gifts, sky high five and rivalries")
    mode.add_argument("--tools", action="store_true", help="Show all six work cues in the office")
    render(**vars(parser.parse_args()))
