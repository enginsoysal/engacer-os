"""X02 stock ISO acceptance. All installer actions use QEMU pointer input."""
from functools import partial
import hashlib
import json
import os
from pathlib import Path
import sys
import time

if not __debug__:
    raise RuntimeError("Enable assertions in the QEMU helpers")
os.environ["ENGACER12_IMAGE"] = "EngacerOS-M14LOCAL"
sys.path.insert(0, str(Path.cwd() / "tests/m14"))
from local_build import verify, require, ROOT
from helper261204_baseline_qemu import (StoppedDisk, library, front,
                                        task, ui, files, desktop)
from lumen_qemu import install, shot
from generation1410_probe_build import build

out = Path(os.environ["X02"]).resolve()
out.mkdir(parents=True, exist_ok=True)
desktop.c.OUT = out
source = Path(os.environ["X02_MSI"]).read_bytes()
sha = hashlib.sha256(source).hexdigest()
require(sha == "47ab5f495f4f0523673282cc1263a1b9d7ed877a941ef78a7220c78d6da1cded", "Unexpected MSI")
media = verify()
app = "/Applications/Windows/{F80619D6-BF85-4A25-A7F3-E5EC229125DB}"
downloads = "/Users/Owner/Downloads"
running = "state=0x0000000000000004 error=0x0000000000000000"


def save(name):
    (out / name).write_bytes((json.dumps(report, indent=2) + "\n").encode())


def boot(name):
    vm = ui.guest(work / name, disk, media="installed", ready="M7_DESKTOP_READY", ram=512)
    vm.args.extend(["-cpu", "max,x2apic=off,rdrand=on"])
    ui.s.normal_boot(vm)
    require(not any(".iso" in a.lower() or a == "-cdrom" for a in vm.args), "ISO attached")
    return vm


def ready(g):
    log = g.log()
    require("M7_DESKTOP_READY build=" + media["build_id"] in log and "M6_INSTALLED_VOLUME" in log
            and "M6_WIZARD_READY" not in log, "Wrong boot")
    return [s for s in log.splitlines() if "M7_DESKTOP_READY" in s or "M6_INSTALLED_VOLUME" in s]


def stage(path, data):
    v = StoppedDisk(disk, library())
    try:
        v.put(path, data)
    finally:
        v.close()
    require(ui.s.s.document(disk, path, len(data)) == data, path)


def controls(g):
    return [c[5] for c in files.controls(g) if 12000 <= c[5] < 12400]


def review(g, p, name, valid):
    desktop.close_all(g, p)
    desktop.launch(g, p, "files", 1)
    files.visit(g, p, downloads)
    at = len(g.log())
    files.double(g, p, files.item(g, p, name))
    g.wait("M8_CPL3_CREATED", at, 45)
    until = time.monotonic() + 240
    while time.monotonic() < until:
        log = g.log()[at:]
        if "M8_JOB_DONE" in log or "M8_JOB_FAILED" in log:
            break
        time.sleep(.2)
    else:
        raise TimeoutError(log[-1000:])
    p.drain()
    buttons = controls(g)
    shot(g, out, "confirmation" if valid else "rejected")
    require("M8_JOB_DONE" in log if valid else "M8_JOB_FAILED" in log, log[-500:])
    require(buttons.count(12003) == int(valid) and 12001 not in buttons, str(buttons))
    require(app not in files.entries(g), "Product appeared before consent")
    return dict(file=name, controls=buttons, trace=[s for s in log.splitlines()
                if s.startswith(("M8_CPL3_CREATED", "M8_JOB_", "M147_"))])


def setup():
    legacy = (ROOT / "third_party/7zip/7z2606-x64.msi").read_bytes()
    for leaf in ("EngacerOS-M14LOCAL.iso", "EngacerOS-M14LOCAL-usb.img"):
        data = (ROOT / "dist" / leaf).read_bytes()
        require(legacy not in data and source not in data, "Bundled MSI in " + leaf)
    report["excluded_msi_sha256"] = [sha, hashlib.sha256(legacy).hexdigest()]
    install(work, disk, out, report)
    with boot("fresh") as g:
        report["first_boot"] = ready(g)
        p = ui.Pointer(g)
        front(g, p)
        report["fresh_controls"] = controls(g)
        require(12013 in controls(g) and not {12000, 12001, 12003}.intersection(controls(g)), str(controls(g)))
        report["preloaded_msi"] = [f for f in files.entries(g) if f.lower().endswith(".msi")]
        require(not report["preloaded_msi"] and app not in files.entries(g), "Preloaded product")
        shot(g, out, "empty")
    stage(downloads + "/broken.msi", source[:512])
    stage(downloads + "/collector.MsI", source)
    save("setup.json")
    (out / "work").write_text(str(work))


def exercise():
    with boot("open-" + str(time.time_ns())) as g:
        p = ui.Pointer(g)
        try:
            ready(g)
            front(g, p)
            report["negative"] = review(g, p, "broken.msi", False)
            report["cancel"] = review(g, p, "collector.MsI", True)
            p.desktop(12004, True)
            require(12003 not in controls(g) and app not in files.entries(g), "Cancel failed")
            report["review"] = review(g, p, "collector.MsI", True)
            at = len(g.log())
            p.background_service = True
            report["install_output"] = task(g, p, 12003, timeout=1200)
            log = g.log()[at:]
            report["service"] = [l for l in log.splitlines() if l.startswith(("M142_CHILD", "W8_SERVICE", "M8_JOB_"))]
            require("M142_CHILD_CREATED" in log and running in log and "M142_CHILD_EXIT" not in log, log[-900:])
            require(app + "/product.bin" in files.entries(g), "Missing product")
            shot(g, out, "installed")
        except Exception:
            shot(g, out, "failure")
            print(g.log()[-1200:])
            raise
    require(ui.s.s.document(disk, app + "/.EngacerMSI/source.msi", len(source)) == source, "Cache differs")
    data = ui.s.s.document(disk, app + "/otelcol.exe", 180290048)
    report["executable_sha256"] = hashlib.sha256(data).hexdigest()
    require(report["executable_sha256"] == "baa96b250f835dccca8a156298efc1d74f715ba385ecaffeb02491def196f552", "Executable differs")
    save("installed.json")


def choose_file(g, p, path):
    # The service remains runnable. Wait for a rendered picker before paging.
    row = 55000 + files.entries(g)[path]["index"]
    until = time.monotonic() + 60
    while time.monotonic() < until:
        buttons = [ctrl[5] for ctrl in files.controls(g)]
        if row in buttons:
            p.desktop(row, True)
            return
        if 54023 in buttons:
            p.desktop(54023, True)
        time.sleep(.15)
    shot(g, out, "missing-client")
    raise AssertionError((buttons, row))


def cold():
    client = build(out, source=ROOT / "tests/m14/http2612161.c",
                   kernel_exports=["LoadLibraryExW", "GetProcAddress"]).read_bytes()
    report["client_sha256"] = hashlib.sha256(client).hexdigest()
    stage(app + "/health.exe", client)
    unused = out / "unused.c"
    unused.write_bytes((ROOT / "tests/m14/http2612161.c").read_bytes().replace(b"13133", b"13134"))
    control = build(out, source=unused, kernel_exports=["LoadLibraryExW", "GetProcAddress"]).read_bytes()
    require(client != control, "Identical probes")
    stage(app + "/unused.exe", control)
    report["control_sha256"] = hashlib.sha256(control).hexdigest()
    with boot("cold-" + str(time.time_ns())) as g:
        report["cold_boot"] = ready(g)
        g.wait(running, 0, 300)
        require(g.log().count("W8_AUTO_SERVICE pid=") == 1, "Service did not auto-start exactly once")
        report["startup"] = [l for l in g.log().splitlines() if l.startswith(("W8_AUTO", "W8_SERVICE", "M142_CHILD"))]
        p = ui.Pointer(g)
        g.background_service = p.background_service = True
        p.desktop = partial(p.desktop, settle=False)
        front(g, p)
        p.desktop(12208, True)
        p.desktop(12200, True)
        p.desktop(12301, True)
        choose_file(g, p, app + "/health.exe")
        time.sleep(.3)
        reply = task(g, p, 54011, timeout=180)
        require("HTTP/1.1 200" in reply and "Server available" in reply, reply)
        report["cold_http"] = reply
        shot(g, out, "health")
        front(g, p)
        p.desktop(12208, True)
        p.desktop(12200, True)
        p.desktop(12301, True)
        choose_file(g, p, app + "/unused.exe")
        time.sleep(.3)
        at = len(g.log())
        try:
            task(g, p, 54011, timeout=180)
        except AssertionError as error:
            require("unused.exe" in str(error) and "code=0x000000000000000c" in g.log()[at:], str(error))
            report["unused_port"] = str(error)
        else:
            raise AssertionError("Unexpected success on unused port")
    require(media == verify(), "Media changed")
    save("acceptance.json")


def run(phase, suite="x02"):
    global report, work, disk
    if phase == "setup":
        work = ui.q.new_work(suite)
        disk = ui.q.sparse_disk(work / "owned.img", 2 * 1024**3)
        report = dict(media, fixture_sha256=sha, fixture_bytes=len(source))
        setup()
    else:
        work = Path((out / "work").read_text())
        disk = work / "owned.img"
        name = {"install": "setup.json", "cold": "installed.json"}[phase]
        report = json.loads((out / name).read_text())
        require(all(report[k] == v for k, v in media.items()), "Wrong disk metadata")
        (exercise if name == "setup.json" else cold)()


if __name__ == "__main__":
    run(sys.argv[1])
