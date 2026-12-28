# XandMe Equalizer

Aplikasi mikrofon Windows 11 x64 untuk suara di Discord, game, dan OBS. C++20, JUCE, WASAPI shared 44,1/48 kHz dengan DSP 48 kHz. Tidak mengubah level atau driver Realtek. Lihat [hasil validasi](VALIDATION.md) sebelum memasang versi uji.

## Mulai dari sini · 0.8.0 (kandidat cloud, belum rilis stabil)

Untuk bicara pelan, pasang earphone dan pilih **Suara pelan**. Pilih keluaran dengar yang benar, lalu klik **Dengar langsung**. Tombol itu bisa memulai mikrofon dari kondisi mati. Volume monitor 0–100%, awal 20%, disimpan secara lokal dan tidak mengubah penguatan yang dikirim ke kabel. **Mulai audio** dan **Hentikan audio** ada di tengah bawah. Tombol X keluar penuh. Minimalkan menyimpan jendela di taskbar. Halaman **Pengaturan → Umum/Tampilan** menyediakan mode tray, kucing yang bereaksi terhadap suara keluaran, dan bunyi klik opsional khusus monitor.

Delapan belas preset tersedia, termasuk efek kreatif pitch/EQ, Robot, Reverb dan Saturasi (bukan konversi suara AI). Simpan preset pribadi lewat tombol Ekspor atau Ctrl+S; folder default Dokumen / XandMe Presets muncul di daftar preset. File tersebut tidak dihapus uninstaller. **Rekaman** cocok untuk membandingkan suara dengan sedikit pemrosesan. **Suara pelan** menonaktifkan gate, RNNoise dan peredam klik untuk mempertahankan suara pelan, dengan gain +9 dB. **Keyboard renyah** juga menghindari pemotongan keyboard; tidak menjanjikan pemisahan mouse dari keyboard. **Redam gema** melemahkan ekor suara. **Echo ringan** justru menambah pantulan. Tiga pilihan lain adalah Discord, Gaming dan Streaming. Ini titik awal. Bunyi mouse dan keyboard yang tumpang tindih dengan ucapan belum dapat dipisahkan secara selektif.

## Tambahan 0.6.0
- Filter opsional: SpeexDSP, EQ tiga band (klik kanan → Atur tiga band), de-esser, balik polaritas, robot, reverb, saturasi. Tambahkan lewat **+ Filter**. Default tidak berubah karena efek opsional tidak dipasang otomatis pada preset lama. Biasanya gunakan salah satu RNNoise atau Speex, jangan ditumpuk.
- EQ tiga band memakai low-shelf 150 Hz, peaking 1 kHz, high-shelf 6 kHz. Gain utama tetap tersedia.
- Pengaturan native: Umum, Tampilan, Audio, Plugin, Pintasan, Diagnostik. Perubahan bahasa berlaku setelah aplikasi ditutup dan dibuka kembali.
- Ini kandidat pengembangan. Untuk pengujian perangkat fisik, baca VALIDATION.md sebelum pemasangan. Tidak ada driver/APO tambahan, host VST2 mandiri, AI voice conversion atau pemisahan keyboard/mouse otomatis.

## Pemakaian

1. Unduh installer x64 dari [Releases](https://github.com/XandMe-HX/XandMe-Equalizer/releases) untuk pengujian. Periksa SHA-256 yang diterbitkan bersama installer. Build uji tidak ditandatangani Authenticode. Jangan mematikan proteksi Windows.
2. Pilih mikrofon fisik di sebelah kiri. Untuk mengecek lokal, pilih **Tes lokal**. Klik **Mulai audio**. Pilih preset Suara pelan untuk suara kecil. Mulai dengan AGC aplikasi lain dimatikan agar dua pengatur gain tidak saling melawan.
3. Untuk mengirim suara ke aplikasi lain, gunakan [VB-CABLE resmi](https://vb-audio.com/Cable/) yang dipasang sendiri dengan izin administrator. Kedua ujung kabel sebaiknya 48 kHz. Mikrofon 44,1 kHz didukung lewat konversi di aplikasi. Setelah terpasang, klik **Pengaturan → Audio → Segarkan**. Pilih **CABLE Input** untuk keluaran XandMe dan **CABLE Output** sebagai mikrofon Discord atau sumber audio OBS. Jangan pakai CABLE Output sebagai masukan XandMe. Jangan mengaktifkan filter serupa dua kali.
4. Pilih headphone dengan volume rendah. Rekam maksimal sepuluh detik dan bandingkan **A - Asli** dan **B - Hasil**; klik lagi untuk menghentikan atau pilih yang lain untuk beralih. Tes ditampung di RAM, diganti rekaman berikutnya dan hilang saat aplikasi ditutup penuh. Dengar langsung menggunakan keluaran monitor terpisah. Gunakan headphone untuk menghindari umpan balik.
5. Geser titik grafik atau pilih band. Ubah frekuensi (Hz), gain (dB), dan Q. Q lebih tinggi memengaruhi rentang lebih sempit. Garis menunjukkan respons EQ, bidang di belakangnya adalah spektrum sinyal hasil. Gunakan pegangan kiri atau tombol Naik/Turun untuk mengurutkan efek. Filter bawaan yang dihapus bisa ditambahkan lagi. Klik kanan filter untuk duplikat; tersedia tiga slot tambahan dengan state DSP dan nilai utama tersendiri. RNNoise/Speex tidak bisa diduplikasi. Klik kanan → Parameter lanjutan untuk pengaturan rasio, waktu dinamika, echo, atau band EQ pada instans duplikat. Pengaturan duplikat disimpan terpisah sejak schema 5. Letakkan limiter di akhir untuk menjaga batas puncak.
6. **Ctrl+Alt+B** melewati semua efek selama hotkey berhasil didaftarkan. **Ctrl+Z** mengurungkan perubahan host (24 langkah, tidak mencakup perubahan internal di editor VST3). **X** menghentikan audio dan pemindaian, menyimpan sesi, melepas hotkey dan menutup proses. Gunakan **Minimalkan** atau **Pengaturan → Diagnostik → Simpan ke tray** agar audio terus berjalan. Klik kanan ikon tray → Keluar untuk berhenti. Opsi mulai saat login berada di **Pengaturan → Umum** dan tidak menyalakan mikrofon otomatis.
7. Ekspor preset .xmeq ke folder pribadi. Saat sesi dibuka lagi, klik editor plugin yang belum dimuat untuk memindai ulang lokasi lokal yang sebelumnya dipilih. Pilih hasil yang cocok. Preset impor tidak dapat menentukan lokasi DLL atau VST3. Perangkat audio disimpan di sesi lokal, tidak ikut ekspor.

8. Ikon matahari atau bulan mengubah tema terang dan gelap. Tema disimpan bersama sesi, terpisah dari preset suara. Saat dibuka, grafik muncul dalam sekitar 190 ms bila animasi Windows diaktifkan. Daftar perangkat diperbarui sesudah jendela dibuat. Startup tidak menyalakan mikrofon.

## Rekam mikrofon saja

- Biarkan **output utama Windows** pada speaker atau headphone. Jika CABLE Input jadi perangkat utama Windows, keluaran desktop juga akan masuk kabel. Periksa juga rute per aplikasi di mixer volume Windows. XandMe menolak kabel yang terdeteksi sebagai output utama. Mode awal hanya menguji lokal.
- Untuk OBS tanpa audio desktop, nonaktifkan **Desktop Audio** dan **Desktop Audio 2**, sumber tangkap aplikasi, serta audio game atau jendela pada trek rekaman mic. Periksa **Advanced Audio Properties** di OBS. Pakai satu sumber mic, matikan monitoring dan hindari menambah sumber Mic/Aux yang sama dua kali. Gunakan headphone bila suara dari speaker masih masuk secara akustik.
- Di XandMe, daftar input menapis nama yang menunjukkan loopback, Stereo Mix, speaker atau kabel. Nama perangkat yang tidak umum mungkin tidak dikenali. Aplikasi tidak memisahkan suara desktop yang sudah tercampur sebelum tiba di mikrofon.

### Mengambil filter dari OBS

**OBS Studio → Filter asli OBS dan ReaPlugs** menampilkan lokasi XandMe-OBS.lua yang disertakan di folder instalasi. Untuk rantai asli, hentikan audio XandMe agar tidak terjadi pemrosesan ganda. Di OBS buka Tools → Scripts → + dan pilih skrip tersebut. Gunakan sumber Tangkap Input Audio baru tanpa filter. Pilih **Pasang 6 filter + slot VST 2.x**. Di Filter OBS pilih XM 05b, pilih DLL x64 tepercaya lalu tekan **Open Plugin Interface**. Untuk ReaComp, matikan kompresor bawaan dahulu. OBS menangani Gain → RNNoise → Expander → Compressor → EQ tiga band → VST opsional → Limiter. Pengontrol tidak mengubah sumber saat diimpor. Melepas skrip tidak menghapus filter yang telah disimpan OBS. Lepas skrip dari OBS sebelum mencopot aplikasi bila sudah tidak digunakan.

**OBS Studio → Impor setelan dari koleksi OBS** membuka file JSON koleksi adegan lokal dan memberi pilihan sumber input WASAPI yang tidak dibisukan. Periksa ringkasan lalu tekan **Terapkan** untuk mengganti rantai. **Urungkan** mengembalikan konfigurasi sebelumnya. Plugin yang dilepas perlu dipilih ulang untuk menjalankan kodenya. Berkas OBS tidak ditulis kembali.

| Di OBS | Yang dibaca di XandMe |
|---|---|
| Gain | Tahap penguatan tersendiri |
| Noise suppression RNNoise | RNNoise 100% |
| Noise gate | Ambang buka, tahan dan waktu lepas |
| Expander | Ambang dan rasio |
| Compressor | Ambang, rasio, attack, release sesuai rentang aplikasi |
| Limiter | Ambang dan waktu lepas |
| Speex | SpeexDSP 1.2.1 (ambang reduksi dalam dB) |
| Invert polarity | Balik polaritas |
| ReaPlugs VST2, EQ tiga band, duplikat dan filter lain | Dilewati dan disebutkan saat pratinjau |

Pemetaan parameter hanya pendekatan. Suara dapat berbeda, khususnya saat algoritme dan nilai bawaan berbeda. Untuk mempertahankan **ReaEQ, ReaComp dan ReaXcomp** beserta antarmuka aslinya, pakai filter di **OBS → Mixer → Mic/Aux → Filters → VST 2.x → Open Plug-in Interface**. Gunakan mikrofon fisik langsung di OBS bila hanya membutuhkan rantai OBS. Bila memakai XandMe di depannya, gunakan CABLE Output sebagai satu-satunya sumber mic dan lepas efek yang sudah diterapkan dua kali. Filter OBS hanya memengaruhi audio yang diproses OBS.

## Batas teknis

- RNNoise mengurangi derau, terkadang ikut meredam suara pelan. Noise gate memotong sinyal di bawah ambang. Filter 50 Hz hanya menangani satu frekuensi. Peredam klik mendeteksi impuls sempit dan tidak mengenali merek mouse. Pengurangan gema meredam ekor yang lemah, tidak melakukan pembatalan gema berbasis sinyal speaker. Limiter mengukur puncak sampel.
- Gain EQ berlaku setelah penjumlahan respons sepuluh band. AGC bawaan dibatasi 0,25–4 kali dan tidak mengejar derau lemah. Kondisi default AGC mati agar level lebih stabil. Pengaturan compressor tambahan ada di Pengaturan → Audio → Parameter filter lanjutan.
- Hanya VST3 efek x64. Pilih file tunggal atau folder/bundel. Pilih hasil dari menu + VST3. Batas enam instans, 512 lokasi per pemindaian dan satu MiB state per instans. Jendela editor memakai kontrol generik bila plugin tidak punya UI. Pemindaian memakai proses anak dengan batas 15 detik per lokasi. Isolasi ini tidak membatasi hak akses plugin. Sejak 0.7.0, pemrosesan dan editor masing-masing plugin berada dalam worker terpisah. Host memiliki fallback dry dengan delay satu blok 10 ms per slot; plugin dapat menambah latensi dan tetap memiliki hak pengguna. Editor pihak ketiga bisa menggunakan teknologi UI-nya sendiri. Gunakan hanya file dan preset yang dipercaya. Tidak memindai folder otomatis saat startup.
- Aplikasi tidak menyetel level global Windows. Bila slider Windows bergerak sendiri, periksa AGC dan izin aplikasi komunikasi. Audio yang sudah pecah atau hilang di sumber tidak dapat dipulihkan.
- Perangkat terputus dicoba kembali berdasarkan ID endpoint yang disimpan; nama hanya digunakan untuk migrasi sesi lama. Saat memasang ulang dengan nama berbeda, pilih ulang perangkat. Perubahan perangkat dan penyimpanan state plugin dapat menghentikan sesi sebentar.
- Uninstaller menutup proses, menghapus program, pengaturan di AppData Roaming, shortcut dan entri startup milik aplikasi. Tidak memasang layanan, scheduled task, cache permanen atau pencatat audio. VB-CABLE tidak dihapus. File ekspor dan plugin eksternal tetap milik pengguna.

## Build

Windows x64, PowerShell 7, CMake 3.24+, MSVC dengan Desktop development with C++ dan Windows SDK, NSIS 3. Akses HTTPS diperlukan untuk mengambil dependensi pertama kali. Tidak ada WDK. Alur CI dan proses lokal memakai skrip yang sama. Pengujian uninstall hanya dijalankan pada runner Windows sekali pakai.

```powershell
pwsh -File .\scripts\build.ps1
```

Pengujian DSP dapat berjalan tanpa JUCE dan perangkat audio.

```powershell
cmake -S . -B build-core -A x64 -DXM_DESKTOP=OFF
cmake --build build-core --config Release --target core_tests
ctest --test-dir build-core -C Release --output-on-failure
.\build-core\Release\core_tests.exe --pace
```

Mode pace menjalankan sinyal sintetis selama 30 menit pada jam nyata. Mode soak memproses durasi audio yang sama secepat mungkin. Keduanya tidak membutuhkan mikrofon. Saat membangun pada Windows x64, Xiph memilih kernel C, SSE4.1 atau AVX2 menurut CPU. Gunakan opsi CMake XM_SIMD=OFF saat membandingkan dengan versi C.

Lihat [rencana](PLAN.md), [sumber dan lisensi](REFERENCES.md), serta [catatan keamanan](SECURITY.md).

## Menguji tanpa mengubah sesi

Dari folder yang berisi aplikasi, PowerShell 7 bisa membuka jendela pengukuran. Pilih satu perintah. Ganti nama folder hasil setiap kali mengulang agar bukti lama tidak tertimpa. Tutup jendela untuk membatalkan. Mode Realtek membutuhkan izin mikrofon desktop yang sudah aktif di Windows. Tidak ada tes yang otomatis mengubah izin, memutar suara ke speaker atau mengunggah audio.

```powershell
& '.\XandMe Equalizer.exe' --check "$PWD\hasil-grafik"
& '.\XandMe Equalizer.exe' --measure-synthetic "$PWD\hasil-simulasi" 60
& '.\XandMe Equalizer.exe' --measure-realtek "$PWD\hasil-realtek" 1800
```

- Mode check membuat dua belas PNG workspace dan dua belas PNG settings dalam dua tema dari komponen JUCE. Pengukuran korelasi membandingkan input sintetis dengan output internal pada 48 kHz, sesudah pemanasan. Tes kedua mensimulasikan callback 448 sampel pada 44,1 kHz dengan dua konversi laju sampel dan seluruh efek. Tidak mengukur waktu tunggu perangkat input, output maupun aplikasi tujuan.
- Mode measure berjalan 10–1800 detik dengan semua tahap bawaan aktif, preset Streaming dan tanpa VST3. Jendela memperbarui spektrum dan meter. Mode sintetis meniru irama masukan lewat timer UI. Mode Realtek memakai callback WASAPI mikrofon dan tidak mengirim hasil ke VB-CABLE. Tes ini menulis ulang measurement.txt yang hanya berisi statistik. CPU dihitung dari waktu proses dibagi waktu nyata dan jumlah prosesor logis. RAM adalah working set tertinggi yang tersampel, dalam MB desimal.
- Nilai late menghitung blok 480 sampel yang butuh setidaknya 10 ms sejak mulai diproses. Nilai periods_over_30ms menghitung jarak callback melebihi 30 ms. Nilai xruns menghitung peringatan diskontinuitas dari driver input JUCE, nilai -1 berarti data tidak tersedia. Satu nilai tidak dapat menggantikan yang lain. Periksa durasi akhir, jumlah blok, nilai latensi input, ketersediaan XRun serta kondisi perangkat. Kode keluar 0 saja tidak membuktikan pengujian mencapai durasi yang diminta atau bebas putus.
- Untuk pengujian jalur akhir, ukur beda waktu sinyal antara input dan sisi penerima CABLE Output pada jam yang sama. Bandingkan dengan bypass dan ukur lagi dengan semua efek. Cek putus selama 30 menit lewat jalur tujuan, termasuk sinkronisasi jam perangkat. Periksa ulang setelah mencabut dan memasang mikrofon eksternal. Catat model perangkat, format audio, filter, versi aplikasi dan ukuran buffer.

## Catatan pengukuran 30 menit

Untuk mengumpulkan deret statistik dan menghindari laporan berhasil ketika sesi berhenti lebih awal, jalankan dari folder proyek berikut dengan PowerShell 7. Gunakan hanya satu sesi. Tutup jendela untuk membatalkan. Pilih folder keluaran baru setiap kali mengukur.

```powershell
.\verification\Measure.ps1 -Application '.\dist\XandMe Equalizer.exe' -Source realtek -OutputFolder '.\out\Realtek-01' -Seconds 1800
```

Berkas samples.csv menyimpan angka dari setiap pembaruan yang sempat terbaca. Berkas summary.json membedakan durasi lengkap, target CPU/RAM, dan penghitung gangguan. Pengujian ini tidak mengukur pengiriman lewat kabel, keluaran aplikasi penerima, atau kualitas suara secara subjektif. Jangan bagikan koleksi OBS atau preset plugin yang mengandung data pribadi.

## Candidate 0.7.0
Tersedia preset Robot, Reverb dan Saturasi; semuanya efek DSP kreatif, bukan AI voice conversion. RVC Realtime tersedia sebagai opsi panduan plugin VST3 eksternal, tidak termasuk installer dan belum diuji. Untuk hasil keyboard natural dan bernyanyi, filter reduksi agresif tidak dinyalakan pada preset terkait. Jangan naikkan volume hingga menimbulkan feedback.

## Candidate 0.8.0
Kandidat di branch revision/0.8.0 memperbaiki pengakuan blok VST3 yang berhasil, fallback dry ketika worker sibuk, penempatan plugin sebelum limiter saat memilih preset bawaan, recall VST3 lokal secara eksplisit dan A/B stop/switch. Diagnostik menampilkan latensi yang dilaporkan plugin terpisah dari estimasi pipeline. Pengaturan Plugin menyediakan pemilih VST3 untuk RVC yang telah dipasang pengguna; tidak memasang model. Mode Premium memakai fade saat berpindah tab. Tidak ada perubahan driver atau penulisan ulang DSP. Lihat VALIDATION.md untuk status kandidat dan batas tes.

## 0.9.0 — Direct Mic (experimental, no cable required in target architecture)
The new **Jalur audio → Direct Mic (APO uji)** connects to a separately provisioned XandMe APO clean/processed ring. Without the APO it refuses to send audio; use Tes lokal or optional VB-CABLE in that case. No third-party driver, registry change, elevated helper, or real microphone endpoint attachment is installed by this candidate. Actual APO code is based on pinned GPL-3.0 Onion Board (see third_party/onion-board and tools/prepare_directmic.py); the isolated lab artifact must not be registered on a physical PC. Real production deployment requires a separately reviewed signed package and administrator consent. The host's previous DSP and plugin chain remain unchanged.

### Read-only preflight and official RVC compatibility
The scripts/audio-preflight.ps1 inventory does not modify endpoints or activate recording; it also does not prove APO compatibility. Keep device identifiers local. The official RVC VST3 can be selected through Settings > Plugins. The CI compatibility test builds the pinned upstream VST3 and checks scan/editor/state/worker fallback only. Install an authorized compatible runtime/model separately; no third-party plugin/model is bundled.

### Update and release boundary
The installer stages its own program files and closes the previous app before promotion. Ordinary promotion failure restores the preceding program directory; a leftover stage/previous directory after an interrupted transaction is retained, not silently deleted. Unknown program files cause an update refusal. User presets and external plugins are not overwritten. Candidate archives carry release-readiness.json; see packaging/PRODUCTION-APO.md for the signed physical APO gate.
