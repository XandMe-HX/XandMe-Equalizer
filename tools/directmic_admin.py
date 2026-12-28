"""XandMe Direct Mic adapter. Original registry/ring transactions are upstream GPL-3.0.

Read-only inventory needs no admin. Mutations require a protected, signed deployment
and an explicitly stopped Windows audio service; no service/task or security changes.
"""
import argparse
import json
import logging
from pathlib import Path
import struct
import subprocess
import sys

from engine.mic import micadmin as admin, micbase as base, micstate as state, safefs
from soundboard.win import systools

def inventory():
    installed = set(state.installed_on())
    result = []
    for e in state.capture_endpoints():
        values = state._fx_values(e["guid"])
        slot = admin.pick_slot({p: values.get(base.FX % p)
                                for p in (*base.MODERN, *base.LEGACY, *base.COMPOSITE)})[1]
        result.append(dict(e, installed=e["guid"] in installed, candidate_slot=slot))
    return result

def trusted_payload():
    # The source runner and CI artifact are deliberately unable to mutate the machine.
    if not getattr(sys, "frozen", False) or struct.calcsize("P") != 8:
        raise PermissionError("A signed installed x64 helper is required")
    root = base.program_files() / "XandMe Direct Mic Setup"
    exe = Path(sys.executable)
    dll = root / "XandMeDirectMic.dll"
    if exe.parent.resolve() != root.resolve() or not dll.is_file():
        raise PermissionError("Install signed helper and DLL under Program Files first")
    # Use a fully qualified Windows system binary, no shell or profile.
    powershell = systools.system32() / "WindowsPowerShell/v1.0/powershell.exe"
    ps = (
        "$ErrorActionPreference='Stop'; "
        "$a=Get-AuthenticodeSignature -LiteralPath '" + str(exe).replace("'", "''") + "'; "
        "$b=Get-AuthenticodeSignature -LiteralPath '" + str(dll).replace("'", "''") + "'; "
        "if($a.Status -ne 'Valid' -or $b.Status -ne 'Valid' -or "
        "$a.SignerCertificate.Thumbprint -ne $b.SignerCertificate.Thumbprint){exit 1}"
    )
    subprocess.run([str(powershell), "-NoProfile", "-NonInteractive", "-Command", ps],
                   check=True, timeout=30)
    return dll

def mutate(action, guid):
    if not admin._is_admin():
        raise PermissionError("Run the installed helper with administrator approval")
    dll = trusted_payload()
    if not base._GUID.fullmatch(guid):
        raise ValueError("A capture endpoint GUID is required")
    guid = guid.lower()
    safefs.guard()
    lock = admin._admin_lock()
    if lock is None:
        raise RuntimeError("Another XandMe APO transaction is running")
    try:
        # No forced audiodg termination, stopping services or unrelated app edits.
        services = admin._service_states()
        if not services or any(services.get(n) != "Stopped" for n in admin.AUDIO_SERVICES):
            raise RuntimeError("Windows Audio must already be stopped for maintenance")
        endpoints = inventory()
        installed = set(state.installed_on())
        if action == "remove":
            if guid not in installed:
                raise ValueError("No saved XandMe endpoint transaction for this GUID")
        else:
            if guid not in {e["guid"] for e in endpoints}:
                raise ValueError("Unknown capture endpoint GUID")
            if installed:
                raise RuntimeError("Remove the existing XandMe activation before installing")
            if state.anything_installed():
                raise RuntimeError("Existing registration without endpoint backup: manual review required")
            for e in endpoints:
                if any(state._is_ours(v) for v in state._fx_values(e["guid"]).values()):
                    raise RuntimeError("Orphan APO slot: manual recovery required")
        admin._secure_start()
        if action == "remove":
            return admin._take_off(guid)
        try:
            return admin._put_on(guid, None, dll)
        except BaseException:
            # The upstream install rolls back endpoint values on failure. If no
            # endpoint backup remains, remove its own global registration and files.
            if not state.installed_on():
                admin._take_off(None)
            raise
    finally:
        admin._release(lock)

def main():
    logging.basicConfig(level=logging.INFO)
    parser = argparse.ArgumentParser()
    parser.add_argument("action", choices=("list", "activate", "remove"))
    parser.add_argument("guid", nargs="?")
    args = parser.parse_args()
    if args.action == "list":
        print(json.dumps(inventory(), ensure_ascii=True, indent=2))
        return 0
    if not args.guid:
        parser.error("endpoint GUID required")
    try:
        return mutate(args.action, args.guid)
    except Exception as exc:
        logging.error("%s: %s", type(exc).__name__, exc)
        return 1

if __name__ == "__main__":
    sys.exit(main())
