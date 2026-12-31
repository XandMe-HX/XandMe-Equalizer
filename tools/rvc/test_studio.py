import tempfile,zipfile,sys
from pathlib import Path
import studio as s
assert s.identify('SquidIndo')=='Squidward Tentacles — Indonesian'
assert s.identify('Rice%20Shower')=='Rice Shower (Uma Musume)'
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
    # Tcl parsing is identical to the GUI <<Drop>> callback; no window server needed.
    import tkinter
    t=tkinter.Tcl()
    import io,pickle
    ckpt=io.BytesIO()
    with zipfile.ZipFile(ckpt,'w') as z:z.writestr('archive/data.pkl',pickle.dumps({'weight':{},'config':[],'version':'v2','sr':'48k'},protocol=2))
    sample=Path(tmp)/'Example Voice.zip'
    with zipfile.ZipFile(sample,'w') as z:
        z.writestr('Example Voice/voice.pth',ckpt.getvalue())
        z.writestr('Example Voice/voice.index',b'dummy')
    messages=[]
    s.process_drop(t.splitlist("{"+str(sample)+"}"),None,messages.append)
    assert len(s.r.models())==2 and "Struktur PTH lolos" in messages[0]
    s.process_drop(t.splitlist("{"+str(sample)+"}"),None,messages.append)
    assert len(s.r.models())==2 and "Duplikat" in messages[-1]
    paths=t.splitlist(" ".join("{"+str(Path(f).resolve())+"}" for f in sys.argv[1:]))
    statuses=[]
    s.process_drop(paths,None,statuses.append)
    for msg in statuses:print(msg)
    assert not any(msg.startswith("Gagal") for msg in statuses)
    if paths:
        import hashlib
        for f in paths:
            with zipfile.ZipFile(f) as z:
                for member in z.infolist():
                    ext=Path(member.filename).suffix.lower()
                    if ext not in ('.pth','.index'):continue
                    match=None
                    with z.open(member) as original:
                        expected=hashlib.file_digest(original,'sha256').hexdigest()
                    for key in s.r.models():
                        candidate=s.r.folder(key)/('voice'+ext)
                        if not candidate.exists() or candidate.stat().st_size!=member.file_size:continue
                        with candidate.open('rb') as extracted:
                            if hashlib.file_digest(extracted,'sha256').hexdigest()==expected:match=key;break
                    assert match is not None,member.filename
                    print(Path(f).name,ext,member.file_size,'SHA256 identical')
        for k in s.r.models():
            if k==s.ingest(p)[0]:continue
            print(s.meta(k)['name'],s.r.review_model(k),(s.r.folder(k)/'cover.png').exists())
        s.process_drop(paths,None,statuses.append)
        assert all("Duplikat" in msg for msg in statuses[-len(paths):])
    assert len(s.r.models())==len(sys.argv)+1
    print('Studio PASS')
