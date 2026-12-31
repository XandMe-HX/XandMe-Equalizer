import tempfile
import unittest
import wave
from pathlib import Path
from unittest.mock import patch
import earshot_sfx as sfx

class AdapterTests(unittest.TestCase):
    def test_render_and_no_overwrite(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            executable = root / "earshot.exe"
            executable.touch()
            output = root / "test.wav"
            def fake(args, **kwargs):
                self.assertEqual(args[1:3], ["make", sfx.CUES["tap"]])
                self.assertTrue(kwargs["check"])
                with wave.open(args[-1], "wb") as audio:
                    audio.setparams((1, 2, 16000, 0, "NONE", ""))
                    audio.writeframes(b"\x00\x00" * 1600)
            with patch.object(sfx.subprocess, "run", side_effect=fake):
                self.assertTrue(sfx.render(executable, "tap", output).samefile(output))
                sfx.validate(output)
                with self.assertRaises(FileExistsError):
                    sfx.render(executable, "tap", output)
                with self.assertRaises(ValueError):
                    sfx.render(executable, "music", output)
    def test_reject_invalid(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "bad.wav"
            path.write_bytes(b"bad")
            with self.assertRaises(ValueError):
                sfx.validate(path)

if __name__ == "__main__":
    unittest.main()
