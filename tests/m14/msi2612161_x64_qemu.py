import hashlib
import json
import os
from pathlib import Path
import sys
import traceback

os.environ.setdefault("ENGACER12_IMAGE", "EngacerOS-M14R2612161PAYLOAD")
sys.path.insert(0, "tests/m14")
from dll261205_qemu import A, ROOT, StoppedDisk, choose_file, desktop, files, front, install_system, library, task, ui

out = ROOT / "build/2612161-combined" / (ui.IMAGE12 + "-x64-readback")
out.mkdir(parents=True,exist_ok=True)
manifest = json.loads(ui.manifest_path12().read_text())
iso_sha = hashlib.sha256(ui.iso_path12().read_bytes()).hexdigest()
assert manifest["artifacts"][ui.IMAGE12 + ".iso"]["sha256"] == iso_sha
work = ui.q.new_work("m2612161-msi-x64-review")
disk = ui.q.sparse_disk(work / "owned.img", 2 * 1024**3)
report = dict(iso_sha256=iso_sha, build_id=manifest["build_id"], source_commit=manifest["source_commit"], passed=False)
bad = "/Users/Owner/Downloads/corrupt-review.msi"
try:
    install_system(work, disk, out)
    vol = StoppedDisk(disk, library())
    try:
        packages = {}
        originals={
            "cmake-4.5.1-windows-x86_64.msi":"0041a25845bc8c399b42d20f836616cb0b7020a8605348c089563bbc0c023356",
            "otelcol_0.167.0_windows_x64.msi":"47ab5f495f4f0523673282cc1263a1b9d7ed877a941ef78a7220c78d6da1cded",
        }
        for file,expected in originals.items():
            data=(ROOT/"build/2612161-combined"/file).read_bytes()
            assert len(data)>16*1024**2 and hashlib.sha256(data).hexdigest()==expected
            path="/Users/Owner/Downloads/"+Path(file).name
            packages[path]=dict(bytes=len(data),sha256=hashlib.sha256(data).hexdigest())
            vol.put(path,data)
        vol.put(bad, b"Corrupt MSI read-only control\n")
    finally:
        vol.close()
    guest = ui.guest(work / "review", disk, media="installed", ready="M7_DESKTOP_READY", ram=128)
    ui.s.normal_boot(guest)
    with guest as g:
        assert "M7_DESKTOP_READY build=" + manifest["build_id"] in g.log()
        p = ui.Pointer(g)
        front(g, p)
        output = task(g, p, 12000)
        report["original_review"] = output
        assert "M147_NATIVE_MSI_READ_ONLY_PLAN_PASS" in output and "7-Zip" in output
        assert A + "/product.bin" not in files.entries(g)
        p.desktop(12001, True)
        task(g, p, 12003, timeout=600)
        assert A + "/product.bin" in files.entries(g)
        report["installed_product_record"] = True
        run_output=task(g,p,12005)
        assert "7-Zip" in run_output
        report["installed_7zip_runs"] = run_output
        front(g, p)
        p.desktop(12013, True)
        p.desktop(54019, True)
        desktop.c.key(g, "ctrl", "a")
        desktop.c.type_text(g, "/Users/Owner/Downloads")
        desktop.c.key(g, "ret")
        p.drain()
        choose_file(g, p, bad)
        p.desktop(54011, True)
        before = set(files.entries(g))
        at = len(g.log())
        p.desktop(12000, True, settle=False)
        g.wait("M8_JOB_FAILED", at, 60)
        p.drain()
        assert set(files.entries(g)) == before
        report["corrupt_review_rejected"] = True
        report["packages"]=packages
        desktop.c.OUT=out
        for path,row in packages.items():
            front(g,p)
            p.desktop(12013,True)
            p.desktop(54019,True)
            desktop.c.key(g,"ctrl","a")
            desktop.c.type_text(g,"/Users/Owner/Downloads")
            desktop.c.key(g,"ret")
            p.drain()
            choose_file(g,p,path)
            p.desktop(54011,True)
            assert files.app(g)["path"]==path
            assert files.entries(g)[path]["size"]==row["bytes"]
            row["picker"]=True
            at=len(g.log())
            try:
                row["review"]=task(g,p,12000,timeout=420)
            except AssertionError as error:
                assert "M8_JOB_FAILED" in g.log()[at:]
                row["rejection"]=str(error)
                p.drain()
            desktop.c.shot(g,Path(path).stem)
            print(row,flush=True)
        (out / "review.log").write_text(g.log(),encoding="utf-8")
    assert ui.s.s.document(disk,A + "/7z.dll",16*1024**2)[:2] == b"MZ"
    report["installed_dll_readback"] = True
    package=(ROOT/"third_party/7zip/7z2606-x64.msi").read_bytes()
    cached=ui.s.s.document(disk,A+"/.EngacerMSI/source.msi",16*1024**2)
    assert cached==package
    report["source_cache_sha256"]=hashlib.sha256(cached).hexdigest()
    report["small_install_and_large_selection"] = True
    if any("rejection" in row for row in packages.values()):
        raise AssertionError("Large MSI review did not complete")
    report["passed"] = True
except Exception:
    report["error"] = traceback.format_exc()
    raise
finally:
    (out / "review.json").write_text(json.dumps(report,indent=2)+"\n")
    print(json.dumps(report),flush=True)
