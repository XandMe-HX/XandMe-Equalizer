"""XandMe Voice Studio, shared desktop library."""
import os, sys, json, hashlib, tempfile, zipfile, re, webbrowser, subprocess, threading, queue
from pathlib import Path
from urllib.parse import quote, unquote
import xme_rvc as r

def digest(stream):
    return hashlib.file_digest(stream,'sha256').hexdigest()

def meta(key):
    p=r.folder(key)/'profile.json'
    result=json.loads(p.read_text('utf8')) if p.exists() else dict(name=key,pitch=0,rate=0,protect=33)
    report=p.with_name('review.json')
    try:
        result['review']=json.loads(report.read_text('utf8')) if report.exists() else {'status':'unknown'}
    except (OSError,ValueError):result['review']={'status':'unknown'}
    return result

def save(key,data):
    if not data['name'].strip() or len(data['name'])>80: raise ValueError('Nama 1–80 karakter')
    r.options(key,data['pitch'],data['rate']/100,data['protect']/100)
    with tempfile.NamedTemporaryFile(dir=r.folder(key),delete=False,mode='w',encoding='utf8') as f:
        json.dump(data,f)
    os.replace(f.name,r.folder(key)/'profile.json')

def cover(key,src):
    from PIL import Image,ImageOps
    with Image.open(src,formats=['PNG','JPEG','WEBP']) as im:
        if im.width*im.height>16000000: raise ValueError('Foto terlalu besar')
        thumb=ImageOps.fit(im.convert('RGB'),(280,280))
        with tempfile.NamedTemporaryFile(dir=r.folder(key),delete=False) as f: thumb.save(f,'PNG')
        os.replace(f.name,r.folder(key)/'cover.png')

def identify(name):
    s=unquote(name).lower()
    if s.strip()=='squidindo':return 'Squidward Tentacles — Indonesian'
    for term,label in [('rice shower','Rice Shower (Uma Musume)'),('shylily','Shylily'),('tannhauser','Matikanetannhauser'),('zetatest','Vestia Zeta (?)'),('yandereasmr','YandereASMR')]:
        if term in s:return label
    return re.sub(r'[_-]+',' ',unquote(name)).strip()[:80] or 'Unknown'

def ingest(p,index=None):
    if p.stat().st_size>1024**3: raise ValueError('Maksimum 1 GiB')
    if p.suffix.lower()=='.zip':
        with zipfile.ZipFile(p) as z:
            files=r.bounded_members(z)
            weights=[f for f in files if f.filename.lower().endswith('.pth')]
            if len(files)>128 or len(weights)!=1 or sum(f.file_size for f in files)>1024**3 or any(f.flag_bits&1 or '..' in Path(f.filename.replace(chr(92),'/')).parts for f in files):
                raise ValueError('Periksa isi ZIP. Gunakan satu PTH per arsip.')
            with z.open(weights[0]) as src: key='v'+digest(src)[:40]
    else:
        if p.suffix.lower()!='.pth': raise ValueError('Pilih ZIP atau PTH')
        with p.open('rb') as src:key='v'+digest(src)[:40]
    if r.folder(key).exists():return key,'Duplikat, model lama dipertahankan'
    r.install(key,p,index)
    save(key,dict(name=identify(p.stem),pitch=0,rate=0,protect=33))
    if p.suffix.lower()=='.zip':
        with zipfile.ZipFile(p) as z:
            for f in files:
                if f.filename.lower().endswith(('.png','.jpg','.jpeg','.webp')) and f.file_size<=8000000:
                    try:
                        with z.open(f) as src: cover(key,src)
                        break
                    except Exception:continue
    report=r.review_model(key)
    return key,('Struktur PTH lolos, belum diuji suara' if report['status']=='candidate' else 'Checkpoint dikarantina: tidak dapat diaktifkan')

def process_drop(paths,target,emit):
    """Shared handler for actual GUI drops and deterministic headless tests."""
    paths=list(map(Path,paths))
    if len(paths)>64:
        emit("Gagal: maksimum 64 file per drop.")
        return
    idx=[p for p in paths if p.suffix.lower()=='.index']
    weights=[p for p in paths if p.suffix.lower()=='.pth']
    for p in paths:
        try:
            if p in idx:
                if not weights:raise ValueError('Seret INDEX bersama PTH')
                continue
            if p.suffix.lower() in ('.jpg','.jpeg','.png','.webp'):
                if not target:raise ValueError('Pilih model dulu')
                cover(target,p);emit('Cover disimpan');continue
            pair=None
            if p in weights and idx:
                matches=[f for f in idx if p.stem.casefold() in f.stem.casefold()]
                if len(idx)==len(weights)==1:pair=idx[0]
                elif len(matches)==1:pair=matches[0]
                else:raise ValueError('Pasangan INDEX ambigu')
            k,msg=ingest(p,pair);emit(meta(k)['name']+' • '+msg)
        except Exception as e:emit('Gagal '+p.name+' • '+str(e))

def main():
    import tkinter as tk
    from tkinter import filedialog,messagebox
    from tkinterdnd2 import TkinterDnD,DND_FILES
    root=TkinterDnD.Tk()
    root.title('XandMe • Voice Studio')
    root.configure(bg='#121316')
    root.geometry('790x600')
    root.option_add('*Font','{Segoe UI} 10')
    def label(parent,s):
        w=tk.Label(parent,text=s,bg='#121316',fg='#e4e6eb')
        w.pack(pady=4)
        return w
    def button(parent,s,fn):
        b=tk.Button(parent,text=s,command=fn,bg='#303238',fg='white',relief='flat',padx=10,pady=5)
        b.pack(side='left',padx=3)
    def row(parent):
        f=tk.Frame(parent,bg='#121316');f.pack(pady=5);return f
    label(root,'XandMe   /   Voice Studio').configure(font=('Segoe UI',16,'bold'))
    status=label(root,'Tarik ZIP, PTH dan INDEX ke sini  •  Foto PNG, JPG atau WebP')
    frame=row(root)
    left=tk.Frame(frame,bg='#121316');left.pack(side='left',padx=15)
    right=tk.Frame(frame,bg='#121316');right.pack(side='left',padx=15)
    search=tk.StringVar()
    tk.Entry(left,textvariable=search,width=32).pack()
    box=tk.Listbox(left,width=32,height=17,bg='#202226',fg='white',selectbackground='#50545c',exportselection=False,relief='flat')
    box.pack(pady=6)
    picture=label(right,'Belum ada cover')
    name=tk.StringVar()
    tk.Entry(right,textvariable=name,width=36).pack()
    sliders=[]
    for title,lo,hi in [('Pitch',-24,24),('Index %',0,100),('Protect %',0,50)]:
        w=tk.Scale(right,label=title,from_=lo,to=hi,orient='horizontal',length=300,bg='#121316',fg='white',highlightthickness=0,troughcolor='#464850')
        w.pack();sliders.append(w)
    keys=[];current=None;proc=None
    def select(event=None):
        nonlocal current
        if not box.curselection():return
        current=keys[box.curselection()[0]]
        m=meta(current);name.set(m['name'])
        for w,k in zip(sliders,['pitch','rate','protect']):w.set(m[k])
        path=r.folder(current)/'cover.png'
        picture.img=tk.PhotoImage(file=str(path)).subsample(2) if path.exists() else None
        picture.configure(image=picture.img or '',text='Belum ada cover' if not picture.img else '')
        review=r.review_model(current)
        status.configure(text=f"{review['version'] or 'Unknown'} • {review['sample_rate'] or '?'} • "+('Struktur PTH lolos, belum diuji suara' if review['status']=='candidate' else 'Checkpoint dikarantina'))
    def refresh(*args):
        nonlocal current
        old=current;current=None
        box.delete(0,'end');keys.clear()
        for k in r.models():
            title=meta(k)['name']
            if search.get().casefold() in title.casefold():keys.append(k);box.insert('end',title)
        if keys:box.selection_set(keys.index(old) if old in keys else 0);select()
        else:name.set('');picture.configure(image='',text='Belum ada model')
    delay=None
    def schedule_search(*args):
        nonlocal delay
        if delay:root.after_cancel(delay)
        delay=root.after(300,refresh)
    search.trace_add('write',schedule_search);box.bind('<<ListboxSelect>>',select)
    q=queue.Queue(256)
    slots=threading.BoundedSemaphore(1)
    def add(paths):
        if not paths:return
        paths=list(map(Path,paths));target=current
        def work():
            process_drop(paths,target,q.put)
        status.configure(text='Memeriksa file…')
        if not slots.acquire(False):
            status.configure(text='Impor sedang aktif. Tunggu lalu coba lagi.');return
        def guarded():
            try:work()
            finally:slots.release()
        threading.Thread(target=guarded,daemon=True).start()
    def poll():
        batch=[]
        for _ in range(64):
            try:batch.append(q.get_nowait())
            except queue.Empty:break
        if batch:
            status.configure(text=batch[-1]);refresh()
            errors=[m for m in batch if m.startswith('Gagal')]
            if errors:messagebox.showerror('Import',chr(10).join(errors[:5]))
        root.after(250,poll)
    root.drop_target_register(DND_FILES)
    root.dnd_bind('<<Drop>>',lambda e:add(root.tk.splitlist(e.data)))
    def edit():
        if not current:return False
        try:save(current,dict(name=name.get().strip(),**dict(zip(['pitch','rate','protect'],[w.get() for w in sliders]))))
        except Exception as e:messagebox.showerror('Model',str(e));return False
        refresh();status.configure(text='Tersimpan');return True
    button(left,'Impor',lambda:add(filedialog.askopenfilenames()))
    button(left,'Refresh',refresh)
    bar=row(right)
    button(bar,'Simpan',edit)
    button(bar,'Foto',lambda:add(filedialog.askopenfilenames(filetypes=[('Cover','*.jpg *.jpeg *.png *.webp')])))
    def search_cover():
        if current and messagebox.askyesno('Openverse', 'Buka pencarian cover eksternal? Nama karakter akan dikirim ke Openverse. Periksa lisensi dan atribusi sebelum impor.'):
            webbrowser.open('https://openverse.org/search/image?q='+quote(name.get().strip(), safe=''))
    button(bar,'Openverse ↗',search_cover)
    bar=row(root)
    def launch(mode):
        nonlocal proc
        if not r.PYTHON.exists():return messagebox.showerror('Applio','Runtime belum terpasang. Lihat RVC.md.')
        cmd=[str(r.PYTHON),'-I',str(Path(r.__file__).resolve()),mode]
        if mode=='mic':
            if proc and proc.poll() is None:return
            if not edit() or not messagebox.askyesno('RVC','Hanya jalankan model tepercaya dan berizin. Gunakan headphone. Lanjut?'):return
            m=meta(current)
            try:r.require_review(current)
            except ValueError as e:return messagebox.showerror('Checkpoint',str(e))
            if not inp.get().isdigit() or not out.get().isdigit() or int(inp.get())==int(out.get()):return messagebox.showerror('Audio','Isi dua ID perangkat berbeda.')
            cmd.extend([current,'--input',inp.get(),'--output',out.get(),'--pitch',str(m['pitch']),'--rate',str(m['rate']/100),'--protect',str(m['protect']/100)])
            proc=subprocess.Popen(cmd,env={**os.environ,'CUDA_VISIBLE_DEVICES':'-1' if cpu.get() else os.environ.get('CUDA_VISIBLE_DEVICES','0')})
        else:messagebox.showinfo('Perangkat',subprocess.check_output(cmd,text=True,errors='replace'))
    button(bar,'Daftar perangkat',lambda:launch('devices'))
    for title in ['Input ID','Output ID']:
        tk.Label(bar,text=title).pack(side='left')
        w=tk.Entry(bar,width=4);w.pack(side='left')
        if title.startswith('In'):inp=w
        else:out=w
    cpu=tk.BooleanVar()
    tk.Checkbutton(bar,text='CPU saja',variable=cpu).pack(side='left')
    button(bar,'Mulai mic',lambda:launch('mic'))
    def stop():
        if proc and proc.poll() is None:proc.terminate()
    button(bar,'Stop',stop)
    root.protocol('WM_DELETE_WINDOW',lambda:(stop(),root.destroy()))
    refresh();poll();root.mainloop()
if __name__=='__main__':main()
