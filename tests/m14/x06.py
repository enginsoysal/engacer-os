"""X06. Start an unmodified Windows x64 HTTPS client against a separate host server."""
from pathlib import Path
from tempfile import TemporaryDirectory
from http.server import BaseHTTPRequestHandler
from x06_https import HTTPS, IP
from threading import Thread
import json
import os
import secrets
import struct
import subprocess
import sys
import time

if not __debug__:
    raise RuntimeError("Enable VM assertions")
os.environ["ENGACER12_IMAGE"]="EngacerOS-M14LOCAL"
sys.path.insert(0,str(Path.cwd()/"tests/m14"))
from local_build import verify, require, digest, ROOT
from helper261204_baseline_qemu import A, StoppedDisk, library, front, choose_file, task, ui, files, desktop
from lumen_qemu import install, shot
from pe_fingerprint import fingerprint
from m1 import command, pinned_tools

out=Path(os.environ["X06"]).resolve()
out.mkdir(parents=True,exist_ok=True)
desktop.c.OUT=out
media=verify()
BASE="C:\\Program Files\\7-Zip\\"
client=(out/"gopath/bin/pprof.exe").read_bytes()
require(digest(client)=="79120d65f4519e3f5b62c3215eb2a7e5f8347c892f45fec8c449cefa7c3a1c8e","pprof build")
pe=struct.unpack_from("<I",client,60)[0]
require(struct.unpack_from("<H",client,pe+4)[0]==0x8664,"Expected AMD64")
image_size=struct.unpack_from("<I",client,pe+24+56)[0]
marker=f"pprof.exe bytes={image_size} source-fnv32={fingerprint(client)}"


def save(name,data):
    (out/name).write_bytes((json.dumps(data,indent=2)+"\n").encode())


def stage(items):
    vol=StoppedDisk(disk,library())
    try:
        for path,data in items.items():
            vol.put(path,data)
    finally:
        vol.close()
    for path,data in items.items():
        require(ui.s.s.document(disk,path,len(data))==data,path)


def boot(name,net=False):
    extra=["-cpu","max,x2apic=off,rdrand=on"]
    if net:
        extra += ["-rtc","base=utc,clock=host","-netdev","user,id=client","-device","e1000,netdev=client,mac=52:54:00:14:04:02"]
    vm=ui.guest(work/(name+"-"+secrets.token_hex(4)),disk,media="installed",
                ready="M7_DESKTOP_READY",ram=512,extra=extra)
    ui.s.normal_boot(vm)
    require(not any(".iso" in a.lower() for a in vm.args),"unexpected media")
    return vm


def setup():
    report=dict(media)
    install(work,disk,out,report)
    with boot("fresh") as g:
        require("M7_DESKTOP_READY build="+media["build_id"] in g.log(),"build mismatch")
        require(A not in files.entries(g),"unexpected preinstallation")
    path="/Users/Owner/Downloads/7z2606-x64.msi"
    package=(ROOT/"third_party/7zip/7z2606-x64.msi").read_bytes()
    stage({path:package})
    report["package_sha256"]=digest(package)
    (out/"work").write_text(str(work))
    save("setup.json",report)


def product():
    with boot("product") as g:
        p=ui.Pointer(g)
        front(g,p)
        desktop.close_all(g,p)
        desktop.launch(g,p,"files",1)
        files.visit(g,p,"/Users/Owner/Downloads")
        at=len(g.log())
        files.double(g,p,files.item(g,p,"7z2606-x64.msi"))
        g.wait("M8_JOB_DONE",at,120)
        p.drain()
        shot(g,out,"confirmation")
        task(g,p,12003,timeout=600)
        require(A+"/product.bin" in files.entries(g),"missing product")
        shot(g,out,"product")


def varint(n):
    v=bytearray()
    while n>127:
        v.append(128|(n&127))
        n >>= 7
    return bytes(v)+bytes([n])


def field(key,b):
    return varint(key*8+2)+varint(len(b))+b


def profile(label,value):
    # Standard profile.proto fields: sample_type, sample, location, string_table.
    return (field(1,b"\x08\x01\x10\x02")+
            field(2,b"\x08\x01\x10"+varint(value))+
            field(4,b"\x08\x01\x18"+varint(0x1234))+
            b"".join(field(6,s) for s in (b"",label.encode(),b"count")))


class Server(BaseHTTPRequestHandler):
    def log_message(self,*args):
        pass

    def do_GET(self):
        if self.path!=self.server.expected:
            self.send_error(404)
            return
        # Response values do not exist when the ISO, launcher or disk is built.
        label="metric_"+secrets.token_hex(8)
        number=1000000+secrets.randbelow(9000000)
        data=profile(label,number)
        self.server.records.append(dict(request=self.requestline,headers=dict(self.headers),
                                        label=label,value=number,body_hex=data.hex(),sha256=digest(data)))
        self.send_response(200)
        self.send_header("Content-Type","application/octet-stream")
        self.send_header("Content-Length",str(len(data)))
        self.send_header("Connection","close")
        self.end_headers()
        self.wfile.write(data)


def launcher(name, args, tools):
    with TemporaryDirectory() as tmp:
        d = Path(tmp)
        imports = 'CreateProcessW WaitForSingleObject GetExitCodeProcess CloseHandle GetLastError ExitProcess CreatePipe SetHandleInformation ReadFile WriteFile GetStdHandle SetConsoleTextAttribute'
        (d/'k.def').write_text('LIBRARY kernel32.dll\nEXPORTS\n' + imports.replace(' ', '\n') + '\n')
        command([tools['lld-link'], '/lib', '/machine:x64', '/def:'+str(d/'k.def'), '/out:'+str(d/'k.lib')])
        def wide(s):
            return '{' + ','.join(map(str, map(ord, s))) + ',0}'
        exe = BASE + name
        cmd = subprocess.list2cmdline([exe, *args])
        (d/'startup-arguments.h').write_text('static const wchar_t executable[] = '+wide(exe)+';\nstatic wchar_t command[] = '+wide(cmd)+';\n')
        command([tools['clang'], '--target=x86_64-pc-windows-msvc', '-O2', '-ffreestanding', '-fno-builtin',
                 '-fno-stack-protector', '-mno-stack-arg-probe', '-DSTARTUP_ARGUMENTS',
                 '-I', d, '-c', Path(__file__).with_name('x06_launcher.c'), '-o', d/'run.obj'])
        command([tools['lld-link'], '/nodefaultlib', '/timestamp:0', '/subsystem:console', '/manifest:no',
                 '/entry:entry', '/dynamicbase', '/fixed:no', '/out:'+str(d/'run.exe'), d/'run.obj', d/'k.lib'])
        return (d/'run.exe').read_bytes()




def run(name):
    with HTTPS(("127.0.0.1",0),Server) as server:
        server.expected="/"+secrets.token_hex(12)
        server.records=[]
        ca=server.configure(name)
        url=f"https://{IP}:{server.server_port}"+server.expected
        args=["-raw","-symbolize=none","-tls_ca="+BASE+"anchor.pem",url]
        binary=launcher("pprof.exe",args,pinned_tools())
        stage({A+"/anchor.pem":ca,A+"/pprof.exe":client,A+"/fetch.exe":binary})
        row=dict(media,tls=server.evidence,client_sha256=digest(client),marker=marker,args=args,
                 launcher_sha256=digest(binary),server=server.records)
        thread=Thread(target=server.serve_forever,daemon=True)
        thread.start()
        try:
            with boot(name,True) as g:
                try:
                    require("M7_DESKTOP_READY build="+media["build_id"] in g.log(),"kernel")
                    g.wait("M7_DHCP_CONFIGURED",timeout=90)
                    p=ui.Pointer(g)
                    front(g,p)
                    p.desktop(12208,True)
                    p.desktop(12200,True)
                    p.desktop(12301,True)
                    choose_file(g,p,A+"/fetch.exe")
                    at=len(g.log())
                    p.desktop(54011,True,settle=False)
                    deadline=time.monotonic()+240
                    while time.monotonic()<deadline:
                        log=g.log()[at:]
                        if "M8_JOB_DONE" in log or "M8_JOB_FAILED" in log:break
                        time.sleep(.15)
                    else:raise TimeoutError(log[-800:])
                    p.drain()
                    raw=ui.memory(g,ui.symbol("info8",installed=True)[0],496+16384)
                    row["state"],_,row["code"]=struct.unpack_from("<III",raw)
                    row["output"]=raw[496:].split(b"\0",1)[0].decode(errors="replace")
                    row["message"]=raw[304:496].split(b"\0",1)[0].decode(errors="replace")
                    print(row["output"][-700:],flush=True)
                finally:
                    row["log"]=[s for s in g.log().splitlines() if s.startswith(("M8_","M142_","M7_DHCP","M7_DESKTOP_READY","W8_"))]
                    save(name+".json",row)
                    shot(g,out,name)
        finally:
            server.shutdown()
            thread.join()
            save(name+".json",row)
    require(ui.s.s.document(disk,A+"/pprof.exe",len(client))==client,"changed client")
    require(media==verify(),"changed ISO")
    require(ui.s.s.document(disk,A+"/anchor.pem",len(ca))==ca,"changed CA")
    from x06_report import validate
    validate(name,row,media)


phase=sys.argv[1]
if phase=="setup":
    work=ui.q.new_work("x06")
    disk=ui.q.sparse_disk(work/"owned.img",2*1024**3)
    setup()
else:
    work=Path((out/"work").read_text())
    disk=work/"owned.img"
    require(json.loads((out/"setup.json").read_bytes())["media"]==media["media"],"wrong media")
    if phase=="product":product()
    elif phase in ("first","second","untrusted","wrongip","expired"):run(phase)
    else:raise ValueError(phase)
