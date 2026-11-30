"""Verify every M14.11 image in the rendered public handbook against the checked-out source bytes."""
import argparse
from concurrent.futures import ThreadPoolExecutor
from datetime import datetime, timezone
import hashlib
import json
from pathlib import Path
import re
import subprocess
from urllib.parse import unquote, urlsplit
from urllib.request import urlopen

from audit import fetch, ROOT, SITE


def sources():
    handbook = ROOT / "docs/handbook"
    guides = {}
    for guide in sorted(handbook.glob("*.md")):
        markdown = guide.read_text(encoding="utf-8")
        paths = re.findall(r"^!\[[^\]]+\]\(([^)]+)\)", markdown, re.M)
        captures = [(handbook / path).resolve().relative_to(ROOT).as_posix()
                    for path in paths if "m1411/" in path or "evidence/M14/11/" in path]
        if captures:
            guides[guide.stem] = captures
    return guides


def rendered_images(item):
    guide, paths = item
    url = f"{SITE}/blog/docs-handbook-{guide}"
    page = fetch(url)
    found, missing = {}, []
    if page["status"] == 200 and not page.get("soft_404"):
        for path in paths:
            matches = [image for image in page["images"]
                       if unquote(urlsplit(image).path).endswith("/" + path)]
            if len(matches) == 1:
                found[path] = matches[0]
            else:
                missing.append(path)
    else:
        missing.extend(paths)
    return dict(guide=guide, url=url, status=page["status"], missing=missing, images=found)


def check_image(pair):
    (source, url) = pair
    expected = hashlib.sha256((ROOT / source).read_bytes()).hexdigest()
    try:
        with urlopen(url, timeout=25) as response:
            observed = hashlib.sha256(response.read()).hexdigest()
    except OSError as error:
        return dict(path=source, url=url, expected_sha256=expected,
                    error=str(error), passed=False)
    return dict(path=source, url=url, expected_sha256=expected, observed_sha256=observed,
                passed=observed == expected)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path,
                        default=ROOT / "build/m14-native/stage11/handbook-public-audit.json")
    args = parser.parse_args()
    commit = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip()
    with ThreadPoolExecutor(max_workers=8) as pool:
        pages = list(pool.map(rendered_images, sources().items()))
        targets = sorted({pair for page in pages for pair in page["images"].items()})
        checked = list(pool.map(check_image, targets))
    passed = bool(checked) and all(image["passed"] for image in checked) and not any(
        page["missing"] for page in pages
    )
    report = dict(passed=passed, website=SITE, source_commit=commit,
                  checked_at=datetime.now(timezone.utc).isoformat(),
                  distinct_source_images=len({image["path"] for image in checked}),
                  urls_checked=len(checked), articles=pages, images=checked)
    args.output.parent.mkdir(exist_ok=True, parents=True)
    args.output.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(f"{len(pages)} articles, {report['distinct_source_images']} images, "
          f"{len(checked)} URLs, pass={passed}")
    if not passed:
        raise SystemExit(1)


if __name__ == "__main__":
    main()
