# Direct Mic production deployment boundary
Reference: Onion Board ce710deb73896186b8c9a1c9b2027d0968f4de26, engine/mic/micadmin.py blob d2f29d0ad49d84ecab5e3dbc67581f42b0686fe1.

The pinned lab DLL and its audio algorithm are unchanged; it uses a distinct XandMe CLSID. The upstream administrator tool registers a machine-wide COM/APO, chooses effect slots, snapshots values, may remove legacy effects and re-enable system effects, and restarts Windows audio. Its recovery covers other mic apps and stuck audio services. This is not equivalent to a componentized Windows package, and copying the administrator helper would not prove Realtek compatibility.

The current installer is per-user and does not register APOs or change drivers. It now stages updates beside the old installation, closes the app, promotes the staged directory and restores the previous version on promotion failure. It rejects unowned files and preserves settings and presets. It never includes the lab DLL in the user installer.

## Required inputs before producing the all-in-one physical Direct Mic installer

1. Read-only inventory of the actual capture endpoint, hardware/compatible IDs and existing effect configuration. No guessed IDs.
2. Review the existing OEM effect compatibility and correct SFX/EFX integration; do not overwrite or disable OEM effects blindly.
3. A componentized APO package using the supported Windows 11 extension INF and APO component INF model, with an appropriate catalog and signing. Review the DLL against APO/HLK requirements, including the upstream memory and callback behavior. Do not use signing bypasses.
4. A reviewed administrator activation/uninstall helper bound to the exact package identity; only operate on the chosen compatible endpoint and our own driver package. Do not accept arbitrary DLL paths, force-delete other packages, or turn off protections.
5. Verify actual dry/wet capture, unmodified desktop routing, two apps, USB/headphone hotplug, existing OEM effects, recovery, rollback, signed package uninstall and actual 30-minute latency/xrun measurements.
6. Only then include the verified package and helper in the production installer. No physical package or certificate is available in the CI build at this checkpoint.

Microsoft: https://learn.microsoft.com/en-us/windows-hardware/drivers/audio/implementing-audio-processing-objects
Microsoft: https://learn.microsoft.com/en-us/windows-hardware/drivers/devtest/pnputil-command-syntax

The current CI artifacts are development candidates, not an all-in-one production APO installer.
