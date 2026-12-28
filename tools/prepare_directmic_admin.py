"""Generate a namespaced copy of the pinned GPL-3.0 Onion Board admin modules."""
import hashlib
import json
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "third_party/onion-board/admin"
OLD = "{C55E76FE-6667-4828-81FD-05B393FD649E}"
NEW = "{A6DC49DB-8FF2-45BC-B227-E40CD9978894}"

def prepare(out: Path):
    manifest = json.loads((SOURCE / "UPSTREAM.json").read_text())
    for relative, expected in manifest["blobs"].items():
        raw = (SOURCE / relative).read_bytes()  # -text in .gitattributes preserves blob bytes
        actual = hashlib.sha1(f"blob {len(raw)}\0".encode() + raw).hexdigest()
        if actual != expected:
            raise ValueError(f"Upstream hash mismatch: {relative}")
        code = raw.decode("utf-8")
        code = code.replace(OLD, NEW).replace("OnionBoard", "XandMeEqualizer")
        code = code.replace("Onion Board Mic Plugin", "XandMe Direct Mic Plugin")
        code = code.replace("Onion Board Mic", "XandMe Direct Mic")
        code = code.replace("Onion Board mic", "XandMe Direct Mic")
        code = code.replace("ONIONBOARD_LANG", "XANDME_ADMIN_LANG")
        target = out / relative
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(("# XandMe namespace adaptation; original GPL-3.0 Onion Board.\n" + code).encode())
        for parent in target.parents:
            if parent == out:
                break
            (parent / "__init__.py").touch()
    print(f"PASS: {len(manifest['blobs'])} upstream admin module blob hashes verified")

if __name__ == "__main__":
    prepare(Path(sys.argv[1]))
