"""Inventory M14.13 development reports and read back available local ISO identities."""
import hashlib
import json
from collections import defaultdict
from pathlib import Path


ROOT = Path(__file__).resolve().parents[2]


def main():
    directory = ROOT / "evidence/M14/13/development"
    dist = ROOT / "dist"
    manifests = defaultdict(list)
    for path in sorted(dist.glob("*build-manifest.json")):
        record = json.loads(path.read_bytes())
        manifests[record.get("build_id")].append(record)

    reports = []
    observed_hashes = {}
    input_hashes = {}
    for path in sorted(directory.glob("*.json")):
        raw = path.read_bytes()
        input_hashes[path.name] = hashlib.sha256(raw).hexdigest()
        record = json.loads(raw)
        build = record.get("build_id")
        declared = record.get("iso_sha256")
        source = record.get("source_commit")
        associated = manifests.get(build, ()) if build else ()
        candidates = [
            (name, manifest.get("source_commit"))
            for manifest in associated
            for name, metadata in manifest.get("artifacts", {}).items()
            if isinstance(metadata, dict) and Path(name).name == name
            and name.lower().endswith(".iso") and metadata.get("sha256") == declared
        ]
        if not (build and declared):
            status = "report has no ISO identity pair"
        elif not associated:
            status = "local manifest unavailable"
        elif not candidates:
            status = "ISO digest absent from associated manifests"
        else:
            status = "manifest agrees, local ISO unavailable"
            for name, built_source in candidates:
                if source and built_source and not (
                        source.startswith(built_source) or built_source.startswith(source)):
                    status = "report and manifest source identifiers differ"
                    break
                iso = dist / name
                if iso.is_file():
                    if name not in observed_hashes:
                        with iso.open("rb") as stream:
                            digest = hashlib.sha256()
                            for block in iter(lambda: stream.read(1024 * 1024), b""):
                                digest.update(block)
                            observed_hashes[name] = digest.hexdigest()
                    status = ("local ISO readback matches" if observed_hashes[name] == declared
                              else "local ISO readback differs")
                    break
        reports.append(dict(report=path.name, reported_pass=record.get("passed"),
                            build_id=build, iso_sha256=declared, source_commit=source,
                            identity_status=status))

    by_status = {}
    for report in reports:
        status = report["identity_status"]
        by_status[status] = by_status.get(status, 0) + 1
    print(json.dumps(dict(reports=len(reports), identity_counts=by_status,
                          distinct_builds=len({r["build_id"] for r in reports if r["build_id"]}),
                          checked_iso_files=observed_hashes, report_sha256=input_hashes,
                          results=reports), indent=2))


if __name__ == "__main__":
    main()
