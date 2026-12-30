import tempfile,zipfile,sys
from pathlib import Path
import studio as s
with tempfile.TemporaryDirectory() as tmp:
    s.r.ROOT=Path(tmp)
    a=Path(tmp)/'example.zip'
    with zipfile.ZipFile(a,'w') as z:z.writestr('../bad.pth',b'x')
    try:s.ingest(a)
    except ValueError:pass
    else:raise AssertionError
    p=Path(tmp)/'A.pth';p.write_bytes(b'dummy')
    k,_=s.ingest(p)
    assert s.ingest(p)[0]==k
    s.save(k,dict(name='変更',pitch=-2,rate=0,protect=33))
    assert s.meta(k)['name']=='変更'
    for f in sys.argv[1:]:
        k,msg=s.ingest(Path(f))
        print(s.meta(k)['name'],msg,(s.r.folder(k)/'cover.png').exists())
    assert len(s.r.models())==len(sys.argv)
    print('Studio PASS')
