"""Verify physical captures from the fullscreen variant of windows_d3d9_probe.c."""
import hashlib
import json
import sys
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw


def verify(path):
    report = json.loads(path.read_bytes())
    markers = ["M14_D3D9_FRAME_ONE", "M14_D3D9_FRAME_TWO"]
    cleanup = report.get("image_cleanup")
    if cleanup is None:
        markers.append("M14_D3D9_FULLSCREEN_RELEASED")
        tail_ok = (report["native_state"] == 2 and report["native_exit"] == 0
                   and "M14_D3D9_PIXELS_PASS" in report["native_output"])
        captures = report["captures"]
    else:
        before = cleanup["before_launch"]
        tail_ok = (report["native_state"] == 3 and report["native_exit"] == 67
                   and cleanup["at_captures"] == [before + 1000] * 2
                   and cleanup["after_exit"] == before)
        captures = [*report["captures"], cleanup["capture"]]
    if (not tail_ok
            or not report["observed_original"]
            or [capture["text"] for capture in report["captures"]] != markers):
        raise ValueError("The fullscreen executable did not complete all checks")
    images = []
    for capture in captures:
        data = path.parent / capture["file"]
        if hashlib.sha256(data.read_bytes()).hexdigest() != capture["sha256"]:
            raise ValueError(f"{data.name}: capture hash differs")
        with Image.open(data) as image:
            images.append(image.convert("RGB"))
    if any(image.size != (1280, 800) for image in images):
        raise ValueError("Expected the 1280×800 physical test profile")

    frames = []
    for index, (background, foreground) in enumerate((
        ((20, 151, 173), (228, 155, 35)),
        ((231, 28, 41), (107, 232, 249)),
    )):
        expected = Image.new("RGB", images[index].size, background)
        x = 6 + index * 24
        ImageDraw.Draw(expected).polygon(((x, 6), (x + 23, 6), (x, 29)), fill=foreground)
        diff = ImageChops.difference(images[index], expected)
        cursor_box = diff.getbbox()
        if cursor_box is None:
            changed = 0
        else:
            left, top, right, bottom = cursor_box
            if not (32 <= left < right <= 1248 and 32 <= top < bottom <= 736
                    and right - left <= 16 and bottom - top <= 24):
                raise ValueError(f"Frame {index + 1}: difference outside cursor-sized interior")
            pixels = diff.crop(cursor_box).tobytes()
            changed = sum(pixels[i:i + 3] != b"\0\0\0" for i in range(0, len(pixels), 3))
        frames.append({"matching_pixels": 1280 * 800 - changed, "cursor_box": cursor_box})
    if frames[0]["cursor_box"] != frames[1]["cursor_box"]:
        raise ValueError("The captured cursor did not stay in place")
    bar_samples = [(0, 799), (640, 780), (1279, 799)]
    if any(images[2].getpixel(point) != (11, 25, 34) for point in bar_samples):
        raise ValueError("Taskbar pixels were not restored after release")
    return {"build_id": report["build_id"], "source_commit": report["source_commit"],
            "iso_sha256": report["iso_sha256"], "frames": frames,
            "taskbar_samples": bar_samples, "passed": True}


if __name__ == "__main__":
    print(json.dumps(verify(Path(sys.argv[1])), indent=2))
