"""Exercise original upstream registry transaction code with an in-memory registry."""
import copy
import pathlib
import struct
import sys
import types
import unittest
from unittest.mock import patch

sys.path.insert(0, str(pathlib.Path(sys.argv.pop(1)).resolve()))
# Always mock winreg: these tests must never modify real MMDevices or HKLM.
reg = types.ModuleType("winreg")
for key, value in {"HKEY_LOCAL_MACHINE": 1, "HKEY_CURRENT_USER": 2,
                   "REG_SZ": 1, "REG_BINARY": 3, "REG_DWORD": 4,
                   "REG_MULTI_SZ": 7, "REG_QWORD": 11}.items():
    setattr(reg, key, value)
reg.DeleteKey = lambda *_: None
sys.modules["winreg"] = reg
from engine.mic import micadmin as a, micbase as b, micring as ring
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1] / "tools"))
import directmic_admin as adapter

GUID = "{1b2a8765-AAAA-1234-9999-123456789abc}".lower()
FXKEY = rf"{b.CAPTURE_KEY}\{GUID}\FxProperties"
STATE = rf"{b.ENDPOINTS_KEY}\{GUID}"
OEM = "{12345678-1111-2222-3333-123456789ABC}"

class Registry:
    def __init__(self, values):
        self.keys = {FXKEY: copy.deepcopy(values)}
        self.fail = None
    def open(self, path, create=True):
        created = path not in self.keys
        if created and not create:
            raise FileNotFoundError(path)
        data = self.keys.setdefault(path, {})
        owner = self
        class Key:
            def __enter__(self): return self
            def __exit__(self, *_): pass
            def get(self, name): return copy.deepcopy(data.get(name))
            def set(self, name, kind, value):
                if owner.fail == (path, name):
                    owner.fail = None
                    raise OSError("injected write failure")
                data[name] = (copy.deepcopy(value), kind)
            def delete(self, name): data.pop(name, None)
            def set_raw(self, name, kind, raw): data[name] = (raw, kind)
        k = Key()
        k.created = created
        return k
    def delete(self, *_args):
        self.keys.pop(_args[-1], None)

class Tests(unittest.TestCase):
    def exercise(self, before, fault=False, reset=False):
        fake = Registry(before)
        with patch.object(a, "_BackupKey", fake.open), patch.object(a, "_StateKey", fake.open),              patch.object(a, "stream_only", return_value=False),              patch.object(a, "_own_effects"), patch.object(a, "_delete_if_empty"),              patch.object(reg, "DeleteKey", fake.delete):
            if fault:
                fake.fail = (FXKEY, b.MODES_KEY % b.EFX)
                with self.assertRaises(OSError):
                    a._install_endpoint(GUID, None)
            else:
                a._install_endpoint(GUID, None)
                slot = fake.keys[STATE]["Slot"][0]
                self.assertTrue(a._is_ours(fake.keys[FXKEY][b.FX % slot][0]))
                if reset:
                    fake.keys[FXKEY][b.FX % slot] = (OEM, reg.REG_SZ)
                    expected = copy.deepcopy(fake.keys[FXKEY])
            a._uninstall_endpoint(GUID)
            self.assertEqual(fake.keys[FXKEY], expected if reset else before)
            self.assertNotIn(STATE, fake.keys)
    def test_empty(self): self.exercise({})
    def test_legacy(self): self.exercise({b.FX % b.LFX: (OEM, reg.REG_SZ)})
    def test_modern(self): self.exercise({b.FX % b.EFX: (OEM, reg.REG_SZ)})
    def test_composite(self): self.exercise({b.FX % b.COMPOSITE_EFX: ([OEM], reg.REG_MULTI_SZ)})
    def test_rollback(self): self.exercise({}, fault=True)
    def test_driver_reset(self): self.exercise({}, reset=True)
    def test_ring(self):
        data = ring.new_ring_bytes()
        self.assertEqual(len(data), 4096+65536*4+32768*8)
        self.assertEqual(struct.unpack_from("<4I", data), (0x434D424F, 2, 48000, 65536))
        self.assertEqual(struct.unpack_from("<I", data, 36)[0], 1)
    def test_unsigned_source_refused(self):
        with self.assertRaises(PermissionError):
            adapter.trusted_payload()
    def test_non_admin_refused(self):
        with patch.object(a, "_is_admin", return_value=False), patch.object(a, "_put_on") as put:
            with self.assertRaises(PermissionError):
                adapter.mutate("activate", GUID)
            put.assert_not_called()
    def test_running_services_refused(self):
        with patch.object(a, "_is_admin", return_value=True), \
             patch.object(adapter, "trusted_payload", return_value=pathlib.Path("signed.dll")), \
             patch.object(adapter.safefs, "guard"), patch.object(a, "_admin_lock", return_value=1), \
             patch.object(a, "_release") as release, \
             patch.object(a, "_service_states", return_value={"Audiosrv": "Running"}), \
             patch.object(a, "_put_on") as put:
            with self.assertRaises(RuntimeError):
                adapter.mutate("activate", GUID)
            put.assert_not_called()
            release.assert_called_once_with(1)
    def test_namespace(self):
        self.assertNotEqual(b.CLSID, "{C55E76FE-6667-4828-81FD-05B393FD649E}")
        self.assertIn("XandMeEqualizer", b.STATE_KEY)
        self.assertIn("XandMeEqualizer", a._LOCK_NAME)

if __name__ == "__main__":
    unittest.main()
