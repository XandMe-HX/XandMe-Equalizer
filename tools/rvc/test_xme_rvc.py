import tempfile,zipfile,wave,io,sys
from pathlib import Path
import os
import xme_rvc as r
with tempfile.TemporaryDirectory() as tmp:
    r.ROOT=Path(tmp)
    z=r.ROOT/'model.zip'
    with zipfile.ZipFile(z,'w') as f:
        f.writestr('../../escape.pth',b'dummy')
        f.writestr('x.index',b'idx')
    r.install('Test',z)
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
    assert r.convert(buf.getvalue(),dict(model='Test',pitch=0,rate=.3,protect=.33))==buf.getvalue()
print('RVC bridge mock PASS')
