# XandMe EQ 0.11.0 (Preview)

Bagian dari XandMe Suite, dengan desain XandMe Liquid Aurora. Binary `XandMe Equalizer.exe`, AppId, folder instalasi, dan repository tetap memakai identitas teknis lama agar integrasi serta pembaruan kompatibel.

Aplikasi mikrofon Windows 11 x64 untuk suara di Discord, game, dan OBS. C++20, JUCE, WASAPI shared 44,1/48 kHz dengan DSP 48 kHz. Tidak mengubah level atau driver Realtek. Lihat [hasil validasi](VALIDATION.md) sebelum memasang versi uji.

## Mulai dari sini · 0.3.1

Untuk bicara pelan, pasang earphone dan pilih **Suara pelan**. Pilih keluaran dengar yang benar, lalu klik **Dengar langsung**. Tombol itu bisa memulai mikrofon dari kondisi mati. Volume monitor mulai dari 20% dan tidak mengubah penguatan yang dikirim ke kabel. **Mulai audio** dan **Hentikan audio** ada di tengah bawah. Tombol X keluar penuh. Minimalkan menyimpan jendela di taskbar. Menu **Lanjutan** menyediakan mode tray, kucing yang bereaksi terhadap suara keluaran, dan bunyi klik opsional khusus monitor.

Delapan preset tersedia. **Rekaman** cocok untuk membandingkan suara dengan sedikit pemrosesan. **Suara pelan** menonaktifkan gate, memakai campuran RNNoise 15% dan penguatan +9 dB. **Keyboard renyah** memakai campuran 12% serta peredam impuls. **Redam gema** melemahkan ekor suara. **Echo ringan** justru menambah pantulan. Tiga pilihan lain adalah Discord, Gaming dan Streaming. Ini titik awal. Bunyi mouse dan keyboard yang tumpang tindih dengan ucapan belum dapat dipisahkan secara selektif.

## Pemakaian

1. Unduh installer x64 dari [Releases privat](https://github.com/XandMe-HX/XandMe-Equalizer/releases) untuk pengujian. Periksa SHA-256 yang diterbitkan bersama installer. Build uji tidak ditandatangani Authenticode. Jangan mematikan proteksi Windows.
2. Pilih mikrofon fisik di sebelah kiri. Untuk mengecek lokal, pilih **Tes lokal**. Klik **Mulai audio**. Pilih preset Suara pelan untuk suara kecil. Mulai dengan AGC aplikasi lain dimatikan agar dua pengatur gain tidak saling melawan.
3. Untuk mengirim suara ke aplikasi lain, gunakan [VB-CABLE resmi](https://vb-audio.com/Cable/) yang dipasang sendiri dengan izin administrator. Kedua ujung kabel sebaiknya 48 kHz. Mikrofon 44,1 kHz didukung lewat konversi di aplikasi. Setelah terpasang, klik **Lanjutan → Segarkan perangkat**. Pilih **CABLE Input** untuk keluaran XandMe dan **CABLE Output** sebagai mikrofon Discord atau sumber audio OBS. Jangan pakai CABLE Output sebagai masukan XandMe. Jangan mengaktifkan filter serupa dua kali.
4. Pilih headphone dengan volume rendah. Rekam maksimal sepuluh detik dan bandingkan **A - Asli** dan **B - Hasil**. Tes ditampung di RAM, diganti rekaman berikutnya dan hilang saat aplikasi ditutup penuh. Dengar langsung menggunakan keluaran monitor terpisah. Gunakan headphone untuk menghindari umpan balik.
5. Geser titik grafik atau pilih band. Ubah frekuensi (Hz), gain (dB), dan Q. Q lebih tinggi memengaruhi rentang lebih sempit. Garis menunjukkan respons EQ, bidang di belakangnya adalah spektrum sinyal hasil. Gunakan pegangan kiri atau tombol Naik/Turun untuk mengurutkan efek. Filter bawaan yang dihapus bisa ditambahkan lagi. Satu instans untuk setiap jenis bawaan. Letakkan limiter di akhir untuk menjaga batas puncak.
6. **Ctrl+Alt+B** melewati semua efek selama hotkey berhasil didaftarkan. **Ctrl+Z** mengurungkan perubahan host (24 langkah, tidak mencakup perubahan internal di editor VST3). **X** menghentikan audio dan pemindaian, menyimpan sesi, melepas hotkey dan menutup proses. Gunakan **Minimalkan** atau **Lanjutan → Simpan ke tray** agar audio terus berjalan. Klik kanan ikon tray → Keluar untuk berhenti. Opsi mulai saat login berada di **Lanjutan** dan tidak menyalakan mikrofon otomatis.
7. Ekspor preset .xmeq ke folder pribadi. Saat sesi dibuka lagi, pilih ulang plugin tepercaya yang cocok bila diminta. Perangkat audio disimpan di sesi lokal, tidak ikut ekspor.

8. Ikon matahari atau bulan mengubah tema terang dan gelap. Tema disimpan bersama sesi, terpisah dari preset suara. Saat dibuka, grafik muncul dalam sekitar 190 ms bila animasi Windows diaktifkan. Daftar perangkat diperbarui sesudah jendela dibuat. Startup tidak menyalakan mikrofon.

## Rekam mikrofon saja

- Biarkan **output utama Windows** pada speaker atau headphone. Jika CABLE Input jadi perangkat utama Windows, keluaran desktop juga akan masuk kabel. Periksa juga rute per aplikasi di mixer volume Windows. XandMe menolak kabel yang terdeteksi sebagai output utama. Mode awal hanya menguji lokal.
- Untuk OBS tanpa audio desktop, nonaktifkan **Desktop Audio** dan **Desktop Audio 2**, sumber tangkap aplikasi, serta audio game atau jendela pada trek rekaman mic. Periksa **Advanced Audio Properties** di OBS. Pakai satu sumber mic, matikan monitoring dan hindari menambah sumber Mic/Aux yang sama dua kali. Gunakan headphone bila suara dari speaker masih masuk secara akustik.
- Di XandMe, daftar input menapis nama yang menunjukkan loopback, Stereo Mix, speaker atau kabel. Nama perangkat yang tidak umum mungkin tidak dikenali. Aplikasi tidak memisahkan suara desktop yang sudah tercampur sebelum tiba di mikrofon.

### Mengambil filter dari OBS

**OBS Studio → Filter asli OBS dan ReaPlugs** menampilkan lokasi XandMe-OBS.lua yang disertakan di folder instalasi. Untuk rantai asli, hentikan audio XandMe agar tidak terjadi pemrosesan ganda. Di OBS buka Tools → Scripts → + dan pilih skrip tersebut. Gunakan sumber Tangkap Input Audio baru tanpa filter. Pilih **Pasang 6 filter + slot VST 2.x**. Di Filter OBS pilih XM 05b, pilih DLL x64 tepercaya lalu tekan **Open Plugin Interface**. Untuk ReaComp, matikan kompresor bawaan dahulu. OBS menangani Gain → RNNoise → Expander → Compressor → EQ tiga band → VST opsional → Limiter. Pengontrol tidak mengubah sumber saat diimpor. Melepas skrip tidak menghapus filter yang telah disimpan OBS. Lepas skrip dari OBS sebelum mencopot aplikasi bila sudah tidak digunakan.

**OBS Studio → Impor setelan dari koleksi OBS** membuka file JSON koleksi adegan lokal dan memilih sumber input WASAPI pertama yang tidak dibisukan. Periksa ringkasan lalu tekan **Terapkan** untuk mengganti rantai. **Urungkan** mengembalikan konfigurasi sebelumnya. Plugin yang dilepas perlu dipilih ulang untuk menjalankan kodenya. Berkas OBS tidak ditulis kembali.

| Di OBS | Yang dibaca di XandMe |
|---|---|
| Gain | Tahap penguatan tersendiri |
| Noise suppression RNNoise | RNNoise 100% |
| Noise gate | Ambang buka, tahan dan waktu lepas |
| Expander | Ambang dan rasio |
| Compressor | Ambang, rasio, attack, release sesuai rentang aplikasi |
| Limiter | Ambang dan waktu lepas |
| ReaPlugs VST2, EQ tiga band, Speex, duplikat dan filter lain | Dilewati dan disebutkan saat pratinjau |

Pemetaan parameter hanya pendekatan. Suara dapat berbeda, khususnya saat algoritme dan nilai bawaan berbeda. Untuk mempertahankan **ReaEQ, ReaComp dan ReaXcomp** beserta antarmuka aslinya, pakai filter di **OBS → Mixer → Mic/Aux → Filters → VST 2.x → Open Plug-in Interface**. Gunakan mikrofon fisik langsung di OBS bila hanya membutuhkan rantai OBS. Bila memakai XandMe di depannya, gunakan CABLE Output sebagai satu-satunya sumber mic dan lepas efek yang sudah diterapkan dua kali. Filter OBS hanya memengaruhi audio yang diproses OBS.

## Fokus vokal dekat dan Voice Changer

Pilih preset **Fokus vokal dekat** untuk memulai dengan RNNoise 45%, pemulihan vokal maksimal +4 dB, noise gate buka −48 dB / tutup −54 dB, kompresor moderat, gain +12 dB, dan limiter −2 dB. Filter echo, notch dan peredam impuls yang agresif tidak aktif. Preset lama tidak berubah sampai pengguna memilih preset. Urungkan mengembalikan konfigurasi sebelumnya.

Di baris RNNoise, **Atur** mengatur campuran 0–100% dan pemulihan vokal 0–6 dB. Pemulihan hanya mengejar perbedaan level antara sinyal campuran dan jalur kering yang diselaraskan saat probabilitas ucapan tinggi, dengan gain terbatas. Tidak menormalkan sinyal sunyi. Penguatan tambahan biasa tersedia sampai +24 dB; limiter sebaiknya tetap menjadi filter terakhir.

Tombol **Voice Changer** membuka studio pitch lokal dengan pilihan Asli, Hangat, Dalam, Cerah dan Tinggi, slider ±12 semitone serta sakelar aktif. Kartu adalah ilustrasi, bukan waveform pengukuran. Tidak mengklaim konversi identitas suara RVC. Gunakan monitor headphone untuk membandingkan.

Mikrofon mono tidak dapat membedakan arah suara hanya berdasarkan amplitudo. Noise gate menutup sinyal di bawah ambang ketika tidak berbicara; speaker keras yang masuk secara akustik bersamaan dengan ucapan tidak selalu dapat dipisahkan. Gunakan mic lebih dekat dan arahkan sisi penolakan mikrofon jika perangkatnya mendukung pola directional.

## Batas teknis

- RNNoise mengurangi derau, terkadang ikut meredam suara pelan. Noise gate memotong sinyal di bawah ambang. Filter 50 Hz hanya menangani satu frekuensi. Peredam klik mendeteksi impuls sempit dan tidak mengenali merek mouse. Pengurangan gema meredam ekor yang lemah, tidak melakukan pembatalan gema berbasis sinyal speaker. Limiter mengukur puncak sampel.
- Gain EQ berlaku setelah penjumlahan respons sepuluh band. AGC bawaan dibatasi 0,25–4 kali dan tidak mengejar derau lemah. Kondisi default AGC mati agar level lebih stabil. Pengaturan compressor tambahan ada di Lanjutan.
- Hanya VST3 efek x64. Pilih file tunggal atau folder/bundel. Pilih hasil dari menu + VST3. Batas enam instans, 512 lokasi per pemindaian dan satu MiB state per instans. Jendela editor memakai kontrol generik bila plugin tidak punya UI. Pemindaian memakai proses anak dengan batas 15 detik per lokasi. Isolasi ini tidak membatasi hak akses plugin. Setelah dimuat, plugin dapat mengganggu aliran suara atau menutup aplikasi. Gunakan hanya file dan preset yang dipercaya. Tidak memindai folder otomatis saat startup.
- Aplikasi tidak menyetel level global Windows. Bila slider Windows bergerak sendiri, periksa AGC dan izin aplikasi komunikasi. Audio yang sudah pecah atau hilang di sumber tidak dapat dipulihkan.
- Perangkat terputus dicoba kembali berdasarkan nama yang dipilih. Saat memasang ulang dengan nama berbeda, pilih ulang perangkat. Perubahan perangkat dan penyimpanan state plugin dapat menghentikan sesi sebentar.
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

- Mode check membuat dua belas PNG dalam dua tema dari komponen JUCE. Pengukuran korelasi membandingkan input sintetis dengan output internal pada 48 kHz, sesudah pemanasan. Tes kedua mensimulasikan callback 448 sampel pada 44,1 kHz dengan dua konversi laju sampel dan seluruh efek. Tidak mengukur waktu tunggu perangkat input, output maupun aplikasi tujuan.
- Mode measure berjalan 10–1800 detik dengan ketiga belas efek aktif, preset Streaming dan tanpa VST3. Jendela memperbarui spektrum dan meter. Mode sintetis meniru irama masukan lewat timer UI. Mode Realtek memakai callback WASAPI mikrofon dan tidak mengirim hasil ke VB-CABLE. Tes ini menulis ulang measurement.txt yang hanya berisi statistik. CPU dihitung dari waktu proses dibagi waktu nyata dan jumlah prosesor logis. RAM adalah working set tertinggi yang tersampel, dalam MB desimal.
- Nilai late menghitung blok 480 sampel yang butuh setidaknya 10 ms sejak mulai diproses. Nilai periods_over_30ms menghitung jarak callback melebihi 30 ms. Nilai xruns menghitung peringatan diskontinuitas dari driver input JUCE, nilai -1 berarti data tidak tersedia. Satu nilai tidak dapat menggantikan yang lain. Periksa durasi akhir, jumlah blok, nilai latensi input, ketersediaan XRun serta kondisi perangkat. Kode keluar 0 saja tidak membuktikan pengujian mencapai durasi yang diminta atau bebas putus.
- Untuk pengujian jalur akhir, ukur beda waktu sinyal antara input dan sisi penerima CABLE Output pada jam yang sama. Bandingkan dengan bypass dan ukur lagi dengan semua efek. Cek putus selama 30 menit lewat jalur tujuan, termasuk sinkronisasi jam perangkat. Periksa ulang setelah mencabut dan memasang mikrofon eksternal. Catat model perangkat, format audio, filter, versi aplikasi dan ukuran buffer.

## Catatan pengukuran 30 menit

Untuk mengumpulkan deret statistik dan menghindari laporan berhasil ketika sesi berhenti lebih awal, jalankan dari folder proyek berikut dengan PowerShell 7. Gunakan hanya satu sesi. Tutup jendela untuk membatalkan. Pilih folder keluaran baru setiap kali mengukur.

```powershell
.\verification\Measure.ps1 -Application '.\dist\XandMe Equalizer.exe' -Source realtek -OutputFolder '.\out\Realtek-01' -Seconds 1800
```

Berkas samples.csv menyimpan angka dari setiap pembaruan yang sempat terbaca. Berkas summary.json membedakan durasi lengkap, target CPU/RAM, dan penghitung gangguan. Pengujian ini tidak mengukur pengiriman lewat kabel, keluaran aplikasi penerima, atau kualitas suara secara subjektif. Jangan bagikan koleksi OBS atau preset plugin yang mengandung data pribadi.
