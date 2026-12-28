"""Verify the shared arithmetic implementation, including compiled mutations."""
import hashlib
from pathlib import Path
import subprocess
import tempfile

header = Path(__file__).resolve().parents[2] / "include/engine/winatomic36.h"
source = header.read_text(encoding="utf-8")
print("winatomic36.h", hashlib.sha256(header.read_bytes()).hexdigest())
checks = """
int main(void){
 uint32_t data[3]={12,7,23}, *p=data+1;
 if(exchange36(p,4)!=7||*p!=4)return 1;
 if(compare_exchange36(p,3,7)!=4||*p!=4)return 2;
 if(compare_exchange36(p,UINT32_MAX,4)!=4||*p!=UINT32_MAX)return 3;
 if(exchange_add36(p,1)!=UINT32_MAX||*p)return 4;
 if(decrement36(p)!=UINT32_MAX||*p!=UINT32_MAX)return 5;
 if(increment36(p)||*p)return 6;
 if(data[0]!=12||data[2]!=23)return 7;
 return 0;
}
"""
variants = [
    (0, "", ""),
    (1, "__atomic_exchange_n(p,value,", "__atomic_exchange_n(p,0,"),
    (2, "return expected;", "return value;"),
    (3, "&expected,value,0", "&expected,10,0"),
    (4, "__atomic_fetch_add", "__atomic_add_fetch"),
    (5, "__atomic_sub_fetch", "__atomic_fetch_sub"),
    (6, "__atomic_add_fetch", "__atomic_fetch_add"),
    (7, "return __atomic_exchange_n", "p[1]=0;return __atomic_exchange_n"),
]
with tempfile.TemporaryDirectory() as tmp:
    directory = Path(tmp)
    for code, old, new in variants:
        if old and source.count(old) != 1:
            raise ValueError(old)
        (directory / "trial.c").write_text(source.replace(old, new) + checks, encoding="utf-8")
        exe = directory / f"case{code}.exe"
        subprocess.run(["clang", "-O2", "-std=c11", "-Werror", "trial.c", "-o", exe], cwd=directory, check=True)
        actual = subprocess.run([exe], cwd=directory, timeout=10).returncode
        if actual != code:
            raise RuntimeError((old, code, actual))
        print("detected" if code else "production", actual, old, new)
print("Single-thread host arithmetic only. Guest dispatch and thread observations are separate.")
