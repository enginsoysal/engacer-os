"""Measure the arrow in QEMU VRAM and exercise real pointer hit-testing."""
import argparse
import ctypes
import hashlib
import json
import os
import secrets
import struct
from contextlib import contextmanager

from pathlib import Path

parser = argparse.ArgumentParser()
parser.add_argument("--expect-displaced-tip", action="store_true")
args = parser.parse_args()
os.environ["ENGACER12_IMAGE"] = "EngacerOS-M14R2612154SHIFT" if args.expect_displaced_tip else "EngacerOS-M14R2612154"

from dll261205_qemu import ROOT, install_system, ui
from focus_ownership import View
import taskbar_observe as desktop

PASSWORD_CPU = "max,x2apic=off"
PROFILES = (
    ("100", (1280, 800), 2, 111),
    ("150", (1920, 1200), 3, 112),
    ("200", (3840, 2160), 4, 113),
)
FILL = 0x111923
OUTLINE = 0xF4F8FC


def value(guest, name):
    address, size = ui.symbol(name, installed=True)
    return int.from_bytes(ui.memory(guest, address, size), "little")


def page(guest, slot):
    address, size = ui.symbol("settings_page13", installed=True)
    assert slot < size
    return ui.memory(guest, address + slot, 1)[0]


def dump(guest, address, length, name):
    path = guest.folder / (name + ".bin")
    guest.qmp("human-monitor-command",
              {"command-line": f'pmemsave 0x{address:x} 0x{length:x} "{path.as_posix()}"'})
    data = path.read_bytes()
    assert len(data) == length
    return data


def pixels(guest, x, y, width, height):
    boot = ui.physical_boot(guest, True)
    front = struct.unpack_from("<Q", boot, 80)[0]
    stride, order, screen_width, screen_height = struct.unpack_from("<4I", boot, 136)
    shadow = value(guest, "shadow9")
    assert shadow and 0 <= x < x + width <= screen_width and 0 <= y < y + height <= screen_height
    length = (height - 1) * stride + width * 4
    offset = y * stride + x * 4
    guest.qmp("stop")
    try:
        shown = dump(guest, front + offset, length, "cursor-front")
        background = dump(guest, shadow + offset, length, "cursor-background")
    finally:
        guest.qmp("cont")
    convert = lambda buffer, at: struct.unpack_from("<I", buffer, at)[0] & 0xFFFFFF
    shown = [convert(shown, row * stride + col * 4) for row in range(height) for col in range(width)]
    background = [convert(background, row * stride + col * 4) for row in range(height) for col in range(width)]
    return shown, background, order


def physical_for_logical(position, scale):
    return (position * scale + 1) // 2


def move_actual(guest, pointer, x, y):
    pointer.x, pointer.y = value(guest, "mouse_x"), value(guest, "mouse_y")
    pointer.move(x, y)
    pointer.drain()
    assert (value(guest, "mouse_x"), value(guest, "mouse_y")) == (x, y)


def context(guest, pointer, x, y, kind):
    scale = value(guest, "scale73")
    move_actual(guest, pointer, physical_for_logical(x, scale), physical_for_logical(y, scale))
    assert value(guest, "cursor_kind19") == kind


def arrow(guest, pointer, x, y):
    move_actual(guest, pointer, x, y)
    scale = value(guest, "scale73")
    assert value(guest, "cursor_kind19") == 0
    assert (value(guest, "pointer_x"), value(guest, "pointer_y")) == (x * 2 // scale, y * 2 // scale)
    rect = tuple(value(guest, "cursor9_" + k) for k in ("x", "y", "w", "h"))
    assert rect[:2] == (x, y)
    shown, background, order = pixels(guest, *rect)
    def packed(rgb):
        return rgb if order == 2 else ((rgb & 255) << 16) | (rgb & 0xFF00) | (rgb >> 16)
    changed = {i for i in range(len(shown)) if shown[i] != background[i]}
    assert 0 in changed, "The first arrow pixel no longer coincides with the hotspot"
    assert any(shown[i] == packed(FILL) for i in changed)
    assert any(shown[i] == packed(OUTLINE) for i in changed)
    return dict(cursor_rect=rect, changed_pixels=len(changed), tip_rendered=True,
                fill_rendered=True, outline_rendered=True)


class DisplacedTip(AssertionError):
    pass


def hit_edge(guest, pointer, slot, scale):
    tab_x, tab_y, _, tab_h, _, _ = desktop.c.control(guest, 59001)
    y = tab_y + tab_h // 2
    assert page(guest, slot)==0
    for target, expected in ((tab_x - 1, 0), (tab_x, 1)):
        px, py = physical_for_logical(target, scale), physical_for_logical(y, scale)
        move_actual(guest, pointer, px, py)
        assert (value(guest, "pointer_x"), value(guest, "pointer_y")) == (target, y)
        pointer.click(px, py)
        pointer.drain()
        actual=page(guest, slot)
        if expected==0 and actual==1:
            raise DisplacedTip("A click one logical pixel outside the Display tab activated it")
        assert actual==expected, (target, actual, expected)
    return dict(outside_kept="Appearance", first_inside_activated="Display")


@contextmanager
def boot(work, disk, out, phase, build_id, resolution=(1280, 800), ready="M7_DESKTOP_READY", extra=None):
    guest = ui.guest(work / phase, disk, media="installed", ready=ready,
                     ram=512 if resolution[0]>=1920 else 128, resolution=resolution, extra=extra)
    ui.s.normal_boot(guest)
    try:
        with guest as g:
            assert "ENGINE_OS_KERNEL_ENTRY build=" + build_id in g.log()
            yield g
    finally:
        (out / (phase + ".log")).write_text(guest.log(), encoding="utf-8")


def profile(work, disk, out, build_id, label, resolution, scale, action):
    with boot(work, disk, out, "scale-" + label, build_id, resolution) as g:
        pointer = ui.Pointer(g)
        pointer.drain()
        settings = desktop.launch(g, pointer, "settings", 3)
        slot = settings["slot"]
        pointer.desktop(59001, True)
        pointer.desktop(action, True)
        assert value(g, "scale73") == scale
        pointer.desktop(59000, True)
        result = dict(scale=label, resolution=resolution, hit=hit_edge(g, pointer, slot, scale))
        if args.expect_displaced_tip:
            return result
        x,y,w,h = desktop.f.model(g)[1]
        point = (physical_for_logical(x+w-140,scale), physical_for_logical(y+20,scale))
        result["light"] = arrow(g, pointer, *point)
        desktop.c.shot(g, "arrow-" + label + "-light")
        old_rect = result["light"]["cursor_rect"]
        move_actual(g, pointer, 10, 10)
        before, shadow, _ = pixels(g, *old_rect)
        assert before == shadow, "Cursor pixels remained at the previous position"
        result["old_region_restored"] = True
        result["dark"] = arrow(g, pointer, 10, 10)
        desktop.c.shot(g, "arrow-" + label + "-dark")

        desktop.c.key(g, "meta_l")
        tx,ty,tw,th,*_ = desktop.c.control(g, 42004)
        context(g, pointer, tx+tw//2, ty+th//2, 1)
        if label == "150":
            desktop.c.shot(g, "text-cursor-150")
        desktop.c.key(g, "esc")
        context(g, pointer, x+1, y+h//2, 2)
        if label == "150":
            desktop.c.shot(g, "resize-cursor-150")
        result["text_and_resize_preserved"] = True
        return result


def locked_and_sign_in(work, disk, out, build_id):
    password=secrets.token_hex(9)
    with boot(work,disk,out,"locked",build_id,extra=["-cpu",PASSWORD_CPU]) as g:
        p=ui.Pointer(g)
        p.drain()
        w=desktop.launch(g,p,"settings",3)
        p.desktop(59003,True)
        p.desktop(60320,True)
        for action in (60322,60323):
            p.desktop(action,True)
            desktop.c.type_text(g,password)
        p.desktop(60324,True)
        address,size=ui.symbol("apps",installed=True)
        notice=ui.memory(g,address+w["slot"]*(size//8)+ctypes.sizeof(View)+256,96)
        assert notice.split(b"\0",1)[0]==b"Password saved."
        if not desktop.c.flag(g,"launcher"):
            p.desktop(0,True)
        p.desktop(42019,True)
        row,=[i for i,item in enumerate(desktop.menu_rows(g)) if item["label"]=="Lock" and item["enabled"]]
        p.desktop(32000+row,True)
        assert "M2612153_SESSION_LOCKED" in g.log()
        locked=arrow(g,p,500,300)
        desktop.c.shot(g,"arrow-locked")
    with boot(work,disk,out,"sign-in",build_id,ready="M2612153_SIGN_IN_REQUIRED",extra=["-cpu",PASSWORD_CPU]) as g:
        p=ui.Pointer(g)
        p.drain()
        sign_in=arrow(g,p,500,300)
        desktop.c.shot(g,"arrow-sign-in")
    return dict(locked=locked, sign_in=sign_in)


def main():
    out = ROOT / "build/m14-native/2612-15-4" / ui.IMAGE12
    out.mkdir(parents=True, exist_ok=True)
    desktop.c.OUT=out
    manifest=json.loads(ui.manifest_path12().read_text())
    sha=hashlib.sha256(ui.iso_path12().read_bytes()).hexdigest()
    assert manifest["artifacts"][ui.IMAGE12+".iso"]["sha256"] == sha
    assert manifest["build_revision"] == ("r2612154shift" if args.expect_displaced_tip else "r2612154")
    work=ui.q.new_work("m2612-15-4-shift" if args.expect_displaced_tip else "m2612-15-4-release")
    disk=ui.q.sparse_disk(work/"owned.img",2*1024**3)
    report=dict(passed=False, build_id=manifest["build_id"], source_commit=manifest["source_commit"],
                iso_sha256=sha, profiles=[])
    try:
        install_system(work,disk,out)
        install=(out/"install.log").read_text()
        assert "M6_INSTALL_PASS" in install and "M7_DESKTOP_READY build="+manifest["build_id"] in install
        if args.expect_displaced_tip:
            try:
                profile(work,disk,out,manifest["build_id"],*PROFILES[0])
            except DisplacedTip as error:
                report["mutation_detected"]=True
                report["observed_failure"]=str(error)
            else:
                raise AssertionError("The displaced hit-test build passed the real collision test")
        else:
            for values in PROFILES:
                report["profiles"].append(profile(work,disk,out,manifest["build_id"],*values))
                print(f"{values[0]}% cursor and hit-test verified",flush=True)
            report["session_surfaces"]=locked_and_sign_in(work,disk,out,manifest["build_id"])
        report["passed"]=True
    finally:
        (out/"release-acceptance.json").write_text(json.dumps(report,indent=2)+"\n",encoding="utf-8")
    print(json.dumps(report),flush=True)


if __name__=="__main__":
    main()
