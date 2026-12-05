"""Check native calculator algorithms against independent decimal/math values."""
import argparse
import ctypes
from decimal import Decimal, ROUND_DOWN
import json
import math
import random
from pathlib import Path
import subprocess
import sys

ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'tools/build'))
from m1 import pinned_tools

class View(ctypes.Structure):
    _fields_=[('text',ctypes.c_char*8192),('length',ctypes.c_uint32),('cursor',ctypes.c_uint32),
              ('dirty',ctypes.c_uint32),('calc_error',ctypes.c_uint32),('number',ctypes.c_int64),
              ('operand',ctypes.c_int64),('operation',ctypes.c_uint32),('entered',ctypes.c_uint32)]

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--audit", action="store_true", help="Run expanded cases without overwriting historical evidence")
    audit = parser.parse_args().audit
    work=ROOT/'build/m74/calculator-host';work.mkdir(parents=True,exist_ok=True);tools=pinned_tools()
    (work/'test.c').write_bytes(b'#define APP7_USER\n#include <engine/desktop/app.h>\n#include "calculator74.inc"\n__declspec(dllexport) void evaluate(app7_view *v,unsigned key){calculate74(v,key);}\n')
    subprocess.run([tools['clang'],'--target=x86_64-pc-windows-msvc','-std=c17','-O2','-ffreestanding','-fno-stack-protector',
                    '-I',str(ROOT/'include'),'-I',str(ROOT/'user'),'-c',str(work/'test.c'),'-o',str(work/'test.obj')],check=True,capture_output=True)
    subprocess.run([tools['lld-link'],'/dll','/noentry','/nodefaultlib','/machine:x64','/out:'+str(work/'test.dll'),str(work/'test.obj')],check=True,capture_output=True)
    dll=ctypes.CDLL(str(work/'test.dll'));dll.evaluate.argtypes=[ctypes.POINTER(View),ctypes.c_uint]
    def evaluate(keys):
        view=View()
        for key in keys:dll.evaluate(ctypes.byref(view),ord(key))
        if not (view.length<8192 and view.cursor<=view.length and view.text[view.length:]==b''):
            raise AssertionError(f"Invalid view for {keys!r}")
        return view
    cases=[('12.5*2=',Decimal('25')),('0.1+0.2=',Decimal('0.3')),('2+3*2=',Decimal('10')),
           ('1/3=',Decimal('0.333333')),('2.25r',Decimal('1.5')),('12q',Decimal('144')),
           ('4i',Decimal('0.25')),('50%',Decimal('0.5')),('0f',Decimal('32')),('32t',Decimal('0')),
           ('1m',Decimal('1.609344')),('1b',Decimal('0.453592')),
           ('90s',Decimal(str(math.sin(math.pi/2)))),('180o',Decimal('-1')),('1l',Decimal('0')),
           ('2l',Decimal(str(math.log(2)))),('0.000001*0.000001=',Decimal('0'))]
    for keys,expected in cases:
        view=evaluate(keys)
        if view.calc_error:
            raise AssertionError(keys)
        actual=Decimal(view.text.decode())
        if abs(actual-expected)>Decimal('0.00001'):
            raise AssertionError((keys,actual,expected))
    for keys in ['1/0=','1nr','0l','9223372036854.775807+1=','999999999999999999999999']:
        if not evaluate(keys).calc_error:
            raise AssertionError(keys)
    for keys in ['999999999999999999999999C2+2=','1/0=C2+2=']:
        view=evaluate(keys)
        if view.calc_error or view.text!=b'4':
            raise AssertionError(keys)
    report = dict(passed=True, host_only=True, normal_cases=len(cases), error_cases=5, recovery_cases=2)
    if audit:
        invalid_cases = ("1+2.1234567=", "2.1234567q", "1/0=+", "2.1234567+3=")
        for keys in invalid_cases:
            if not evaluate(keys).calc_error:
                raise AssertionError(f"Invalid input became a successful calculation: {keys}")
        for keys,value in (("1+2.1234567\x08=",b"3.123456"),("2.1234567C3*4=",b"12")):
            view=evaluate(keys)
            if view.calc_error or view.text!=value:
                raise AssertionError((keys,view.text,view.calc_error))
        seed=740613
        rng=random.Random(seed)
        for _ in range(512):
            a,b=(rng.randrange(1,10000000) for _ in range(2))
            left,right=Decimal(a)/1000000,Decimal(b)/1000000
            keys = f"{left:f}{'n' if rng.randrange(2) else ''}"
            if keys.endswith("n"):
                left=-left
            op=rng.choice("+-*/")
            keys+=f"{op}{right:f}="
            expected={"+":left+right,"-":left-right,"*":left*right,"/":left/right}[op]
            expected=expected.quantize(Decimal("0.000001"),rounding=ROUND_DOWN)
            view=evaluate(keys)
            if view.calc_error or Decimal(view.text.decode())!=expected:
                raise AssertionError((keys,view.text,expected))
        report.update(random_seed=seed, independent_decimal_cases=512,
                      invalid_input_persistence_cases=len(invalid_cases), audited_recovery_cases=2)
    out=work if audit else ROOT/'evidence/M7.4'
    out.mkdir(exist_ok=True)
    (out/'calculator-host-results.json').write_bytes((json.dumps(report,indent=2)+'\n').encode('utf-8'))
    print('Calculator algorithms PASS; native UI acceptance remains separate')

if __name__=='__main__':main()
