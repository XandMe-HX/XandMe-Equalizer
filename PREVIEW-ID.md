# XandMe Equalizer · pratinjau audio

Build dari preview.iss setelah scripts/build.ps1 -HostOnly. Installer ini mengemas host dan skrip Studio. Tidak memasang driver APO atau VB-CABLE. Gunakan tools/rvc/InstallStudio.cmd untuk memperbarui salinan Studio bersama, saat kedua aplikasi ditutup. Gunakan model tepercaya dengan izin. Pemeriksaan struktur dan batas file bukan verifikasi keamanan isi PTH.

Kedua aplikasi memakai kode RVC identik. Worker live mempertahankan satu blok tunggu terbaru, membuang blok tertinggal dan melewati resampling bila keluaran sudah 48 kHz. Saat inferensi lambat, pengurangan antrean dapat menambah putus-putus. Ini perlu benchmark fisik. Callback Python masih menyalin buffer dan memakai antrean tersinkronisasi. Belum ada jaminan latensi real-time. Lock mesin bersama tetap membatasi satu proses RVC.

Lihat AUDIO-ROUTES.md. Opsi Mic sudah diproses di Companion hanya untuk sinyal yang memang sudah diberi efek. Uji dengan headphone, monitor OBS mati dan input aplikasi yang berbeda. Cek kebocoran desktop dan audio TTS, hotplug, 44,1/48 kHz, blok terbuang, CPU/RAM/VRAM serta stabilitas selama 30 menit. Pengujian simulasi Python tidak mengukur perangkat fisik.
