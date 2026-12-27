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

## 0.5.0 cloud candidate · 27 December 2026
Code commit: [7f999401](https://github.com/XandMe-HX/XandMe-Equalizer/commit/7f999401cb91f063fd11aa393d1aa23782c5b990)
Windows CI: [run 52088980583](https://github.com/XandMe-HX/XandMe-Equalizer/actions/runs/52088980583), success. No connection to user's laptop; main unchanged. No stable release. GitHub repository currently public. Candidate artifact expires according to workflow retention.
Runner: Windows Server 2022, AMD EPYC 9V74 VM with 4 logical processors and 17,174,360,064 bytes RAM.

| Check | Actual measured result |
|---|---|
| Core automated assertions | 60 PASS log lines |
| Accelerated DSP soak | 1800 seconds of generated audio in 77.0743 s; max block 10.3536 ms, 1 block >=10 ms, C++ scalar new 0; not a real-time/no-underrun pass |
| Paced synthetic UI/application | 30.008 seconds, 3000 blocks, CPU 3.124% of runner capacity, peak working set 77.91 MB, late 0; hardware xruns unavailable (-1) |
| RNNoise sample lag | 19.979 ms, 100% and 50% wet |
| 44.1 kHz 448-frame memory sink | 34.331 ms, correlation 0.8812; no physical device or cable latency |
| GUI checks | 12 snapshots, 2 themes, 1366x768 and 1920x1080 at 100/125/150%; inspect screenshots at 1366x768 150% and 1920x1080 100%; compact layouts use scrolling |
| Preset persistence | Save/list/load of temporary test preset passed |
| Endpoint identity | Code builds, round-trip check covers 0 active endpoints on VM; actual endpoint binding/hotplug untested |
| VST3 | GainPlugin and NoiseGatePlugin native editors, 20 blocks, saved state 197 and 202 bytes; invalid VST3 rejected in child process |
| Startup and X | 45 ms visible, 46 ms close, exit 0 on runner |
| Uninstall | Owned-state JSON before/after equal; external preset and plugin fixtures preserved |
| OBS controller | Lua 5.4 mocked native chain options, original six filters, no-overwrite, Speex, rollback, invalid mode, output capture rejection passed outside OBS; updated script needs real OBS test |
| Artifact ZIP SHA-256 | e735c5585917606fe24bc836574c045ee03c243824d4d63db7168bf2dec42ac5 |
| Installer SHA-256 | 184975eabc6c0a6e038b34a79e6a3fcd6f8cb71d650b222578dc8ce60945ed16 |

Release gates outstanding: physical Realtek and headphone tests, stable ID across OS/driver updates, actual VB-CABLE end-to-end latency/desktop isolation, 30-minute wall-clock device soak without xruns, updated OBS script with ReaPlugs GUI, license review before any external distribution, installation/old-version cleanup on user's laptop. Windows APO deployment would require driver-package/endpoint association, so no direct physical microphone replacement has been implemented. Standalone VST2 host, full duplicate built-in filter slots, advanced animations/settings UI and AI/formant voice conversion are still outstanding.

## 0.6.0 cloud candidate (work in progress)
- Isolated branch revision/0.6.0; main and laptop not modified.
- Added upstream SpeexDSP 1.2.1, optional three-band shelf/peak EQ, de-esser, polarity, robot, reverb, saturation and three bounded duplicate slots; the duplicate delay/filter state and primary value are independent, global advanced dynamics parameters remain shared. Denoise stages are not repeatable to avoid unnecessary stacked latency.
- Native, category-based settings surface. Language changes apply after restarting as in 0.5.0.
- Windows CI includes a separate wall-clock 30-minute synthetic DSP job. This does not verify actual Realtek, headphones, virtual cable or hardware underruns.
- 0.6.0 has not yet passed acceptance. Do not promote to stable or overwrite the 0.5.0 installed version until CI and physical-device tests are reviewed.

### Verified cloud checkpoint
- Code: `df975347df693d4a3d361901a95308f057b70dfc`; [Windows run 52093943743](https://github.com/XandMe-HX/XandMe-Equalizer/actions/runs/52093943743).
- Build job completed successfully: 72 PASS lines in core.log, 1/1 CTest suite, geometry checks, dark/light screenshot grid (12 workspace + 12 settings images), both VST3 fixtures (GainPlugin and NoiseGatePlugin scan, instantiate, 20 blocks, editor and state), malformed VST3 rejected, NSIS package and clean uninstall (before.json byte-identical to after.json). Inspecting the screenshot grids did not reveal overlap; settings remain relatively plain and the toggle caption says “Aktif” even when off.
- VM: Intel Xeon Platinum 8573C, 4 logical processors, approximately 16 GiB memory. 30.011 s synthetic GUI benchmark, 3001 blocks, 2.369% averaged process CPU, 78.52 MB sampled peak working set, 0 late blocks, hardware XRun unavailable. No active endpoints were enumerated.
- Accelerated DSP: 1800 s audio in 177.872 s, 13.0841 ms maximum block, 1 block >=10 ms, zero observed scalar C++ new calls, finite output. Not an all-clear on real-time deadlines or C heap allocation.
- Conventional chain, 44.1 kHz memory sink: 34.331 ms additional internal delay; conventional DSP chain with RNNoise 100%: 19.979 ms at 48 kHz. This is not an end-to-end hardware latency measurement and does not include creative stages stacked with both suppressors.
- Window visible 49 ms, normal exit 63 ms, exit code 0.
- Installer SHA-256 `cd402750cd57abebe6192ae8f010ec8b9dfbf40c9404d0964faac997f83dcfd7`; artifact `17970626786` (ZIP digest `5261ec2ee1aed3b882319e0c4aecf07fd01992dfc61305a65f62dc5d1516e92b`). Candidate only, unsigned. No stable release or installation on the user's laptop.
- Paced DSP job started and continues independently on GitHub Actions; result not yet verified at checkpoint.
- Known remaining: actual microphone/monitor/VB-CABLE/hotplug/OBS and ReaPlugs, runtime third-party plugin crash isolation, complete per-instance advanced parameters, adaptive monitor drift, full localization and requested animation polish, AI voice conversion, direct physical microphone effects without a virtual endpoint, licensing decision before broader distribution.
