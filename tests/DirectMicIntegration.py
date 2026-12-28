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

# Actual APO replacement latency and abrupt-writer death with deterministic noise.
# This measures the lab ring/transport only, not WASAPI hardware or RNNoise latency.
rate=48000
with tempfile.TemporaryDirectory() as tmp:
    root=Path(tmp);ring=root/"XandMeEqualizer"/"MicPlugin"/"ring2.bin"
    ring.parent.mkdir(parents=True)
    buf=bytearray(4096+65536*4+32768*8)
    struct.pack_into("<4I",buf,0,0x434d424f,2,48000,65536)
    struct.pack_into("<I2fI",buf,36,1,1.,1.,32768)
    ring.write_bytes(buf)
    env=dict(os.environ,ProgramData=str(root));out=root/"noise.f32"
    host=subprocess.Popen([str(build/"testhost.exe"),str(build/"XandMeDirectMic.dll"),str(out),str(rate),"1","5","0.125","1","-1"],env=env)
    bridge=None
    try:
        time.sleep(.5)
        bridge=subprocess.Popen([str(build/"probe.exe"),str(ring),"gain"],env=env)
        time.sleep(2.5)
        if bridge.poll() is not None:raise RuntimeError("bridge quit before crash test")
        bridge.kill();bridge.wait(timeout=5)
        if host.wait(timeout=10):raise RuntimeError("APO noise test failed")
    finally:
        if bridge is not None and bridge.poll() is None:bridge.kill();bridge.wait()
        if host.poll() is None:host.kill();host.wait()
    samples=array("f");samples.frombytes(out.read_bytes())
    if len(samples)!=rate*5:raise RuntimeError("short noise output")
    def noise(f):
        z=(f*2654435761)&0xffffffff
        z^=z>>15;z=(z*2246822519)&0xffffffff;z^=z>>13
        return .125*((z&0xffff)/32768.-1.)
    ref=[noise(i) for i in range(rate*5)]
    # Estimate delay using a narrow mid-stream window and normalized correlation.
    indices=list(range(rate*2,rate*2+3200,13))
    import math
    power=sum(samples[i]**2 for i in indices)
    def score(lag):
        x=sum(ref[i-lag]**2 for i in indices)
        return sum(samples[i]*ref[i-lag] for i in indices)/math.sqrt(max(1e-20,x*power))
    lag=max(range(6001),key=score)
    corr=score(lag)
    if corr<.65 or not 0<lag<=6000:raise RuntimeError(f"unverified lag {lag}, corr {corr}")
    ratio=math.sqrt(power/max(1e-20,sum(ref[i-lag]**2 for i in indices)))
    if not 1.5<ratio<2.5:raise RuntimeError(f"gain not found: {ratio}")
    tail=range(rate*4,rate*5)
    if sum(abs(samples[i]-ref[i])<.002 for i in tail)<rate*.9:raise RuntimeError("no fail-dry after killed writer")
    print(f"PASS: abrupt writer death restores raw audio; lab ring delay {lag/rate*1000:.2f} ms, correlation {corr:.3f}")
