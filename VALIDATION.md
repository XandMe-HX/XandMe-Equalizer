# Bukti uji XandMe Equalizer

Status saat ini versi uji privat. Kriteria rilis stabil belum terpenuhi.

## Mesin audio di perangkat lokal

Windows 11 x64 build 26300.10251, ASUS TUF FX505GT, Intel Core i5-9300H, 8 prosesor logis, RAM terpasang 16 GB. Uji pada 21 Desember 2026 WIB. Tidak ada instalasi atau perubahan driver Realtek. Tidak ada endpoint VB-CABLE aktif yang dapat digunakan untuk pengukuran.

[Build mesin audio](https://github.com/XandMe-HX/XandMe-Equalizer/actions/runs/50797557572) diuji terpisah dari UI dan WASAPI. 26 pemeriksaan DSP lulus. Tes sintetis 48 kHz, blok 480 sampel, semua filter bawaan aktif, tanpa VST3, sepuluh band EQ datar.

| Pengamatan | Hasil |
|---|---|
| Durasi sinyal / waktu dinding | 1800 / 1800,01 detik |
| Sampel CPU kumulatif terakhir | 2,0078% pada detik ke-1797,47 dari total kapasitas 8 prosesor logis |
| RAM proses | rata-rata 12,33 MiB dari 358 sampel, puncak 14,98 MiB |
| Blok minimal 10 ms | 218 dari 180.000 (0,121%) |
| Waktu proses blok terlama | 78,5828 ms |
| Pemanggilan operator new skalar saat DSP berjalan | 0 |

Durasi blok termasuk waktu ketika thread dijeda sistem. Ini sinyal sintetis pada thread pengujian biasa, tanpa prioritas WASAPI dan tanpa perangkat keluaran. Tidak ada dasar untuk menyatakan suara bebas putus. Hasil percepatan di runner berbeda karena mesin, beban dan penjadwalan berbeda. Tes percepatan 1800 detik memerlukan 119,077 detik dan puncak 6,9384 ms per blok. Hasil tersebut tidak menggantikan pengujian jam nyata.

## Diagnosis awal di mikrofon fisik

Build [2a74d04](https://github.com/XandMe-HX/XandMe-Equalizer/actions/runs/50803376838) diuji lokal. Windows melaporkan format campur dua kanal float 44.100 Hz, periode 10,1587 ms atau 448 sampel. Dalam 60,004 detik aplikasi semula hanya mengolah 5.511 blok, mencatat 740 peringatan diskontinuitas WASAPI, tanpa blok DSP yang melewati 10 ms. CPU 2,070%, RAM 117,00 MB. Pengujian ini gagal. Tidak ada pemutaran, file suara, atau perubahan ke mixer Windows.

## Perbandingan RNNoise

[Pengujian dua build pada mesin Windows Server 2022 yang sama](https://github.com/XandMe-HX/XandMe-Equalizer/actions/runs/50805111886). Setiap varian lulus 26 pemeriksaan DSP, lalu memproses 180.000 blok. Waktu dinding versi C 143,744 detik, versi dengan pemilihan kernel CPU otomatis 90,8971 detik. Penghematan 36,8% pada satu pasangan pengukuran ini. Sembilan blok versi C dan nol blok versi optimal melewati 10 ms. Waktu puncak sensitif terhadap penjadwalan VM. Keduanya tidak memanggil operator new skalar pada bagian yang dipantau.
