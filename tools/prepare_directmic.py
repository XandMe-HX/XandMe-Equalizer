"""Build-time namespace patch for GPL-3.0 Onion Board APO. No DSP changes."""
from pathlib import Path
import subprocess
import sys
ROOT = Path(__file__).resolve().parents[1]
OUT = Path(sys.argv[1]) if len(sys.argv)>1 else ROOT/"build-directmic"
OUT.mkdir(parents=True,exist_ok=True)
ids = {"obmic.cpp":"66295fbb56bf43081db75f97f282be8c37dc3428",
       "testhost.cpp":"10d151d34aeb78b0da5e2ff5407bb8b116805a50",
       "LICENSE":"f288702d2fa16d3cdf0035b15a9fcbc552cd88e7"}
old = "{0xc55e76fe, 0x6667, 0x4828, {0x81, 0xfd, 0x05, 0xb3, 0x93, 0xfd, 0x64, 0x9e}}"
new = "{0xa6dc49db, 0x8ff2, 0x45bc, {0xb2, 0x27, 0xe4, 0x0c, 0xd9, 0x97, 0x88, 0x94}}"
for name,sha in ids.items():
    path=ROOT/"third_party/onion-board"/name
    actual=subprocess.check_output(["git","hash-object",str(path)],text=True).strip()
    if actual!=sha: raise SystemExit(f"Upstream hash mismatch: {name}")
    data=path.read_bytes()
    if name=="LICENSE":
        (OUT/name).write_bytes(data);continue
    code=data.decode("utf-8")
    if code.count(old)!=1: raise SystemExit(f"Unexpected CLSID occurrence: {name}")
    code=code.replace(old,new).replace("C55E76FE-6667-4828-81FD-05B393FD649E","A6DC49DB-8FF2-45BC-B227-E40CD9978894")
    code=code.replace("OnionBoard","XandMeEqualizer")
    code=code.replace("Onion Board mic","XandMe Direct Mic")
    (OUT/name).write_bytes(("// Modified by XandMe, 2026-12-28: distinct APO CLSID, file/registry namespace and label only; original Onion Board GPL-3.0.\n"+code).encode("utf-8"))
print("PASS: pinned upstream hashes; generated distinct XandMe APO identity")
