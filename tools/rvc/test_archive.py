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
