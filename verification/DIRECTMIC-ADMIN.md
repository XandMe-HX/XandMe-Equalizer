# Direct Mic admin integration

Upstream: https://github.com/Onion-Alien/onion-board/tree/ce710deb73896186b8c9a1c9b2027d0968f4de26
GPL-3.0, original license at third_party/onion-board/LICENSE. Eleven untouched Python
source modules are in third_party/onion-board/admin; UPSTREAM.json records their Git
blob hashes. The build generator verifies every hash before applying namespace-only
changes (CLSID, registry/path prefix, mutex and friendly names). The DLL generator
uses the same CLSID and data namespace. No upstream DSP algorithm changes.

The adapter invokes upstream _put_on / _take_off, _secure_start, _admin_lock,
capture_endpoints, pick_slot, and upstream ring initialization. Normal CI only
runs read-only inventory, mock registry transactions, isolated DLL tests, and
unsigned activation rejection. The host still uses its existing C++ ring code.
The unsigned CI lab artifact is not a production installer.

Differences from Onion Board: no persistent elevated helper, no forced process
termination, no audio-service restart in the adapter, no automatic overwrite of
another installed XandMe transaction, no orphan recovery writes. Mutations require
a matching valid signature on the installed helper and DLL, x64, admin approval,
and stopped audio services. This is an intentional maintenance-only adapter,
not a claimed one-click production activation. An OEM driver may require a
componentized APO package instead of legacy global registration; signing alone
does not establish compatibility.

Microsoft reference:
https://learn.microsoft.com/en-us/windows-hardware/drivers/audio/implementing-audio-processing-objects
PyInstaller packaging:
https://pyinstaller.org/en/v6.16.0/man/pyi-makespec.html

Verification in Linux cloud: eleven mocked tests (empty, legacy, modern, composite,
failure rollback, external driver reset, ring layout, namespace, unsigned source,
non-admin, active-service rejection). Windows CI is required for packaged inventory
and real DLL transport. No physical device was changed.

Windows run 52324810880, job 161828445414: 11 mocked tests passed, upstream DLL
passed at 44.1/48 kHz, two instances, 30.00 ms lab ring delay (correlation 1.000),
forced writer death restored dry audio. EXE built, inventory returned an empty
list, unsigned activation was refused. CI wrapper propagated the expected code 1;
fixed runner exit handling, pending rerun. No physical activation.
