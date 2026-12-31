"""Verify cross-process RVC reservation and OS recovery on process exit."""
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
import xme_rvc as rvc

class ReservationTest(unittest.TestCase):
    def test_cross_process(self):
        with tempfile.TemporaryDirectory() as tmp:
            old=rvc.ROOT
            rvc.ROOT=Path(tmp)
            child=subprocess.Popen([sys.executable,'-u','-c',
                'import xme_rvc as r; from pathlib import Path; import sys,time\nr.ROOT=Path(sys.argv[1])\nwith r.reservation():\n print("ready",flush=True);time.sleep(30)',tmp],
                stdout=subprocess.PIPE,text=True)
            try:
                self.assertEqual(child.stdout.readline().strip(),'ready')
                with self.assertRaises(ValueError):
                    with rvc.reservation():pass
            finally:
                child.terminate()
                child.wait(timeout=5)
                child.stdout.close()
                rvc.ROOT=old
            try:
                rvc.ROOT=Path(tmp)
                with rvc.reservation():pass
            finally:rvc.ROOT=old

if __name__=='__main__':unittest.main()
