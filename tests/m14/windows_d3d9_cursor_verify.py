"""Check the exact cursor hotspot, pixels and hide restoration in QEMU captures."""
import hashlib
import json
from pathlib import Path
import sys

from PIL import Image, ImageChops, ImageDraw


def verify(report_path):
    report = json.loads(report_path.read_bytes())
    captures = report["captures"]
    markers = ["M14_D3D9_CURSOR_SHOWN", "M14_D3D9_CURSOR_HIDDEN"]
    if report["native_exit"] != 0 or [capture["text"] for capture in captures] != markers:
        raise ValueError("The guest did not complete the cursor state sequence")
    for shown, capture in zip((True, False), captures, strict=True):
        path = report_path.parent / capture["file"]
        if hashlib.sha256(path.read_bytes()).hexdigest() != capture["sha256"]:
            raise ValueError(f"{path.name}: capture hash differs")
        with Image.open(path) as image:
            actual = image.convert("RGB")
        expected = Image.new("RGB", (1280, 800), (17, 34, 51))
        if shown:
            # The 16x16 solid quadrant starts at position minus hotspot.
            ImageDraw.Draw(expected).rectangle((296, 235, 311, 250), fill=(255, 0, 255))
        if actual.size != expected.size or ImageChops.difference(actual, expected).getbbox():
            raise ValueError(f"{path.name}: incorrect cursor pixels or background")
    return {"passed": True, "shown_pixels": 256, "hidden_pixels": 0,
            "position": [300, 240], "hotspot": [4, 5]}


if __name__ == "__main__":
    print(json.dumps(verify(Path(sys.argv[1])), indent=2))
