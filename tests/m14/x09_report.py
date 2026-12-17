"""Replay the captured QEMU observations and test rejection of contradictory records."""
import copy
import json
from pathlib import Path
import sys

root=Path(sys.argv[1])
phases=("cmake","include","exclude","unknown","late")
rows={k:json.loads((root/(k+".json")).read_text(encoding="utf-8-sig"))
      for k in ("results","inputs","oracle",*phases)}
def check(ok,why):
    if not ok:raise ValueError(why)


def validate(r):
    build=r["results"]
    source=r["inputs"]
    check("ENGINE_OS_KERNEL_ENTRY build="+build["build_id"] in build["install"] and
          build["install"][-1]=="M6_INSTALL_PASS","installation")
    check(source["cmake_sha256"]=="0041a25845bc8c399b42d20f836616cb0b7020a8605348c089563bbc0c023356","original")
    actions={a[0] for a in source["CustomAction"] if a[1]=="307"}
    check(len(actions)==8,"action count")
    for seq in ("InstallUISequence","InstallExecuteSequence"):
        check({int(a[2]) for a in source[seq] if a[0] in actions}==set(range(51,59)),"sequence")
    check(len({row["sha256"] for row in source["packages"].values()})==4,"inputs")
    for phase in phases:
        row=r[phase]
        ok=phase in ("include","exclude")
        check(all(row[k]==build[k] for k in ("commit","media","build_id")),"media")
        check(row["clone"]["source_sha256"]==row["clone"]["clone_sha256"]==r["cmake"]["clone"]["source_sha256"],"clone")
        check(row["sha256"]==(source["cmake_sha256"] if phase=="cmake" else source["packages"][phase]["sha256"]),"fixture")
        check((12003 in row["buttons"])==ok,"consent")
        text=row["message"]+"\n"+row["output"]
        traces=[(phase,"review")]
        if ok:
            enabled=phase=="include"
            expected=source["seed"]+("x" if enabled else "xx")
            check(source["packages"][phase]["expected"]==expected and r["oracle"][phase]==dict(
                steps=[["InitValue","FLAG","1"],["ClearValue","FLAG",""],["AppendValue","RESULT",source["seed"]+"x"]],
                help_selected=int(enabled)),"Windows reference")
            check("MSI first-sequence properties applied: 3 skipped: 1" in text and
                  ("Selected original files: 106 bytes: 5882028" if enabled else
                   "Selected original files: 105 bytes: 5754584") in text,"selection")
            check(row["install_output"].count("MSI first-sequence properties applied: 3 skipped: 1")==1,"install assignments")
            check(row["7z.exe"]=="dc0493429fe28136fcb177a0e77c9875cbb3b0bff5f2f8eeba4df302e98cef76","common program")
            check(row["help_present"]==enabled,"help file")
            if enabled:
                check(row["7-zip.chm"]=="ead6f6a6b36c7bc39563d9eec1ea76f08c03c3e654e41c5e8804cbda35253b95","help digest")
            else:
                check("7-zip.chm" not in row and row["raw_absence"].endswith("/7-zip.chm"),"raw absence")
            traces.extend([(phase+"-installed","install_log"),(phase+"-cold","cold")])
        else:
            reason={"late":"First-sequence MSI properties require","unknown":"Unsupported MSI action type 563",
                    "cmake":"MSI directory table exceeds its bound."}[phase]
            check(reason in text and "M147_NATIVE_MSI_READ_ONLY_PLAN_PASS" not in text,"refusal")
            if phase=="cmake":
                check("MSI first-sequence properties applied: 1 skipped: 7" in text,"CMake assignments")
        for name,field in traces:
            serial=(root/(name+".txt")).read_text().splitlines()
            check("M7_DESKTOP_READY build="+build["build_id"] in serial and
                  not any("KERNEL_PANIC" in s for s in serial),"boot")
            check(row[field]==[s for s in serial if s.startswith(("M8_CPL3_CREATED","M8_JOB_","M7_DESKTOP_READY"))],"serial")
            if field!="cold":
                check(row[field][-1].startswith("M8_JOB_DONE" if ok else "M8_JOB_FAILED"),"worker")


validate(rows)
rejected={}
def reject(name,fn):
    r=copy.deepcopy(rows)
    fn(r)
    try:validate(r)
    except ValueError as ex:rejected[name]=str(ex)
    else:raise RuntimeError("accepted "+name)


reject("different ISO",lambda r:r["late"].update(media={}))
reject("different original",lambda r:r["cmake"].update(sha256="other"))
reject("no install",lambda r:r["results"].update(install=[]))
reject("missing action",lambda r:r["inputs"].update(CustomAction=[]))
reject("missing UI sequence",lambda r:r["inputs"].update(InstallUISequence=[]))
reject("different template",lambda r:r["include"]["clone"].update(clone_sha256="other"))
reject("wrong Windows result",lambda r:r["oracle"]["exclude"].update(help_selected=1))
reject("unknown accepted",lambda r:r["unknown"].update(buttons=[12003]))
reject("no selection",lambda r:r["include"].update(output=""))
reject("included file missing",lambda r:r["include"].update(help_present=False))
reject("excluded file present",lambda r:r["exclude"].update(help_present=True))
reject("wrong help bytes",lambda r:r["include"].update({"7-zip.chm":"other"}))
reject("wrong executable",lambda r:r["exclude"].update({"7z.exe":"other"}))
reject("no install assignments",lambda r:r["exclude"].update(install_output=""))
reject("no cold boot",lambda r:r["exclude"].update(cold=[]))
reject("false CMake success",lambda r:r["cmake"].update(buttons=[12003]))
print(json.dumps(dict(commit=rows["results"]["commit"],iso=rows["results"]["media"]["EngacerOS-M14LOCAL.iso"],
                      rejected=rejected),indent=2))
