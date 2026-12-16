"""Cross-check captured guest results and exact local media. Run without -O."""
import hashlib
import json
from pathlib import Path

if not __debug__:
    raise RuntimeError("Assertions must be enabled")
root = Path(__file__).resolve().parents[2]
evidence = root / "evidence/2612/16-1/release"
reports = {f.stem: json.loads(f.read_bytes()) for f in evidence.glob("*.json")}
power = reports["power"]
for line in (evidence / "2612.16.1-SHA256.txt").read_text().splitlines():
    digest, filename = line.split()
    assert hashlib.sha256((root / "dist" / filename).read_bytes()).hexdigest() == digest
    assert power["iso_sha256" if filename.endswith(".iso") else "usb_image_sha256"] == digest
for report in reports.values():
    assert report["iso_sha256"] == power["iso_sha256"]
    assert report["build_id"] == power["build_id"]
assert len(power["phases"]) == 2 and power["disk_start_after_power_off"] and power["usb_installer_booted"]
for phase in power["phases"]:
    assert phase["cancel_kept_session_alive"] and phase["power_off_before_harness_teardown"] and phase["qemu_exit_code"] == 0
a = reports["apps"]
assert a["passed"] and a["bytes"] > 16*1024**2
assert "7-Zip" in a["before"] and "7-Zip" in a["after"] and a["remove"]
assert "M142_CHILD_CREATED" in a["trace"] and "M142_CHILD_EXIT" not in a["trace"]
assert "state=0x0000000000000004 error=0x0000000000000000" in a["trace"]
assert "panic:" not in a["install"]
def healthy(raw):
    return "HTTP/1.1 200 OK" in raw and json.loads(raw[raw.rindex("{"):])["status"] == "Server available"
assert healthy(a["http"])
assert not healthy(a["http"].replace("200 OK","503 Unavailable"))
assert not healthy(a["http"].replace("Server available","Unavailable"))
i = reports["interrupt"]
assert i["passed"] and i["interrupted"] and i["journal_sha256"] and i["cache_matches"]
n = reports["negative"]
assert n["passed"] and "M8_JOB_FAILED code=0x000000000000042b" in n["failed_start_trace"]
r = reports["review"]
assert r["corrupt_review_rejected"] and r["installed_dll_readback"]
assert any(row["sha256"] == a["fixture_sha256"] and row.get("review") for row in r["packages"].values())
print("Scoped checks passed. Additional package rejections:", [name for name, row in r["packages"].items() if "rejection" in row])
