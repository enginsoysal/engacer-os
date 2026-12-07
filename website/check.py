"""Verify deployed static bytes, downloads and frozen M4.5 evidence."""
import argparse
from datetime import datetime, timezone
import hashlib
import json
from pathlib import Path
import subprocess
from urllib.request import Request, urlopen

ROOT = Path(__file__).resolve().parents[1]


def require(condition, detail):
    if not condition:
        raise AssertionError(detail)


def verify(base, directory):
    checks = []
    for file in sorted(directory.rglob("*")):
        if not file.is_file():
            continue
        relative = file.relative_to(directory).as_posix()
        with urlopen(Request(base.rstrip("/") + "/" + relative,
                             headers={"Cache-Control": "no-cache"}), timeout=30) as response:
            data = response.read()
            require(response.status == 200, f'Unexpected HTTP status for {relative}: {response.status}')
            require(data == file.read_bytes(), f"Deployed bytes differ: {relative}")
            checks.append({"path": relative, "status": response.status,
                           "sha256": hashlib.sha256(data).hexdigest(),
                           "content_type": response.headers.get("Content-Type")})
    snapshot = json.loads((directory / "snapshot.json").read_text(encoding="utf-8"))
    require(len(snapshot["docs"]) >= 53, "Insufficient documents in snapshot")
    require("docs/handbook/vmware-storage.md" in snapshot["docs"], "Missing VMware storage guide")
    release = next(r for r in snapshot["releases"] if r["tag_name"] == "m45-v0.4.5")
    require(not release["prerelease"], "M4.5 release is marked as a prerelease")
    iso = next(a for a in release["assets"] if a["name"] == "EngineOS-M45.iso")
    require(iso["digest"] == "sha256:774ea677c74a7d593fb392160833a8f70c42af69a54a2b44f47b4bbc401ddc03",
            "Unexpected M4.5 ISO digest")
    for asset in release["assets"]:
        require(asset["browser_download_url"].startswith(
            "https://github.com/enginsoysal/engacer-os/releases/download/m45-v0.4.5/"),
            "Unexpected M4.5 asset URL")
    acceptance = json.loads((ROOT / "evidence/M4.5/acceptance-results.json").read_text(encoding="utf-8"))
    require(acceptance["passed"] and acceptance["full_m45_complete"], "M4.5 acceptance is incomplete")
    require(acceptance["scope_id"] == "M45-VM-v1", "Unexpected M4.5 acceptance scope")
    for path, digest in acceptance["evidence_sha256"].items():
        actual = hashlib.sha256((ROOT / "evidence/M4.5" / path).read_bytes()).hexdigest()
        require(actual == digest, f"Frozen evidence changed: {path}")
    return {"passed": True, "checked_at": datetime.now(timezone.utc).isoformat(),
            "url": base, "source_commit": subprocess.check_output(
                ["git", "rev-parse", "HEAD"], cwd=ROOT).decode().strip(),
            "snapshot_commit": snapshot["ref"], "documents": len(snapshot["docs"]),
            "releases": len(snapshot["releases"]), "http_checks": checks,
            "m45_evidence_hashes_verified": len(acceptance["evidence_sha256"]),
            "m45_scope": acceptance["scope_id"], "iso_digest": iso["digest"]}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--url", default="https://codenameenginos.brixcanvas.com")
    parser.add_argument("--directory", type=Path, default=ROOT / "build/site")
    parser.add_argument("--output", type=Path, default=ROOT / "evidence/documentation/website-results.json")
    args = parser.parse_args()
    args.output.unlink(missing_ok=True)
    result = verify(args.url, args.directory)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_bytes((json.dumps(result, indent=2) + "\n").encode("utf-8"))
    print(f"Website PASS: {result['documents']} documents, {len(result['http_checks'])} exact HTTP assets; M4.5 evidence unchanged")
