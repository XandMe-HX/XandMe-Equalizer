import tempfile,zipfile,wave,io,sys
from pathlib import Path
import os
from types import SimpleNamespace
import xme_rvc as r
with tempfile.TemporaryDirectory() as tmp:
    r.ROOT=Path(tmp)
    z=r.ROOT/'model.zip'
    with zipfile.ZipFile(z,'w') as f:
        f.writestr('../../escape.pth',b'dummy')
        f.writestr('x.index',b'idx')
    try:r.install('Test',z)
    except ValueError:pass
    else:raise AssertionError('Traversal accepted')
    assert not r.models()
    with zipfile.ZipFile(z,'w') as f:
        f.writestr('voice.pth',b'dummy')
        f.writestr('x.index',b'idx')
    r.install('Test',z)
    assert r.review_model('Test')['status']=='blocked'
    try:r.require_review('Test')
    except ValueError:pass
    else:raise AssertionError('Invalid checkpoint accepted')
    assert r.models()==['Test'] and not (r.ROOT/'models/escape.pth').exists()
    for args in [('../',0,0,0),('Test',25,0,0),('Test',0,float('nan'),0),('Test',0,0,.6)]:
        try: r.options(*args)
        except ValueError: pass
        else: raise AssertionError
    buf=io.BytesIO()
    with wave.open(buf,'wb') as w:
        w.setparams((1,2,32000,0,'NONE',''))
        w.writeframes(b'\x01\x00'*3200)
    os.environ["LOCALAPPDATA"]=tmp
    r.ENGINE=r.ROOT/"XandMe"/"RVC"/"Applio"
    r.ENGINE.mkdir(parents=True)
    r.PYTHON=Path(sys.executable)
    (r.ENGINE/'core.py').write_text('import shutil\ndef run_infer_script(input_path,output_path,**kw): shutil.copyfile(input_path,output_path)')
    from unittest.mock import patch
    with patch.object(r,"require_review"):
        assert r.convert(buf.getvalue(),dict(model='Test',pitch=0,rate=.3,protect=.33))==buf.getvalue()
print('RVC bridge mock PASS')

for target in ["Headphones (Realtek)", "CABLE-A Input (VB-Audio)", "Speakers (Realtek)"]:
    r.validate_route_names("Microphone (Realtek)",target)
for source,target in [("Microphone Stereo Mix","Headphones"),("Microphone","CABLE-B Input"),("Microphone","Desktop Audio"),("Microphone","Unknown Output"),("Microphone","Virtual Headset")]:
    try:r.validate_route_names(source,target)
    except ValueError:pass
    else:raise AssertionError((source,target))
r.live_metadata(SimpleNamespace(samplerate=48000,channels=1,frames=24000),24000)
for rate,ch,frames in [(0,1,10),(48000,3,100),(48000,1,48001),(48000,1,0)]:
    try:r.live_metadata(SimpleNamespace(samplerate=rate,channels=ch,frames=frames),24000)
    except ValueError:pass
    else:raise AssertionError((rate,ch,frames))
print("RVC route and bounded output PASS")

# Fake device and inference failure; no microphone, GPU or model is loaded.
from unittest.mock import MagicMock, patch
from types import ModuleType
sd=MagicMock()
sd.query_devices.side_effect=[{"name":"Microphone (Realtek)"},{"name":"Headphones (Realtek)"}]
output=MagicMock()
sd.OutputStream.return_value.__enter__.return_value=output
def input_stream(**kwargs):
    stream=MagicMock()
    stream.__enter__.side_effect=lambda:(kwargs["callback"]([0.1]*12,12,None,None),stream)[1]
    return stream
sd.InputStream.side_effect=input_stream
sf=MagicMock()
sf.write.side_effect=OSError("synthetic conversion failure")
scipy=ModuleType("scipy")
signal=ModuleType("scipy.signal")
signal.resample_poly=MagicMock()
scipy.signal=signal
with patch.dict(sys.modules,{"sounddevice":sd,"soundfile":sf,"numpy":MagicMock(),"scipy":scipy,"scipy.signal":signal}), \
     patch.object(r,"require_review"),patch.object(r,"options",return_value={}),patch.object(r,"engine",return_value=MagicMock()),patch("threading.Thread"):
    try:r._live(SimpleNamespace(input=1,output=2,name="Test",pitch=0,rate=0,protect=.33,block_ms=250))
    except RuntimeError as exc:assert "tidak ada fallback" in str(exc)
    else:raise AssertionError("Conversion failure was ignored")
    output.write.assert_not_called()
    sd.OutputStream.return_value.__exit__.assert_called_once()
print("RVC fail-closed simulated PASS")

# Timing and generation policy, independent of hardware and wall clock.
assert r.fresh_block(10,0,0,10.5,250)
assert not r.fresh_block(10,0,0,11.01,250)
assert not r.fresh_block(10,1,2,10.01,500)
assert not r.fresh_block(10,0,2,10.01,500)
assert not r.fresh_block(10,0,0,9,500)
assert r.fresh_block(10,4,4,11.9,1000)
print("RVC stale-block and mode generation PASS")
