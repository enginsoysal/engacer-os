"""Verify QEMU screen captures against independently rendered Windows D3D9 pixels."""
import argparse
import hashlib
import json
import subprocess
from pathlib import Path

from PIL import Image


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("startup_report", type=Path)
    parser.add_argument("windows_reference", type=Path)
    args = parser.parse_args()
    report = json.loads(args.startup_report.read_bytes())
    captures = report["captures"]
    markers = ["M14_D3D9_FRAME_ONE", "M14_D3D9_FRAME_TWO"]
    if not report["passed"] or [capture["text"] for capture in captures] != markers:
        raise RuntimeError("The exact-PE startup run did not capture both presented frames")
    reference = subprocess.run([args.windows_reference.resolve()], capture_output=True, check=True, timeout=30)
    size = 64
    frame_bytes = size * size * 4
    if len(reference.stdout) != len(markers) * frame_bytes or b"M14_D3D9_PIXELS_PASS" not in reference.stderr:
        raise RuntimeError("The Windows reference did not read back both frames")
    results = []
    def pixels(image):
        data = image.tobytes()
        return zip(data[::3], data[1::3], data[2::3])

    for frame, capture in enumerate(captures):
        path = args.startup_report.parent / capture["file"]
        digest = hashlib.sha256(path.read_bytes()).hexdigest()
        if digest != capture["sha256"]:
            raise RuntimeError(f"Capture hash mismatch: {path.name}")
        source = reference.stdout[frame * frame_bytes:(frame + 1) * frame_bytes]
        rgb = [(source[i + 2], source[i + 1], source[i]) for i in range(0, frame_bytes, 4)]
        colors = set(rgb)
        with Image.open(path) as png:
            image = png.convert("RGB")
            points = [(index % image.width, index // image.width)
                      for index, value in enumerate(pixels(image)) if value in colors]
            if len(points) != size * size:
                raise RuntimeError(f"{path.name}: expected {size * size} frame pixels, found {len(points)}")
            left = min(x for x, _ in points)
            top = min(y for _, y in points)
            actual = list(pixels(image.crop((left, top, left + size, top + size))))
            if actual != rgb:
                raise RuntimeError(f"{path.name}: captured frame differs from Windows readback")
        results.append({"screen_origin": [left, top], "matching_pixels": len(rgb),
                        "capture_sha256": digest})
    print(json.dumps({"build_id": report["build_id"], "source_commit": report["source_commit"],
                      "iso_sha256": report["iso_sha256"], "captures": results,
                      "windows_readback_sha256": hashlib.sha256(reference.stdout).hexdigest(),
                      "passed": True}, indent=2))


if __name__ == "__main__":
    main()
