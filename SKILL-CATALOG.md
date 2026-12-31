# XandMe Skill Catalog

33 entri dari permintaan pengguna. Lima kategori gambar dan tiga sumber audio/aset. Tautan diverifikasi sebatas keberadaan sumber atau README yang dapat diakses; nama REA, Diagram Design dan ECC masih kandidat. Bintang dari gambar tidak digunakan sebagai bukti kualitas.

## Audio & aset

| Sumber | Kegunaan |
|---|---|
| [Openverse](https://openverse.org/) | Cari gambar dan efek suara; verifikasi lisensi. |
| [Real-SFX](https://github.com/Clipwing/skills/tree/main/skills/real-sfx) | Editing efek suara rekaman berizin. |
| [Earshot](https://github.com/Leonxlnx/earshot) | Efek suara CPU lokal. |

## Coding

| Sumber | Kegunaan |
|---|---|
| [Matt Pocock Skills](https://github.com/mattpocock/skills) | Perencanaan dan review. |
| [Superpowers](https://github.com/obra/superpowers) | TDD dan debugging. |
| [Ponytail](https://github.com/DietrichGebert/ponytail) | Perubahan minimal. |
| [GStack](https://github.com/garrytan/gstack) | Review engineering. |
| [BMAD Method](https://github.com/bmad-code-org/BMAD-METHOD) | Tahapan proyek. |
| [GSD Core](https://github.com/open-gsd/gsd-core) | Penerus GSD; spesifikasi dan perencanaan. |

## Visual

| Sumber | Kegunaan |
|---|---|
| [UI UX Pro Max](https://github.com/nextlevelbuilder/ui-ux-pro-max-skill) | Sistem desain. |
| [Taste](https://github.com/Leonxlnx/taste-skill) | Kualitas visual. |
| [Impeccable](https://github.com/pbakaus/impeccable) | Review UI. |
| [Archify](https://github.com/tt-a1i/archify) | Diagram arsitektur. |
| [Understand Anything](https://github.com/KnowifyLab/Understand-Anything) | Peta kode. |
| [Diagram Design](https://github.com/h1r9do/diagram-design-AgentSkill) | Kandidat sesuai nama di gambar. |

## Riset

| Sumber | Kegunaan |
|---|---|
| [REA](https://github.com/devleks/reverse-engineering-agent) | Kandidat untuk analisis kode berizin. |
| [Graphify](https://github.com/graphify-labs/graphify) | Peta dokumen dan kode. |
| [Agent Reach](https://github.com/Panniantong/Agent-Reach) | Riset publik; tanpa akses akun otomatis. |
| [Career Ops](https://github.com/career-ops-hq/career-ops) | Riset karier. |
| [Headroom](https://github.com/headroomlabs-ai/headroom) | Kompresi konteks; uji kualitas dahulu. |
| [Last 30 Days](https://github.com/mvanhorn/last30days-skill) | Riset tren. |

## Konten

| Sumber | Kegunaan |
|---|---|
| [Skills by Anthropic](https://github.com/anthropics/skills) | Word, Excel, PowerPoint dan PDF. |
| [HyperFrames](https://github.com/heygen-com/hyperframes) | Render video HTML. |
| [OpenMontage](https://github.com/OpenMontageInc/OpenMontage) | Produksi video. |
| [PPT Master](https://github.com/hugohe3/ppt-master) | Pembuatan slide. |
| [Humanizer](https://github.com/blader/humanizer) | Penyuntingan gaya tulisan. |
| [Marketing Skills](https://github.com/coreyhaines31/marketingskills) | Copywriting dan SEO. |

## Efisiensi

| Sumber | Kegunaan |
|---|---|
| [ECC](https://github.com/2umbrella/everything-claude-code) | Salinan kandidat; upstream tidak dapat dibaca melalui konektor. |
| [Karpathy Skills](https://github.com/multica-ai/andrej-karpathy-skills) | Pedoman coding pragmatis. |
| [Caveman](https://github.com/JuliusBrussee/caveman) | Jawaban ringkas. |
| [Claude-Mem](https://github.com/thedotmack/claude-mem) | Referensi memori; SQLite Companion dipertahankan. |
| [I Have ADHD](https://github.com/ayghri/i-have-adhd) | Jawaban langsung ke inti. |
| [Agent Skills](https://github.com/agentskills/agentskills) | Spesifikasi format skill. |

## Cara penggunaan

- Openverse tersedia sebagai tautan di Companion dan pencarian gambar pada Voice Studio kedua aplikasi. Tidak ada pengunduhan otomatis, periksa sumber, lisensi dan atribusi sebelum impor cover atau efek suara nonmusik.
- Real-SFX digunakan saat produksi video terpisah dengan pustaka rekaman yang sah. Tidak menjalankan installer atau mixer dari sumber yang belum ditinjau.
- Earshot tersedia sebagai adapter CLI opsional untuk efek suara pendek nonmusik. Gunakan lingkungan terpisah; tidak dimuat oleh DSP atau AI. Versi sumber yang ditinjau: 613c86743cc912c1dbbbf7a8c54ac472184b5b05.
- Daftar `tools/sources.json` Companion mengunci 27 blob untuk pemeriksaan SkillSpector, termasuk 13 entri sebelumnya. File belum dipasang sebagai skill dan hasil pemindaian lengkap belum tersedia. Referensi, dependensi, hook, lisensi dan izin paket penuh perlu diperiksa sebelum instalasi. Jangan memuat semua instruksi ke prompt percakapan.
- Headroom dan Claude-Mem dievaluasi terpisah; database SQLite/Zstandard yang sudah dibuat tidak diganti. Untuk riset dan tooling, jalankan sesuai kebutuhan, tanpa pengambilan data obrolan otomatis.

### Earshot adapter

Setelah meninjau dan memasang versi Earshot yang sama di virtual environment terpisah, jalankan dari root repo Companion. Pada Equalizer, ganti `tools/earshot_sfx.py` dengan `tools/rvc/earshot_sfx.py`. Parameter --earshot adalah path absolut CLI yang sudah diverifikasi. Output WAV dibuat hanya bila belum ada.

```powershell
python tools/earshot_sfx.py --earshot "C:\path\to\earshot.exe" --cue tap --out tap.wav
```

Pilihan cue: tap, switch, error, success. Adapter diperiksa dengan subprocess tiruan dan WAV sintetis; runtime Earshot asli belum diuji. Tidak ada audio yang dibangkitkan otomatis. Untuk Real-SFX gunakan petunjuk proyek resminya dengan aset milik sendiri dan tinjau hasil secara terpisah.
