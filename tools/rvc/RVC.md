# RVC eksperimental untuk Windows

Gunakan model tepercaya yang penggunaannya diizinkan. Impor hanya menyalin satu PTH dan maksimal satu index. ZIP tidak dieksekusi. Opsi --trusted adalah konfirmasi pengguna, bukan pemindaian keamanan. Pemrosesan menggunakan proses lokal dengan hak akses pengguna, tanpa sandbox. Jangan aktifkan model yang asalnya tidak jelas. Output asli dapat terdengar saat mode original aktif.

Pasang [Applio](https://github.com/IAHispano/Applio/tree/62862ca7f0b4e29333058b73ac9d30c644e26899) di %LOCALAPPDATA%\XandMe\RVC\Applio sesuai petunjuk upstream dengan run-applio.bat. Pastikan env\python.exe dan core.py tersedia. Siapkan ContentVec dan RMVPE melalui Applio. Untuk mic dibutuhkan sounddevice, soundfile, numpy dan scipy di runtime tersebut. Jalankan dari Command Prompt di folder skrip.

    RVC.cmd import Suara1 "D:\Models\Suara1.zip" --trusted
    RVC.cmd import Suara2 "D:\Models\Suara2.pth" --index "D:\Models\Suara2.index" --trusted

Kedua aplikasi membaca %LOCALAPPDATA%\XandMe\RVC\models. Model tidak ikut dikirim ke GitHub. Hapus folder nama model saat aplikasi ditutup untuk menghapusnya.

## Companion
Muat ulang halaman, buka Suara AI, pilih Supertonic lokal lalu model RVC. Index 0 menonaktifkan retrieval. Coba tombol uji suara. Pilih Nonaktif untuk membandingkan. Setiap segmen memulai proses baru sehingga lambat. Batas per segmen 120 detik. Browser TTS tidak diproses.

## Mic
Jalankan dari folder RVC.cmd. Pilih ID input dan output 48 kHz dari daftar berikut. Contoh ID harus disesuaikan.

    RVC.cmd devices
    RVC.cmd mic Suara1 --input 1 --output 4 --pitch 0 --rate 0.3 --protect 0.33

Gunakan headphone. Untuk sinyal Equalizer pilih input yang menerima keluaran DSP melalui perangkat routing yang sudah tersedia. Input mic fisik melewati Equalizer tanpa efeknya. Untuk aplikasi lain diperlukan endpoint routing terpisah. Jangan jadikan output sebagai input yang sama. Enter mengganti original/RVC, Ctrl+C menghentikan. Blok satu detik, antrean terbatas, bisa terjadi putus suara jika inferensi lambat. Mode ini belum menyatu dengan JUCE atau APO. Perangkat komputasi mengikuti Applio. Tidak ada hotkey global.

## Voice Studio preview 02
Jalankan InstallStudio.cmd dari repo Companion atau tools/rvc Equalizer (Python 3.12 x64, internet). Pemasang ini hanya memasang panel dan skrip ke LocalAppData. Applio tetap diperlukan untuk konversi. Buka melalui menu tray Equalizer atau tombol Voice Studio Companion. Drag ZIP ke jendela Studio. Gunakan satu PTH per ZIP. Seret INDEX bersama PTH lepas. Gunakan Foto untuk ganti cover. Cari gambar mengirim nama tampilan ke Google Images. Pencocokan lokal berdasarkan nama bersifat perkiraan. Pilih ulang model setelah mengedit di Companion. Impor tidak menilai keamanan isi checkpoint atau indeks. Jangan aktifkan sumber tak dikenal. Blok mic kini 500 ms, opsi CLI --block-ms 250/500/1000. Pilihan CPU saja berlaku untuk mic. GPU mengikuti dukungan Applio.

### Isolasi output dan kegagalan konversi

Live RVC memeriksa nama rute mic dan output lebih ketat, termasuk CABLE-A eksplisit. Nama perangkat bukan jaminan identitas endpoint. Audio hasil konversi dibatasi ukuran, sample rate, kanal dan durasi sebelum dibaca, dan dinormalisasi ke panjang blok input. Jika konversi gagal, worker berhenti tanpa meneruskan suara asli. Bypass asli tetap pilihan manual. Pengujian memakai perangkat/inferensi tiruan; GPU, latensi aktual dan kebocoran fisik perlu pengujian Windows dengan perangkat nyata.

Mode mic membuang blok yang terlambat (maksimum 1 detik atau dua durasi blok, mana yang lebih besar, dihitung setelah capture) dan blok dari generasi mode lama. Output dapat terputus saat inferensi terlalu lambat; tidak ada fallback suara asli otomatis. Konsol mencatat dropped, stale dan underflow setiap 5 detik. Audio yang sudah diserahkan ke driver tidak dapat ditarik kembali.

## Pemeriksaan impor dan checkpoint

ZIP yang terenkripsi, memuat traversal, symlink, nama duplikat, kompresi tak didukung, atau melebihi batas ditolak. Impor hanya menyalin file; tidak melakukan pickle.load atau faiss.read_index. Checkpoint ZIP PyTorch dipindai non-eksekusi dengan pickletools, global dan opcode terbatas, serta metadata deklaratif v1/v2 dan 32/40/48k. Status candidate (struktur lolos) bukan sertifikat keamanan atau hasil inference. Status blocked (karantina) tidak dapat dimuat oleh bridge. Pemeriksaan diulang sebelum aktivasi. INDEX masih memerlukan asal file tepercaya; header atau hash tanpa sumber pembanding tidak menjamin keamanan. Index default 0. Lihat https://docs.pytorch.org/docs/stable/notes/serialization.html dan https://github.com/facebookresearch/faiss/wiki/Index-IO%2C-cloning-and-hyper-parameter-tuning. Jangan nonaktifkan weights-only atau memuat model tidak dipercaya.

Drag-drop diuji melalui parser Tcl dan handler yang sama dengan jendela Studio (headless). Rice Shower dan SquidIndo yang diberikan pemilik lolos impor, PTH dan INDEX identik SHA-256 setelah ekstraksi, dan impor ulang tidak menggandakan entri. Model tidak disertakan dalam repository, tidak diuji inference, dan cover tidak ditemukan di kedua ZIP. Gunakan Openverse atau foto milik pengguna dengan izin.
