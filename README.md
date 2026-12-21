# XandMe Equalizer

Aplikasi mikrofon Windows 11 x64 untuk suara di Discord, game, dan OBS. C++20, JUCE, WASAPI shared 44,1/48 kHz dengan DSP 48 kHz. Tidak mengubah level atau driver Realtek. Lihat [hasil validasi](VALIDATION.md) sebelum memasang versi uji.

## Pemakaian

1. Unduh installer x64 dari [Releases privat](https://github.com/XandMe-HX/XandMe-Equalizer/releases) setelah tersedia. Periksa SHA-256 yang diterbitkan bersama installer. Build uji tidak ditandatangani Authenticode. Jangan mematikan proteksi Windows.
2. Pilih mikrofon fisik di sebelah kiri. Untuk mengecek lokal, pilih **Tes lokal**. Klik **Mulai audio**. Pilih preset Discord untuk suara pelan. Mulai dengan AGC aplikasi lain dimatikan agar dua pengatur gain tidak saling melawan.
3. Untuk mengirim suara ke aplikasi lain, gunakan [VB-CABLE resmi](https://vb-audio.com/Cable/) yang dipasang sendiri dengan izin administrator. Kedua ujung kabel sebaiknya 48 kHz. Mikrofon 44,1 kHz didukung lewat konversi di aplikasi. Setelah terpasang, klik **Lanjutan → Segarkan perangkat**. Pilih **CABLE Input** untuk keluaran XandMe dan **CABLE Output** sebagai mikrofon Discord atau sumber audio OBS. Jangan pakai CABLE Output sebagai masukan XandMe. Jangan mengaktifkan filter serupa dua kali.
4. Pilih headphone dengan volume rendah. Rekam maksimal sepuluh detik dan bandingkan **A - Asli** dan **B - Hasil**. Tes ditampung di RAM, diganti rekaman berikutnya dan hilang saat aplikasi ditutup penuh. Dengar langsung menggunakan keluaran monitor terpisah. Gunakan headphone untuk menghindari umpan balik.
5. Geser titik grafik atau pilih band. Ubah frekuensi (Hz), gain (dB), dan Q. Q lebih tinggi memengaruhi rentang lebih sempit. Garis menunjukkan respons EQ, bidang di belakangnya adalah spektrum sinyal hasil. Gunakan pegangan kiri atau tombol Naik/Turun untuk mengurutkan efek. Filter bawaan yang dihapus bisa ditambahkan lagi. Satu instans untuk setiap jenis bawaan. Letakkan limiter di akhir untuk menjaga batas puncak.
6. **Ctrl+Alt+B** melewati semua efek selama hotkey berhasil didaftarkan. **Ctrl+Z** mengurungkan perubahan host (24 langkah, tidak mencakup perubahan internal di editor VST3). Klik tutup/minimalkan untuk tray. Klik kanan ikon tray → Keluar untuk melepaskan mikrofon dan menyimpan sesi. Opsi mulai saat login berada di **Lanjutan** dan tidak menyalakan mikrofon otomatis.
7. Ekspor preset .xmeq ke folder pribadi. Saat sesi dibuka lagi, pilih ulang plugin tepercaya yang cocok bila diminta. Perangkat audio disimpan di sesi lokal, tidak ikut ekspor.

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

Untuk menguji DSP saja, tanpa JUCE atau perangkat:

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

- Mode check membuat enam PNG dari komponen JUCE. Pengukuran korelasi membandingkan input sintetis dengan output internal pada 48 kHz, sesudah pemanasan. Tes kedua mensimulasikan callback 448 sampel pada 44,1 kHz dengan dua konversi laju sampel dan seluruh efek. Tidak mengukur waktu tunggu perangkat input, output maupun aplikasi tujuan.
- Mode measure berjalan 10–1800 detik dengan kesepuluh efek aktif, preset Streaming dan tanpa VST3. Jendela memperbarui spektrum dan meter. Mode sintetis meniru irama masukan lewat timer UI. Mode Realtek memakai callback WASAPI mikrofon dan tidak mengirim hasil ke VB-CABLE. Tes ini menulis ulang measurement.txt yang hanya berisi statistik. CPU dihitung dari waktu proses dibagi waktu nyata dan jumlah prosesor logis. RAM adalah working set tertinggi yang tersampel, dalam MB desimal.
- Nilai late menghitung blok 480 sampel yang butuh setidaknya 10 ms sejak mulai diproses. Nilai periods_over_30ms menghitung jarak callback melebihi 30 ms. Nilai xruns menghitung peringatan diskontinuitas dari driver input JUCE, nilai -1 berarti data tidak tersedia. Satu nilai tidak dapat menggantikan yang lain. Kode keluar 0 menandakan tes berjalan sampai akhir, bukan bukti tidak ada putus.
- Untuk pengujian jalur akhir, ukur beda waktu sinyal antara input dan sisi penerima CABLE Output pada jam yang sama. Bandingkan dengan bypass dan ukur lagi dengan semua efek. Cek putus selama 30 menit lewat jalur tujuan, termasuk sinkronisasi jam perangkat. Periksa ulang setelah mencabut dan memasang mikrofon eksternal. Catat model perangkat, format audio, filter, versi aplikasi dan ukuran buffer.
