# XandMe Equalizer

Proyek baru Windows 11 x64. Tidak memakai berkas, DSP, atau struktur VelionMicrophone. Tujuan akhir %USERPROFILE%\Documents\XandMe-Equalizer. Saat pembuatan langsung ditolak, kerjakan salinan di workspace lalu verifikasi lokasi akhir.

1. Periksa ketersediaan alat, izin, logo, akun GitHub, lisensi dan API resmi. Tulis REFERENCES.md. Jangan pasang skill tanpa pemeriksaan SkillSpector.
2. Buat proyek C++20 dan JUCE native, pisahkan pengujian DSP dari UI dan perangkat. Tanpa Rust karena belum ada benchmark pembanding. Tanpa driver, VST2, Electron atau webview.
3. Mulai dari tes sinyal, lalu implementasikan EQ parametrik sepuluh band, filter suara, preset, validasi dan undo. Ukur respons frekuensi dan puncak, uji sinyal tidak valid, urutan, bypass dan kontinuitas blok.
4. Buat jalur WASAPI mikrofon ke CABLE Input 48 kHz, monitoring terpisah, pemulihan perangkat, ring buffer terbatas, meter, spektrum dan A/B. Pisahkan pekerjaan UI, disk, alokasi dan sinkronisasi dari callback.
5. Buat pemindai VST3 dalam proses anak, pemilihan manual, editor dan state. Verifikasi kegagalan scan. Uji dua VST3 gratis yang terpercaya dan catat identitasnya.
6. Susun UI Indonesia dengan perangkat dan preset kiri, grafik EQ dan rantai filter tengah, meter bawah, panduan, tray, hotkey dan startup opsional. Verifikasi screenshot 1366×768 dan 1920×1080 pada 100%, 125%, 150%. Gunakan ikon dari logo pemilik.
7. Kemas installer per pengguna dan uji uninstall dengan snapshot sebelum dan sesudah. Lindungi VST3, preset ekspor dan VB-CABLE. Tidak membuat scheduled task.
8. Tinjau keamanan dan lisensi. Build Release bersih, jalankan tes, ukur CPU <5%, RAM <200 MB, latensi tambahan <50 ms, uji langsung 30 menit tanpa dropout. Jangan menyamakan simulasi dengan perangkat nyata.
9. Verifikasi repo privat XandMe-HX/XandMe-Equalizer sebelum unggah. Simpan source, ikon dan README. Installer di Releases hanya setelah build dan pengujian terverifikasi. Catat semua bukti dan batas uji.

## Penyesuaian setelah pengujian

- Sinyal derau datar diredam RNNoise sehingga korelasinya tidak cukup untuk dipakai sebagai bukti latensi. Gunakan harmonik dengan frekuensi berubah, rentang pencarian 0–100 ms dan syarat korelasi minimal 0,20. Periksa bauran RNNoise 100% dan 50% terpisah. Ukur jalur ke aplikasi penerima secara terpisah saat VB-CABLE tersedia.
- Waktu proses sebagian blok sintetis melampaui 10 ms pada laptop. Bandingkan implementasi C dan pemilihan instruksi CPU bawaan RNNoise pada runner yang sama. Gunakan pengukuran lokal dengan UI dan WASAPI untuk keputusan performa. Pertahankan C++20 dan JUCE.
- Tes install/uninstall dijalankan pada VM Windows sekali pakai agar instalasi pribadi dan plugin tidak disentuh. Pisahkan laporan pengujian komponen dan penerimaan pada perangkat pengguna.

- Pada uji 60 detik, perangkat 44,1 kHz memakai 448 sampel per periode. Buka WASAPI pada laju default yang didukung dan konversi per 441 sampel ke 480 untuk DSP, dengan riwayat interpolasi tetap. Uji akumulasi sampel dan impuls pada buffer 448. Jangan ubah format sistem.

## Revisi 22 Desember 2026

1. Lanjutkan source dari build 2f7f328 tanpa mengulang prototipe atau benchmark kernel. Baca referensi desain Unslop tanpa memasang skill. Periksa perangkat dan jalur OBS secara lokal.
2. Buat salinan koleksi khusus mic, tanpa menulis ke koleksi sumber. Pertahankan state ReaPlugs di OBS. Batasi input dan cegah loop audio. Petakan filter native yang kompatibel, jangan memuat DLL VST2 di XandMe.
3. Ubah tampilan ke hitam putih, tema terang/gelap yang disimpan, garis grafik berkontras dan kontrol kaca sederhana. Siapkan mask alpha logo asli untuk ICO, tray dan aplikasi. Gerak singkat hanya saat membuka. X keluar sepenuhnya, minimize menyimpan ke tray.
4. Uji perubahan pada Windows, dua tema dengan enam kombinasi ukuran dan skala, pemetaan OBS, VST3, proses tutup dan uninstall. Catat angka dari tes perangkat berkelanjutan dan sampel build tampilan terbaru terpisah.
5. Terbitkan build uji di repo privat setelah lulus verifikasi otomatis. Jangan kirim koleksi pengguna, file konfigurasi OBS atau rekaman ke repo.

## Penyesuaian setelah pengukuran

Pada detik ke-119 pengukuran Realtek versi 0eb53da, CPU kumulatif 5,095%, RAM 119,91 MB. Satu blok terlambat dan satu peringatan diskontinuitas sudah tercatat di sampel pertama. Ubah hanya bagian yang perlu untuk pengujian lanjutan.

1. Simpan gambar kisi dan kurva pada skala fisik layar. Bangun ulang jika ukuran, tema, band atau konfigurasi berubah. Perbarui spektrum sesuai data dan kurangi panggilan statistik sistem.
2. Jalankan satu blok RNNoise dengan state sementara sebelum memulai callback. Buang state dan hasil pemanasan. Jangan mengabaikan atau menghapus peringatan XRun saat startup.
3. Periksa durasi dan kondisi input dari sampel berkala. Uji ulang dengan gambar, data audio, plugin dan installer dari build kandidat yang sama. Pisahkan hasil percobaan awal dari hasil versi yang dirilis.

## 0.3.0 · Lanjutan 22 Desember 2026

1. Cocokkan sumber dengan main 562e6f5. Pulihkan draf delapan preset, kontrol dengar langsung dan uji A/B. Pertahankan migrasi sesi lama serta batasan sumber fisik.
2. Pisahkan pemrosesan lokal dan pengontrol OBS asli. Sertakan skrip pemasang enam filter dan slot ReaPlugs. Pemilihan DLL serta editor berada di OBS. Jangan memodifikasi koleksi saat memasang aplikasi.
3. Adaptasi jendela Auralys yang ditinjau langsung. Panel perangkat, header tetap, kontrol audio tengah dan meter, respons hover, kucing reaktif opsional. Gunakan JUCE tanpa webview. Hormati opsi animasi Windows.
4. Uji lewat GitHub Actions Windows x64, dua tema dan tiga skala. Periksa keluaran, pelepasan aplikasi serta VST3. Ukur perangkat lokal terpisah. Jangan menyatakan latensi perangkat dari latensi DSP.
5. Setelah verifikasi, terbitkan prarilis privat dan uji pintasan versi baru. Bersihkan hanya salinan program uji yang teridentifikasi. Pertahankan preset, plugin dan proyek terpisah.

## 0.3.1 · Penyesuaian setelah pemeriksaan gambar

Pada 1366×768 skala 150% sebuah kontrol monitor melewati batas gulir panel kiri. Letakkan perangkat dengar, volume dan preset lebih tinggi. Periksa batas tiap kontrol dan urutan fokus. Tampilkan nama preset lagi saat sesi pulih. Biarkan mesin DSP dan WASAPI dari 689d377 tetap identik agar pengukuran bisa dibandingkan. Catat versi biner uji fisik secara terpisah.

## 0.4.0 candidate, 22 Dec 2026
- [x] Audit 0.3.1, Windows job 51029074824 and prior incomplete Realtek report. No evidence establishing why the prior session ended.
- [x] Implement monitor source selection, endpoint safety, diagnostic Stop, natural presets, manual notch, opto-style compressor, upward dynamics and independent DSP pitch. No Rust or AI runtime.
- [x] Add command search, redo, system appearance, three meter speeds, Lucide graphics, context actions.
- [ ] Verify Windows build, automated routing, regression, UI and VST3 fixtures. Run full 30 min Realtek and cable/earphone tests before release.
- [x] Add ID/EN on restart, rename, configurable search and monitoring accelerators, smooth wheel and spotlight, UI regression checks.
- [ ] Remaining: verify translation coverage, duplicate filter instances, advanced motion, real ReaPlugs UI via OBS, hardware hotplug, install/cleanup and private release.

### 0.4.0 checkpoint 22 Dec 2026
- [x] Windows run 51060056025 passed DSP, 12 UI layouts, English checks, raw/wet routing, two VST3 editor tests and uninstall comparison. Memory sink 34.331 ms. Installed exe verified against test host. Desktop and Start shortcuts verified.
- [x] OBS 33.0.3 offline stereo 128/480 samples and ReaComp, ReaEQ, ReaXComp state save. Editors still unverified in OBS.
- [ ] Realtek stopped at 635.955 s, exit 51, CPU 4.779%, peak 123.39 MB, one xrun from first sample. Repeat full 1800 s.
- [ ] Remote disconnected after starting signed VB-CABLE setup. Check endpoints and physical Windows playback before any further setup. Verify virtual path, live headphones, hotplug, cleanup and remaining UI work before stable release.


## 0.5.0 cloud revision · 27 Dec 2026
Baseline main d8c390f425c6e50967077d7d3fccfc51f39b28d2. Work on revision/0.5.0; no access to user's laptop. Repository currently public, no user files or recording data, no stable release before hardware acceptance.
- [x] Audit 0.4.0 source and existing CI. Capture and monitor currently use name-based JUCE WASAPI, no direct physical mic substitution.
- [x] Candidate patch: persistent 0–100 monitor volume, explicit monitor intent across stream restarts, safe consumer queue flush/mute, reconnect selected monitor, record cancellation, defensive DSP start and rate checks, OBS source selection, optional close to tray, zero RNNoise mix bypass and bounded global bypass.
- [ ] Windows CI regression build and installer, collect results. Hardware checks unavailable.
- [x] Second candidate: exact endpoint ID from pinned JUCE WASAPI mapping, local-only persistence (no fallback to another same-name endpoint), custom user-owned preset folder/list, configurable Ctrl+Alt+A–Z bypass, interrupted-session marker, compact rounded context menus and extra Lucide icons. Needs Windows CI verification and actual hardware hotplug.
- [ ] Verify ordinary endpoint IDs after driver/OS upgrades; Windows 24H2 stable property not yet integrated.
- [x] Third candidate: optional actual OBS Speex/no suppression/gate/upward compressor/invert polarity stages, four additional pitch/EQ effect presets, null channel protection and periodic stall detection. Mock Lua controller test passed locally (not real OBS).
- [ ] Native OBS DSP inside standalone host, standalone VST2 licensing, duplicate built-in filter redesign, full advanced UI and AI/formant voice conversion remain.
- [ ] Run native OBS updated script on Windows with user OBS and ReaPlugs; no copied proprietary binaries.
- [ ] Full physical mic-to-consumer latency, headphones/USB hotplug, 30-minute hardware soak, leak isolation, CPU/RAM and installation on user PC. Keep main unchanged.

- [x] First cloud candidate 0b96972: run 52087579908 completed successfully; host, 12 layout screenshots, installer/uninstall, two JUCE VST3 editors. Synthetic memory sink 34.331 ms, all-effects 5 seconds of samples had one block >10 ms (max 11.2642 ms), tracked C++ new 0. Not a hardware pass.
- [ ] Third build includes accelerated 1800 s sample soak and 30 s paced synthetic UI/CPU/RAM measurement; distinguish all values from physical Realtek/VB-CABLE measurements.

### Cloud checkpoint: run 52088980583 (success)
- [x] Third source candidate 7f999401 compiled, all 60 core assertions, 12 UI screenshots, native VST3 fixtures, installer and uninstall passed. Full evidence in VALIDATION.md.
- [x] Accelerated 1800 s DSP test and 30 s paced synthetic UI benchmark completed (not a hardware pass).
- [x] Artifact ZIP and installer digests verified by extraction.
- [ ] Main, Releases and user laptop unchanged; no stable declaration. Resume from this branch, not a new project.

## 0.6.0 — cloud-only revision
- [x] Carry forward 0.5.0 candidate on an isolated branch; no changes to installed laptop.
- [x] Implement additional DSP stages, pinned SpeexDSP, bounded independent filter instances, schema migration and targeted regression tests.
- [x] Windows build, core checks, VST3 fixtures and uninstall passed; packaged a cloud candidate (not stable).
- [x] Native settings workspace and geometry/screenshot checks; complete icon/animation polish remains.
- [x] Paced synthetic 30-minute stress passed (run 52093943743): 0 blocks >=10 ms, maximum 4.6369 ms, no observed scalar new. Hardware still pending.
- [ ] Hardware acceptance later: physical mic/headphones, VB-CABLE, actual OBS/ReaPlugs, feedback/latency, manual listening.

## 0.7.0 — cloud crash isolation and monitoring
- [x] Preserve 0.6 candidate without touching laptop.
- [x] Move VST3 load, DSP, state and editor into per-plugin workers; bounded one-block exchange and dry fallback.
- [x] Add bounded monitor clock compensation, counters and stress simulation.
- [ ] Verify Windows build, controlled worker termination, two plugin fixtures, layouts, uninstall and performance.
- [ ] Inspect paced 0.6 and 0.7 test results. Hardware tests remain deferred.
- [x] Independent duplicate EQ and dynamics settings, schema 5 with migration from 4, three creative presets, settings navigation icons/fade and official RVC guide.
- [ ] Test new schema with legacy presets, verify second build and document isolated plugin overhead.
- [x] Initial 0.7 Windows build, VST3 fixtures (native editor, state and forced crash fallback), uninstall and 30 s synthetic metrics verified in run 52096424677.
- [x] Feature-candidate source b479694d passed host build and screenshot checks; visual review found parsing of negative tab indices, so do not distribute that build.
- [x] Correct tab ID parsing and add automated all-six-tab glyph checks; strengthen real worker round-trip verification.
- [x] Final source ae9066d7: [Windows run 52098179973](https://github.com/XandMe-HX/XandMe-Equalizer/actions/runs/52098179973); build job, two fixture worker round trips, screenshots, installer and uninstall verified.
- [x] Latest 30-minute wall-clock synthetic DSP paced job 161092659735 passed: 1800.01 s, max 6.7402 ms, zero late and scalar allocations.
- [ ] Physical-device acceptance, external plugin tests and full feature list still pending.

## 0.8.0 — consolidated cloud regression fixes
- [x] Preserve 0.7 candidate; work on separate branch without touching laptop.
- [x] Correct plugin busy/failure acknowledgement and report plugin latency.
- [x] Preserve local trusted plugin path separately from portable preset; explicit rescan only.
- [x] Keep factory preset plugin placement before limiter and reject stale removed restore slots.
- [x] Enable stopping and switching A/B mid-block, native settings fade, add installed RVC VST3 chooser.
- [x] Local monitor clock jitter stress, OBS Lua controller mock, static diff checks.
- [x] Windows headless DSP build and CTest passed, run 52162620778.
- [ ] Windows host compile, regression, plugin worker fixtures, screenshots, uninstall and paced DSP on 0.8 exact source.
- [ ] Physical endpoint/OBS/ReaPlugs/RVC and hardware acceptance; no stable release until verified.
- [x] Inspect failed initial 0.8 host artifact: compiled executable, 24 screenshots and clean uninstall snapshots.
- [x] Reset listener between independent A/B and FIFO tests; protect end-of-clip selection, clear dismissed plugin recall.
- [ ] Re-run corrected host and inspect exact regression exit codes.
- [x] Reproduce initial regression in an extracted-code C++ harness (exit 71); corrected code exit 0.
- [x] Initial runner log confirms exit 71; both new-version VST3 fixture round trips and crash fallback passed despite host regression. Corrected run remains pending.
- [x] Screenshot inspection caught stale 0.7.0 footer; centralize runtime, UI and installer version in CMake. Local C++ string macro and A/B harness pass; Windows packaging needs final check.
- [x] A/B-corrected host build 52163785239 passed; downloaded and verified result artifact and clean uninstall.
- [ ] Final version-consistent host, fixture and paced run 52164507311 must complete before candidate packaging. No laptop installation.

## 0.9.0 — Direct Mic P0 (without VB-CABLE)
- [x] Verify Onion Board upstream implementation and GPL-3.0; preserve exact source blobs plus an isolated identity patch.
- [x] Implement separate bounded clean/processed ring transport and host route. APO output never feeds host DSP; local test and cable fallback remain.
- [x] Validate protocol at 44.1/48 kHz locally, including malformed header, stale publisher, wrap and fail-dry.
- [ ] Windows host build, CTest, packaging, isolated actual APO testhost and two application streams.
- [ ] Production deployment: supported signed APO package and explicit admin authorization; provision ACL, endpoint binding, existing-effect compatibility, rollback, uninstall. No automatic registry edits or service restarts.
- [ ] Physical Realtek/IM loopback, measured end-to-end latency and 30-minute use, audio dropout, hardware hotplug, actual OBS/Rea/RVC.
- [ ] Remaining full UI motion/localization; do not call stable before acceptance.
- [x] 0.8 final host, fixtures and wall-clock 30 min DSP passed (52164507311).
- [x] Actual 0.9 namespaced upstream APO testhost passed (52240819415 / 161549635480): 44.1/48 kHz, two recorder instances, single-writer rejection, processed audio and dry restoration.
- [ ] Expanded isolated APO test: deterministic-noise ring delay and abrupt writer termination, plus generated source modification notice.
- [x] Actual isolated abrupt writer death and delay test passed: 30.00 ms, correlation 1.000. This is transport only.
- [x] Handle a publisher tick arriving up to 50 ms ahead of the host read, matching upstream tolerance; reset the existing resampler at each publisher generation. Local regression passed.
- [x] Expanded isolated APO test passed; generated source includes modification notice. Exact source 7156876 and its lab job verified.
- [x] Refresh header indicator and status dialog on direct bridge readiness transitions, without changing DSP.
- [ ] Final Windows run 52242007348 (source f5069fd57d15779f0083389ac9aa8590d93246a5): full build and 30-minute paced test must finish and be reviewed before packaging.

## Follow-up — physical acceptance preparation
- [x] Inspect final 0.9 CI and record actual deadline overruns (not a hardware pass).
- [x] Verify desktop remote availability; device offline, no mutation attempted.
- [x] Correct bilingual Direct Mic onboarding and monitoring tooltip; add visual-only premium entrance and magnetic feedback.
- [x] Add read-only Windows inventory and pinned upstream RVC VST3 compatibility check (no AI model).
- [ ] Verify updated Windows host, RVC plugin editor, and performance on CI.
- [ ] Production INF/package signing; physical APO installation, rollback, audio and hardware tests require the actual endpoint and reviewed signed package. Do not replace OEM Realtek effects blindly.

- [x] Local C++ animation bounds/monotonicity verified, current commit abd9772985b6d47adbec1e6e2cbf2c11517eb09a.
- [ ] Windows build and compatibility run 52287504108 with exact-source full test and artifacts.

## P0 production release audit and transaction upgrade
- [x] Audit pinned Onion Board micadmin.py registration/slot selection, state backup, secure data directory, audio restart and recovery; no blind registry mutation.
- [x] Add per-user staging, owned-installation checks, close request, same-volume promotion, rollback, and unknown-file refusal.
- [x] Add disposable VM tests for injected promotion failure and update while running; await Windows CI.
- [x] Split RVC state/editor diagnostics and require actual native editor; bounded five-second editor test, no generic-editor false pass.
- [x] Record explicit signed-package and hardware gate in every candidate archive.
- [ ] Componentized signed APO package and activation manager require physical endpoint inventory and signature; no signing bypass.
- [ ] Final physical acceptance, installer including verified APO, actual RVC inference and remaining UI feature polish.

- [x] Local release gate rejects unverified production build; direct wire tests repeated successfully.
- [x] Exact new isolated APO 52294164650 / 161724767100 passed.
- [ ] Await exact new Windows installer upgrade/rollback and RVC diagnostic results.
