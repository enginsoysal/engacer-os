"""Read-only comparison of a Git clone and downloaded 2612.16.2 release records."""
import hashlib
import json
from pathlib import Path
import subprocess
import sys

repo, assets = map(Path, sys.argv[1:])
main = "717270da4afde403d4a2fae510caaa7420877486"
release = "820d2f9a3b67b9487e4428d618947cc602797a45"
proof = "7310af30a628452bfd6f24d6f4d64ae65826f6bd"


def git(*args):
    return subprocess.check_output(["git", *args], cwd=repo)


def tree(ref):
    return {path.decode(): meta.split()[2].decode()
            for item in git("ls-tree", "-rz", ref).split(b"\0") if item
            for meta, path in [item.split(b"\t", 1)]}


def require(ok, message):
    if not ok:
        raise ValueError(message)


manifest = json.loads((assets / "m14r2612162life4-build-manifest.json").read_bytes())
require(git("rev-parse", "2612.16.2^{commit}").decode().strip() == release == manifest["source_commit"], "release")
require(not git("status", "--porcelain"), "dirty checkout")
trees = [tree(ref) for ref in (main, release, proof)]
sources = manifest["source_sha256"]
hashes = {}
with subprocess.Popen(["git", "cat-file", "--batch"], cwd=repo, stdin=subprocess.PIPE, stdout=subprocess.PIPE) as pipe:
    for files in trees:
        for path in sources:
            oid = files.get(path)
            if not oid or oid in hashes:
                continue
            pipe.stdin.write(oid.encode() + b"\n")
            pipe.stdin.flush()
            header = pipe.stdout.readline().split()
            require(header[0].decode() == oid and header[1] == b"blob", path)
            hashes[oid] = hashlib.sha256(pipe.stdout.read(int(header[2]))).hexdigest()
            require(pipe.stdout.read(1) == b"\n", path)
    pipe.stdin.close()

report = {}
for ref, files in zip((main, release, proof), trees):
    missing = [p for p in sources if p not in files]
    changed = [p for p in sources if p in files and hashes[files[p]] != sources[p]]
    report[ref] = dict(matching=len(sources)-len(missing)-len(changed), missing=missing, changed=changed)
    print(ref[:8], report[ref]["matching"], len(missing), len(changed), (missing + changed)[:3], file=sys.stderr)
require(report[release]["matching"] == len(sources) > 0, "source mismatch")
profile = "distros/engacer-desktop-m14-stage14.json"
require(json.loads(git("show", release + ":" + profile))["version"] == manifest["distribution"]["version"], "profile")
for file in ("lifecycle.json", "2612.16.2-SHA256.txt"):
    require(git("show", proof + ":evidence/2612/16-2/" + file) == (assets / file).read_bytes(), file)
test = "tests/m14/msi2612161_otel_qemu.py"
require(b"--controls" in git("show", proof + ":" + test), test)
digest, name = (assets / "2612.16.2-SHA256.txt").read_text().split()
run = json.loads((assets / "lifecycle.json").read_bytes())
require(run["iso_sha256"] == digest == manifest["artifacts"][name]["sha256"], "ISO records")
require(run["build_id"] == manifest["build_id"], "build identity")
print(json.dumps(dict(profile=profile, test=test, build_id=run["build_id"], iso_sha256=digest, trees=report), indent=2))
