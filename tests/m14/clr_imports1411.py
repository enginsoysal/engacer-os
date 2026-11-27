"""Inventory the original Windows CLR binaries' PE import requirements."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess


def inventory(tool, path):
    with path.open("rb") as image:
        digest = hashlib.sha256()
        for chunk in iter(lambda: image.read(1024 * 1024), b""):
            digest.update(chunk)
    output = subprocess.run([tool, "--coff-imports", str(path)], check=True,
                            capture_output=True, text=True, encoding="utf-8").stdout
    architecture = re.search(r"^Arch: (\S+)$", output, re.MULTILINE)
    if not architecture:
        raise ValueError(f"No COFF architecture in {path.name}")

    imports = []
    for match in re.finditer(r"^(Import|DelayImport) \{\n(.*?)^\}", output,
                             re.MULTILINE | re.DOTALL):
        kind, body = match.groups()
        name = re.search(r"^  Name: (.+)$", body, re.MULTILINE)
        if not name:
            raise ValueError(f"No DLL name in import record for {path.name}")
        symbols = []
        for symbol in re.finditer(r"^ +Symbol: (.*?) \((\d+)\)$", body, re.MULTILINE):
            name_or_empty, hint_or_ordinal = symbol.groups()
            symbols.append({"name": name_or_empty} if name_or_empty
                           else {"ordinal": int(hint_or_ordinal)})
        if not symbols:
            raise ValueError(f"No symbols for {name[1]} in {path.name}")
        imports.append({"module": name[1], "load": "delay" if kind == "DelayImport" else "direct",
                        "symbols": symbols})
    return {"image": path.name, "sha256": digest.hexdigest(),
            "architecture": architecture[1], "imports": imports}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--llvm-readobj", default="llvm-readobj")
    parser.add_argument("image", type=Path, nargs="+")
    args = parser.parse_args()
    print(json.dumps([inventory(args.llvm_readobj, image) for image in args.image], indent=2))


if __name__ == "__main__":
    main()
