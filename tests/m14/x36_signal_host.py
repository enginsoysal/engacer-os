"""Verify the native CRT hardware exception classification, including all FP subtypes."""
import hashlib
from pathlib import Path
import subprocess
import tempfile

header = Path(__file__).resolve().parents[2] / "include/engine/winsignal36.h"
source = header.read_text()
print(header.name,hashlib.sha256(header.read_bytes()).hexdigest())
checks = """
int main(void){
 static const unsigned expected[][3]={
  {0xc0000005,11,0},{0xc000001d,4,0},{0xc0000096,4,0},
  {0xc0000090,8,0x81},{0xc000008d,8,0x82},{0xc000008e,8,0x83},
  {0xc0000091,8,0x84},{0xc0000093,8,0x85},{0xc000008f,8,0x86},
  {0xc0000092,8,0x8a},{0,0,0},{0xc0000094,0,0},{0xe06d7363,0,0}
 };
 for(unsigned i=0;i<sizeof(expected)/sizeof(*expected);++i){
  unsigned sub=100;
  if(signal_class36(expected[i][0],&sub)!=expected[i][1]||sub!=expected[i][2])return i+1;
 }
 return 0;
}
"""
with tempfile.TemporaryDirectory() as tmp:
    for old,new,code in [("","",0),("0x8a","0x8c",10),("0x83","0x81",6),("return 11","return 4",1)]:
        p = Path(tmp)/"trial.c"
        p.write_text(source.replace(old,new)+checks)
        exe = p.with_suffix(".exe")
        subprocess.run(["clang","-O2","-std=c11","-Werror",p,"-o",exe],check=True)
        status = subprocess.run([exe],timeout=30).returncode
        if status != code:
            raise RuntimeError((old,status))
        print("detected" if old else "matched 13 cases",old,status)
print("Host classification only. No callbacks or guest execution.")
