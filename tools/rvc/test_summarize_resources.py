import json,os,subprocess,sys,tempfile,unittest
from pathlib import Path
from unittest.mock import patch
from summarize_resources import read_samples,summarize
from measure_resources import measure

class SummaryTests(unittest.TestCase):
    def test_trends_and_missing_gpu(self):
        rows=[dict(elapsed_s=10*i,processes={'1':dict(rss_mib=100+10*i,cpu_percent_total=i),'2':dict(rss_mib=200,cpu_percent_total=2) if i<7 else None},nvidia_adapters=None) for i in range(10)]
        s=summarize(rows)
        self.assertTrue(s['processes']['1']['memory_trend']['review_growth'])
        self.assertFalse(s['processes']['2']['memory_trend']['review_growth'])
        self.assertEqual(s['processes']['2']['missing_rss_samples'],3)
        self.assertEqual(s['processes']['1']['cpu_percent_total']['p95'],9)
        self.assertIsNone(s['nvidia_adapters'])
    def test_gpu_and_short_sample(self):
        s=summarize([dict(elapsed_s=1,processes={'42':dict(rss_mib=4,cpu_percent_total=3)},nvidia_adapters=[dict(adapter=0,gpu_percent=42,vram_used_mib=1024,vram_total_mib=4096)])])
        self.assertEqual(s['nvidia_adapters']['0']['vram_percent']['mean'],25)
        self.assertIsNone(s['processes']['42']['memory_trend'])
    def test_invalid_file(self):
        with tempfile.TemporaryDirectory() as tmp:
            path=Path(tmp)/'bad.jsonl';path.write_text('{"elapsed_s":1,"processes":{}}\n'*2)
            with self.assertRaises(ValueError):read_samples(path)
            path.write_text(json.dumps({'elapsed_s':10**500,'processes':{}})+'\n')
            with self.assertRaises(ValueError):read_samples(path)
            path.write_text('x'*65537)
            with self.assertRaises(ValueError):read_samples(path)
    def test_actual_simultaneous_processes(self):
        child=subprocess.Popen([sys.executable,'-c','import time;time.sleep(15)'])
        try:
            with tempfile.TemporaryDirectory() as tmp,patch('measure_resources.gpu_sample',return_value=None):
                path=Path(tmp)/'both.jsonl'
                measure([os.getpid(),child.pid],2,1,path)
                s=summarize(read_samples(path))
                for pid in [os.getpid(),child.pid]:
                    self.assertGreater(s['processes'][str(pid)]['rss_mib']['peak'],0)
                self.assertIsNone(s['nvidia_adapters'])
        finally:child.terminate();child.wait(timeout=5)

if __name__=='__main__':unittest.main()
