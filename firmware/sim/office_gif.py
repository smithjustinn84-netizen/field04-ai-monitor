"""Render the three paper-plane exchanges from the compiled simulator. Requires Pillow."""
import os
import subprocess
import sys
import tempfile
from pathlib import Path

from PIL import Image


def render(sim, output):
    size = 800, 480
    stride = 800 * 480 * 2
    with tempfile.TemporaryDirectory() as folder:
        subprocess.run([str(Path(sim).resolve())], env=dict(os.environ, FIELD04_OFFICE="1"), cwd=folder, check=True)
        with open(Path(folder) / "office.rgb565", "rb") as stream:
            frames, durations = [], []
            # One shared palette keeps the sky still instead of shimmering
            # when a character's colors change. Sample the plane in flight.
            stream.seek(32 * stride)
            palette = Image.frombytes("RGB", size, stream.read(stride), "raw", "BGR;16").quantize(255)
            stream.seek(0)
            while raw := stream.read(stride):
                frame = Image.frombytes("RGB", size, raw, "raw", "BGR;16")
                frames.append(frame.quantize(palette=palette, dither=Image.Dither.NONE))
                # GIF delays are in centiseconds. Spread 56 ms over five frames.
                durations.append((60, 50, 60, 50, 60)[(len(frames)-1) % 5])
        frames[0].save(output, save_all=True, append_images=frames[1:], duration=durations, loop=0, optimize=False)


if __name__ == "__main__":
    render(*sys.argv[1:])
