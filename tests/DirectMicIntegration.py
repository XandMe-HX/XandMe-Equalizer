"""Exercise the real upstream-derived APO in its testhost, never in audiodg."""
from pathlib import Path
from array import array
import os, struct, subprocess, sys, tempfile, time
build=Path(sys.argv[1]).resolve()
for rate in (44100,48000):
    with tempfile.TemporaryDirectory() as tmp:
        root=Path(tmp)
        ring=root/"XandMeEqualizer"/"MicPlugin"/"ring2.bin"
        ring.parent.mkdir(parents=True)
        buf=bytearray(4096+65536*4+32768*8)
        struct.pack_into("<4I",buf,0,0x434d424f,2,48000,65536)
        struct.pack_into("<I2fI",buf,36,1,1.,1.,32768)
        ring.write_bytes(buf)
        env=dict(os.environ,ProgramData=str(root))
        out=root/"out.f32"
        host=subprocess.Popen([str(build/"testhost.exe"),str(build/"XandMeDirectMic.dll"),str(out),str(rate),"1","5","0.125","2"],env=env)
        try:
            time.sleep(.5)
            subprocess.run([str(build/"probe.exe"),str(ring)],check=True,timeout=10,env=env)
            if host.wait(timeout=10):raise RuntimeError("APO testhost failed")
        finally:
            if host.poll() is None:host.kill();host.wait()
        for path in (out,Path(str(out)+".1")):
            samples=array("f");samples.frombytes(path.read_bytes())
            if len(samples)!=rate*5:raise RuntimeError("short output")
            wet=samples[rate*2:rate*3];dry=samples[rate*4:]
            if sum(abs(x-.25)<.01 for x in wet)<len(wet)*.8:raise RuntimeError("processed signal not observed")
            if sum(abs(x-.125)<.01 for x in dry)<len(dry)*.8:raise RuntimeError("dry recovery not observed")
        print(f"PASS: actual APO DLL, {rate} Hz, two instances, processed signal and fail-dry")
