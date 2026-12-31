import tempfile,zipfile
from pathlib import Path
import xme_rvc as r

with tempfile.TemporaryDirectory() as tmp:
    r.ROOT=Path(tmp)
    for i,compression in enumerate([zipfile.ZIP_STORED,zipfile.ZIP_BZIP2]):
        z=r.ROOT/'archive.zip'
        with zipfile.ZipFile(z,'w',compression=compression) as out:
            out.writestr('voice.pth',b'dummy')
            if not i:out.writestr('extra.pth',b'dummy')
        try:r.install('Test',z)
        except ValueError:pass
        else:raise AssertionError
        assert not r.models()
print('Duplicate and unsupported ZIP entries rejected')

# Inspect only: the deliberately unsafe GLOBAL is never unpickled.
with tempfile.TemporaryDirectory() as tmp:
    root=Path(tmp)
    p=root/'blocked.pth'
    with zipfile.ZipFile(p,'w') as z:z.writestr('archive/data.pkl',b'cos\nsystem\n.')
    assert r.inspect_checkpoint(p)['status']=='blocked'
    p=root/'stack.pth'
    with zipfile.ZipFile(p,'w') as z:z.writestr('archive/data.pkl',b'\x80\x04\x93.')
    assert r.inspect_checkpoint(p)['status']=='blocked'
    p=root/'valid-structure.pth'
    import pickle
    with zipfile.ZipFile(p,'w') as z:z.writestr('archive/data.pkl',pickle.dumps({'weight':{},'config':[],'version':'v2','sr':'48k'},protocol=2))
    assert r.inspect_checkpoint(p)=={'status':'candidate','version':'v2','sample_rate':'48k'}
print('Checkpoint static review PASS (no pickle execution)')
