"""Local RVC bridge. Only import trusted, authorized models."""
import argparse, io, json, os, re, shutil, subprocess, sys, tempfile, time, wave, zipfile, pickletools, stat
from pathlib import Path

ROOT = Path(os.environ.get("LOCALAPPDATA", Path.home())) / "XandMe" / "RVC"
ENGINE = ROOT / "Applio"
PYTHON = ENGINE / "env" / "python.exe"

def folder(name):
    if not isinstance(name,str) or not re.fullmatch(r'[A-Za-z0-9_-]{1,48}',name):
        raise ValueError("Nama model tidak valid.")
    return ROOT / "models" / name

def models():
    return sorted(p.parent.name for p in (ROOT/"models").glob("*/voice.pth")
                  if re.fullmatch(r'[A-Za-z0-9_-]{1,48}',p.parent.name))

MAX_MEMBER=512*1024**2
MAX_ARCHIVE=1024**3
ALLOWED_GLOBALS={"collections OrderedDict","torch._utils _rebuild_tensor_v2",
                 "torch._utils _rebuild_tensor","torch._utils _rebuild_parameter"} | {
    "torch "+kind+"Storage" for kind in ("Float","Half","Double","Long","Int","Short","Byte","Char","Bool","BFloat16")}
ALLOWED_OPS=set("PROTO STOP MARK EMPTY_DICT EMPTY_LIST EMPTY_TUPLE TUPLE TUPLE1 TUPLE2 TUPLE3 APPEND APPENDS SETITEM SETITEMS BININT BININT1 BININT2 LONG1 LONG4 BINFLOAT BINUNICODE SHORT_BINUNICODE BINBYTES SHORT_BINBYTES BINPUT LONG_BINPUT BINGET LONG_BINGET GLOBAL REDUCE BUILD BINPERSID NEWTRUE NEWFALSE NONE FRAME MEMOIZE".split())

def bounded_members(z,limit=128):
    entries=z.infolist()
    if len(entries)>limit or sum(f.file_size for f in entries)>MAX_ARCHIVE:
        raise ValueError("Arsip terlalu besar atau terlalu banyak entri.")
    seen=set()
    for f in entries:
        name=f.filename.replace(chr(92),"/")
        parts=name.rstrip("/").split("/")
        if (not name or name.startswith("/") or ":" in name or any(x in ("",".","..") for x in parts)
            or name.casefold() in seen or f.flag_bits&1 or f.file_size>MAX_MEMBER
            or stat.S_ISLNK(f.external_attr>>16)
            or f.compress_type not in (zipfile.ZIP_STORED,zipfile.ZIP_DEFLATED)):
            raise ValueError("Entri ZIP tidak aman atau tidak didukung.")
        seen.add(name.casefold())
    return entries

def inspect_checkpoint(path):
    """Non-executing structural scan. Candidate is not a security or inference certificate."""
    result={"status":"blocked","version":None,"sample_rate":None}
    try:
        if not 0<path.stat().st_size<=MAX_MEMBER:return result
        with zipfile.ZipFile(path) as z:
            entries=bounded_members(z,8192)
            pickles=[f for f in entries if f.filename.endswith("/data.pkl")]
            if len(pickles)!=1 or pickles[0].file_size>1024**2:return result
            with z.open(pickles[0]) as src:raw=src.read(1024**2+1)
        if len(raw)>1024**2:return result
        previous=None
        keys=set()
        end=-1
        for opcode,arg,at in pickletools.genops(raw):
            if opcode.name not in ALLOWED_OPS:return result
            if opcode.name=="GLOBAL" and arg not in ALLOWED_GLOBALS:return result
            if opcode.name in ("BINPUT","LONG_BINPUT","MEMOIZE"):continue
            if previous=="sr" and arg in ("32k","40k","48k"):result["sample_rate"]=arg
            if previous=="version" and arg in ("v1","v2"):result["version"]=arg
            if isinstance(arg,str) and arg in ("weight","config","sr","version"):keys.add(arg)
            previous=arg
            if opcode.name=="STOP":end=at+1
        if end==len(raw) and {"weight","config","sr","version"}<=keys and result["version"] and result["sample_rate"]:
            result["status"]="candidate"
    except (OSError,ValueError,OverflowError,UnicodeError,zipfile.BadZipFile,RuntimeError):
        pass
    return result

def review_model(key):
    d=folder(key)
    result=inspect_checkpoint(d/"voice.pth")
    result["has_index"]=(d/"voice.index").is_file()
    return result

def require_review(key):
    result=review_model(key)
    if result["status"]!="candidate":
        raise ValueError("Checkpoint tidak lolos pemeriksaan struktur. Tidak akan dimuat.")
    return result


def install(name, source, index=None):
    dest=folder(name)
    dest.parent.mkdir(parents=True,exist_ok=True)
    if dest.exists(): raise ValueError("Pilih nama baru.")
    with tempfile.TemporaryDirectory(dir=dest.parent) as tmp:
        stage=Path(tmp)/'new'
        stage.mkdir()
        def copy(stream,size,ext):
            if not 0<size<=512*1024**2: raise ValueError("Ukuran model tidak valid.")
            with (stage/('voice'+ext)).open('xb') as out:
                shutil.copyfileobj(stream,out,1024**2)
        if source.suffix.lower()=='.zip':
            if source.stat().st_size>1024**3:raise ValueError("ZIP terlalu besar.")
            with zipfile.ZipFile(source) as z:
                entries=bounded_members(z)
                seen=set()
                for f in entries:
                    ext=Path(f.filename).suffix.lower()
                    if ext in ('.pth','.index'):
                        if ext in seen or f.flag_bits&1 or f.compress_type not in (zipfile.ZIP_STORED,zipfile.ZIP_DEFLATED):
                            raise ValueError("Gunakan satu model dan satu index tanpa enkripsi.")
                        seen.add(ext)
                        with z.open(f) as stream: copy(stream,f.file_size,ext)
        else:
            for path,ext in [(source,'.pth'),(index,'.index')]:
                if path is None: continue
                if path.suffix.lower()!=ext: raise ValueError("Ekstensi salah.")
                with path.open('rb') as stream: copy(stream,path.stat().st_size,ext)
        if not (stage/'voice.pth').exists(): raise ValueError("Model PTH tidak ada.")
        report=inspect_checkpoint(stage/'voice.pth')
        report["has_index"]=(stage/'voice.index').is_file()
        (stage/'review.json').write_text(json.dumps(report),encoding='utf8')
        stage.rename(dest)

def options(name,pitch,rate,protect):
    d=folder(name)
    if not (d/'voice.pth').is_file(): raise ValueError("Model RVC belum diimpor.")
    if type(pitch)!=int or not -24<=pitch<=24 or any(type(x) not in (float,int) or not 0<=x<=mx for x,mx in [(rate,1),(protect,.5)]):
        raise ValueError("Parameter RVC tidak valid.")
    idx=d/'voice.index'
    if rate and not idx.is_file(): raise ValueError("Index tidak ada. Atur Index ke 0.")
    return dict(pitch=pitch,index_rate=rate,protect=protect,pth_path=str(d/'voice.pth'),
                index_path=str(idx) if rate else '',volume_envelope=1.,f0_method='rmvpe',
                f0_autotune=False,f0_autotune_strength=0.,proposed_pitch=False,
                proposed_pitch_threshold=155.,export_format='WAV',embedder_model='contentvec')

def engine():
    os.chdir(ENGINE)
    sys.path.insert(0,str(ENGINE))
    from core import run_infer_script
    return run_infer_script

from contextlib import contextmanager

@contextmanager
def reservation():
    ROOT.mkdir(parents=True,exist_ok=True)
    with (ROOT/'engine.lock').open('a+b') as f:
        f.seek(0)
        try:
            if os.name=='nt':
                import msvcrt
                msvcrt.locking(f.fileno(),msvcrt.LK_NBLCK,1)
            else:
                import fcntl
                fcntl.flock(f,fcntl.LOCK_EX|fcntl.LOCK_NB)
        except OSError as e:
            raise ValueError('RVC sedang dipakai. Matikan RVC AI untuk tetap memakai suara neural.') from e
        yield

def convert(wav,data):
    with reservation():
        return _convert(wav,data)

def _convert(wav,data):
    args=options(data.get('model'),data.get('pitch'),data.get('rate'),data.get('protect'))
    require_review(data.get('model'))
    if not PYTHON.is_file(): raise ValueError('Pasang Applio di folder RVC terlebih dahulu.')
    with tempfile.TemporaryDirectory() as tmp:
        src=Path(tmp)/'input.wav'
        dst=Path(tmp)/'output.wav'
        src.write_bytes(wav)
        try:
            subprocess.run([str(PYTHON),'-I',str(Path(__file__).resolve()),'worker'],
                input=json.dumps(dict(args,input_path=str(src),output_path=str(dst))).encode(),
                timeout=120,check=True,cwd=ENGINE,env={**os.environ,'TORCH_FORCE_WEIGHTS_ONLY_LOAD':'1'})
            if not 44<dst.stat().st_size<=16*1024**2: raise ValueError
            raw=dst.read_bytes()
            with wave.open(io.BytesIO(raw)) as f:
                if not 0<f.getnframes()<=60*f.getframerate() or f.getnchannels()>2: raise ValueError
                if len(f.readframes(f.getnframes()))!=f.getnframes()*f.getsampwidth()*f.getnchannels(): raise ValueError
            return raw
        except (ValueError,OSError,EOFError,wave.Error,subprocess.SubprocessError) as exc:
            raise ValueError("Konversi RVC gagal. Periksa terminal Applio atau matikan RVC.") from exc

def validate_route_names(source,target):
    source,target=source.casefold(),target.casefold()
    blocked=r"cable|loopback|stereo[ -]?mix|voicemeeter|virtual|desktop audio|what u hear|wave out|monitor of"
    if re.search(blocked,source) or not re.search(r"mic|mikrofon|headset",source):
        raise ValueError("Pilih mic fisik.")
    cable_a=bool(re.match(r"^cable[- ]a input(?:\b|$)",target))
    physical=not re.search(blocked,target) and re.search(r"headphone|headset|earphone|speaker|realtek|airpods|earbud",target)
    if not (cable_a or physical):
        raise ValueError("Pilih headphone atau CABLE-A yang terpisah.")

def live_metadata(info,expected):
    """Reject anomalous output before allocating a decode/resample buffer."""
    if (type(info.samplerate)!=int or not 8000<=info.samplerate<=96000 or
        info.channels not in (1,2) or
        not 0<info.frames<=2*expected*info.samplerate/48000):
        raise ValueError("Output RVC tidak valid.")

def fresh_block(captured, mode, current, now, block_ms):
    """Never replay a block from an old mode or unbounded latency backlog."""
    return mode==current and 0<=now-captured<=max(1.0,2*block_ms/1000)

def live(a):
    with reservation():
        _live(a)

def _live(a):
    import sounddevice as sd
    import soundfile as sf
    import numpy as np
    from scipy.signal import resample_poly
    import queue,threading
    if a.input==a.output: raise ValueError('Gunakan perangkat terpisah.')
    source=sd.query_devices(a.input,'input')['name'].lower()
    target=sd.query_devices(a.output,'output')['name'].lower()
    validate_route_names(source,target)
    args=options(a.name,a.pitch,a.rate,a.protect)
    require_review(a.name)
    run=engine()
    q=queue.Queue(1)
    dropped=0
    input_overflows=0
    mode=0  # even: RVC; odd: explicit manual original
    def capture(samples,frames,timing,status):
        nonlocal dropped,input_overflows
        if getattr(status,"input_overflow",False):input_overflows+=1
        block_mode=mode
        captured=time.monotonic()
        if q.full():
            try:
                q.get_nowait()
                dropped+=1
            except queue.Empty: pass
        q.put_nowait((samples.copy(),captured,block_mode))
    with tempfile.TemporaryDirectory() as tmp:
        src=Path(tmp)/'mic.wav'
        dst=Path(tmp)/'out.wav'
        def toggle():
            nonlocal mode
            for _ in sys.stdin:
                mode+=1
                print('Original' if mode%2 else 'RVC',flush=True)
        threading.Thread(target=toggle,daemon=True).start()
        print('Enter: original/RVC. Ctrl+C: stop. Gunakan headphone.')
        with sd.InputStream(device=a.input,channels=1,samplerate=48000,blocksize=a.block_ms*48,callback=capture), sd.OutputStream(device=a.output,channels=1,samplerate=48000) as out:
            stale=0
            underflows=0
            inference_count=0
            inference_ms=0.0
            worst_ms=0.0
            last_report=time.monotonic()
            while True:
                now=time.monotonic()
                if now-last_report>=5:
                    average=inference_ms/max(1,inference_count)
                    print(f'RVC health: dropped={dropped}, stale={stale}, input_overflows={input_overflows}, underflows={underflows}, infer_avg_ms={average:.1f}, infer_max_ms={worst_ms:.1f}, infer_realtime_factor={average/a.block_ms:.2f}',flush=True)
                    inference_count=0
                    inference_ms=worst_ms=0.0
                    last_report=now
                try: x,captured,block_mode=q.get(timeout=.3)
                except queue.Empty: continue
                if not fresh_block(captured,block_mode,mode,time.monotonic(),a.block_ms):
                    stale+=1
                    continue
                if not block_mode%2:
                    expected=len(x)
                    try:
                        started=time.monotonic()
                        sf.write(src,x,48000)
                        dst.unlink(missing_ok=True)
                        run(**args,input_path=str(src),output_path=str(dst))
                        if not 44<dst.stat().st_size<=2*1024**2:raise ValueError("Output RVC terlalu besar atau kosong.")
                        live_metadata(sf.info(dst),expected)
                        converted,sr=sf.read(dst,dtype='float32',always_2d=True)
                        if not np.isfinite(converted).all():raise ValueError("Output RVC tidak berhingga.")
                        mono=converted.mean(axis=1)
                        mono=mono if sr==48000 else resample_poly(mono,48000,sr)
                        # Emit one bounded block, even if the converter changes duration.
                        x=np.zeros((expected,1),dtype='float32')
                        count=min(expected,len(mono))
                        x[:count,0]=mono[:count]
                        elapsed=(time.monotonic()-started)*1000
                        inference_count+=1
                        inference_ms+=elapsed
                        worst_ms=max(worst_ms,elapsed)
                    except (OSError,ValueError,RuntimeError) as exc:
                        # A failed voice conversion must never expose the original voice.
                        print("RVC gagal; output dibisukan. Stop dan periksa runtime:",type(exc).__name__,flush=True)
                        raise RuntimeError("Konversi mic dihentikan; tidak ada fallback suara asli.") from exc
                if not fresh_block(captured,block_mode,mode,time.monotonic(),a.block_ms):
                    stale+=1
                    continue
                if out.write(np.ascontiguousarray(np.clip(np.nan_to_num(x),-.95,.95),dtype='float32')):
                    underflows+=1

if __name__=='__main__':
    os.environ['TORCH_FORCE_WEIGHTS_ONLY_LOAD']='1'
    p=argparse.ArgumentParser()
    sub=p.add_subparsers(dest='action',required=True)
    imp=sub.add_parser('import')
    imp.add_argument('name')
    imp.add_argument('source',type=Path)
    imp.add_argument('--index',type=Path)
    imp.add_argument('--trusted',required=True,action='store_true')
    sub.add_parser('worker')
    sub.add_parser('devices')
    mic=sub.add_parser('mic')
    mic.add_argument('name')
    mic.add_argument('--block-ms',type=int,choices=[250,500,1000],default=500)
    for key in ['input','output']: mic.add_argument('--'+key,type=int,required=True)
    mic.add_argument('--pitch',type=int,default=0)
    mic.add_argument('--rate',type=float,default=0)
    mic.add_argument('--protect',type=float,default=.33)
    a=p.parse_args()
    if a.action=='import': install(a.name,a.source,a.index)
    elif a.action=='worker':
        params=json.load(sys.stdin)
        sys.argv=sys.argv[:1]
        engine()(**params)
    elif a.action=='devices':
        import sounddevice
        print(sounddevice.query_devices())
    else:
        sys.argv=sys.argv[:1]
        try: live(a)
        except KeyboardInterrupt: pass
