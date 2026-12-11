import argparse
import hashlib
import json
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[2]


def key(provider, name, ordinal):
    data = provider.to_bytes(2, "little") + bytes([not bool(name)])
    data += name.encode() if name else ordinal.to_bytes(2, "little")
    value = 14695981039346656037
    for byte in data:
        value = ((value ^ byte) * 1099511628211) & ((1 << 64) - 1)
    return value


def generate():
    """Reproduce the frozen diagnostics without rewriting live provider IDs."""
    report = json.loads((ROOT / "docs/roadmap/target-import-refusals145.json").read_bytes())
    raw_inventory = (ROOT / "evidence/M14/0/binary-inventory.json").read_bytes()
    if hashlib.sha256(raw_inventory).hexdigest() != report["inventory_sha256"]:
        raise RuntimeError("The frozen import inventory does not match the recorded digest")

    provider_source = (ROOT / "user/windows8/providers145.inc").read_text(encoding="utf-8")
    names = re.findall(r'"([^"]*)"', provider_source)
    for name, provider in report["provider_ids"].items():
        if not (0 < provider < len(names) and names[provider] == name):
            raise RuntimeError(f"Frozen provider ID changed: {name} ({provider})")

    inventory = json.loads(raw_inventory)["binaries"]
    selected = [
        row for row in inventory
        if (row["app"], row["relative_path"]) in (
            ("notepadpp", "notepad++.exe"), ("sumatra", "SumatraPDF-3.6.1-64.exe"))
        or row["sha256"] == "54febbd1f0a3875df16a4b88621cc0a10729b3c94b9a68639aab27d36fe39381"
    ]
    if len(selected) != 3:
        raise RuntimeError("The three pinned original import inventories are missing or ambiguous")
    observed = {(row["app"], provider["dll"], symbol)
                for row in selected for provider in row["imports"] for symbol in provider["symbols"]}
    keys = {}
    for row in report["imports"]:
        symbol = row["symbol"]
        dll = row["dll"]
        if (row["app"], dll, symbol) not in observed:
            raise RuntimeError(f"Refusal diagnostic has no pinned original import: {dll}!{symbol}")
        ordinal = int(symbol[1:]) if symbol.startswith("#") else 0
        provider = 0 if dll == "msi.dll" else report["provider_ids"][dll]
        value = key(provider, "" if ordinal else symbol, ordinal)
        identity = (provider, symbol)
        if value != int(row["key"], 16) or keys.setdefault(value, identity) != identity:
            raise RuntimeError(f"Refusal diagnostic key mismatch or collision: {dll}!{symbol}")
    if len(keys) != report["refusal_keys"] or len(keys) * 8 != report["table_bytes"]:
        raise RuntimeError("The frozen refusal counts do not match the full key set")

    values = "/* Generated refusal keys, never evidence of API compatibility. */\n"
    values += "static const uint64_t target_refusals145[]={\n"
    ordered = sorted(keys)
    for at in range(0, len(ordered), 4):
        values += " " + ",".join(f"UINT64_C(0x{value:016x})" for value in ordered[at:at + 4]) + ",\n"
    return {"user/windows8/target-refusals145.inc": (values + "};\n").encode()}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    for path, data in generate().items():
        target = ROOT / path
        if args.check:
            if target.read_bytes() != data:
                raise RuntimeError(f"Generated refusal data is stale: {path}")
        else:
            target.write_bytes(data)
    print("PASS compact target refusal generation" if args.check else
          "Generated compact refusal data; no API implementation claimed")


if __name__ == "__main__":
    main()
