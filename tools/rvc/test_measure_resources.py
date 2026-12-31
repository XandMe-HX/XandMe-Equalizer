import json,os,tempfile,unittest
from pathlib import Path
from unittest.mock import patch,Mock
from measure_resources import gpu_sample,measure
class Tests(unittest.TestCase):
    def test_gpu(self):
        with patch("measure_resources.shutil.which",return_value=None):
            self.assertIsNone(gpu_sample())
        with patch("measure_resources.shutil.which",return_value="nvidia-smi"),patch("measure_resources.subprocess.run",return_value=Mock(stdout="0, 34, 1024, 4096\n")):
            self.assertEqual(gpu_sample()[0]["vram_used_mib"],1024)
        with patch("measure_resources.shutil.which",return_value="nvidia-smi"),patch("measure_resources.subprocess.run",return_value=Mock(stdout="bad")):
            self.assertIsNone(gpu_sample())
    def test_measure(self):
        with tempfile.TemporaryDirectory() as d,patch("measure_resources.gpu_sample",return_value=None):
            f=Path(d)/"samples.jsonl"
            measure([os.getpid()],1,1,f)
            data=json.loads(f.read_text().splitlines()[0])
            self.assertGreater(data["processes"][str(os.getpid())]["rss_mib"],0)
            self.assertIsNone(data["nvidia_adapters"])
            with self.assertRaises(FileExistsError):measure([os.getpid()],1,1,f)
if __name__=="__main__":unittest.main()
