"""Build a portable gallery of the 1.16 office scenes from the LVGL simulator."""
import argparse
import base64
import io
import json
import os
from pathlib import Path
import subprocess
import tempfile

from PIL import Image

from office_gif import SIZE, STRIDE, encode, read


# Use the same chapter order as Life > Scenes on the touchscreen.
CHAPTERS = [
    ("Friends & rivals", 1, 10), ("Rare events", 48, 57),
    ("Claude", 11, 16), ("Codex", 17, 22), ("Gemini", 23, 28),
    ("Kitten", 29, 35), ("Day & night", 36, 43), ("Weather", 44, 47),
    ("Work cues", 58, 63), ("Window play", 64, 67),
]
HIGHLIGHTS = {"social": (2, 10, 8, 9), "rare": (52, 51, 57)}


def encoded(data):
    return base64.b64encode(data).decode("ascii")


def check_gif(path, beats):
    with Image.open(path) as gif:
        if gif.size != SIZE or gif.info.get("loop") != 0:
            raise ValueError(f"Unexpected panel size or loop in {path}")
        total = 0
        for frame in range(gif.n_frames):
            gif.seek(frame)
            total += gif.info["duration"]
        if total != beats * 110:
            raise ValueError(f"Unexpected duration in {path} ({total} ms)")


def package(raw, output):
    """Bundle validated clips and thumbnails into a single offline file."""
    records = {}
    for line in (raw / "life.tsv").read_text().splitlines():
        key, caption, length, impact = line.split("\t")
        scene, beats = int(key), int(length)
        gif = output / "clips" / f"{scene:02}.gif"
        check_gif(gif, beats)
        with (raw / f"life-{scene:02}.rgb565").open("rb") as clip:
            clip.seek(int(impact) * 2 * STRIDE)
            thumb = read(clip).crop((0, 0, 800, 352)).resize((200, 88), Image.Resampling.NEAREST)
            png = io.BytesIO()
            thumb.save(png, "PNG")
        records[scene] = dict(name=caption, id=scene, beats=beats,
                              still=encoded(png.getvalue()), gif=encoded(gif.read_bytes()))
    for name, scenes in HIGHLIGHTS.items():
        check_gif(output / f"{name}.gif", sum(records[i]["beats"] for i in scenes))
    chapters = [{"name": name, "ids": list(range(lo, hi + 1))} for name, lo, hi in CHAPTERS]
    if sorted(k for chapter in chapters for k in chapter["ids"]) != sorted(records):
        raise ValueError("Update CHAPTERS to cover each scene exactly once")
    data = json.dumps([chapters, records], separators=(",", ":")).replace("<", r"\u003c")
    html = Path(__file__).with_name("life_gallery.html").read_text()
    (output / "index.html").write_text(html.replace("/*OFFICE_DATA*/", data))


def render(sim, output):
    (output / "clips").mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as folder:
        raw = Path(folder)
        subprocess.run([str(sim.resolve())], cwd=raw, check=True,
                       env={**os.environ, "FIELD04_LIFE": "1", "FIELD04_LAST": str(max(c[2] for c in CHAPTERS))})
        for file in sorted(raw.glob("life-??.rgb565")):
            encode([file], output / "clips" / (file.stem[-2:] + ".gif"))
        for name, scenes in HIGHLIGHTS.items():
            encode([raw / f"life-{i:02}.rgb565" for i in scenes], output / f"{name}.gif")
        package(raw, output)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("sim", type=Path)
    parser.add_argument("output", type=Path)
    render(**vars(parser.parse_args()))
