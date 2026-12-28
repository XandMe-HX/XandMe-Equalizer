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

## 0.6.0 wall-clock follow-up
- Earlier 0.6 candidate run [52093564545](https://github.com/XandMe-HX/XandMe-Equalizer/actions/runs/52093564545), paced-dsp job 161077767962: completed successfully. 1800 s synthetic audio in 1800.01 s, maximum block 3.4362 ms, zero blocks >=10 ms, zero observed scalar C++ new calls. This proves only the scheduled synthetic DSP test, not device underruns. The final 0.6 source run has its own pace job.

## 0.7.0 cloud candidate
- Code checkpoint b479694d2b909993818819e2720377c60d93693d; [Windows run 52097045920](https://github.com/XandMe-HX/XandMe-Equalizer/actions/runs/52097045920). Build, tests, and package pending at this checkpoint.
- Per-plugin worker: each enabled populated slot contributes one 480-frame block (10 ms) of pipeline buffering, in addition to any plugin-internal latency. Late or crashed workers switch to aligned dry data; worker process isolation is not a security sandbox. The native editor is in the plugin worker. The host cannot promise <50 ms for six plugins.
- Adaptive monitor controller tested separately with a local C++ harness: 180,000 blocks at 44.1 and 48 kHz, capture/render mismatch +/-1000 ppm, simulated queue remained 2–4 blocks. Actual WASAPI devices still need verification.
- Duplicate filter parameters (including duplicate EQ bands) now persist separately in schema 5; old schema 4 presets inherit existing primary advanced settings. No laptop or main branch edits.
- Additional local controller-only jitter simulation (verification/MonitorClockJitter.cpp), +/-2000 ppm and bounded +/-4 ms arrival jitter, 180,000 blocks per case: queues stayed 2–4 for all four cases at 44.1/48 kHz; no starvation in this model. Reproduce with `g++ -std=c++20 -O2 -Isrc verification/MonitorClockJitter.cpp -o monitor-test && ./monitor-test`.
- Final 0.6 source run 52093943743 is now fully green: paced job 161079015471 measured 1800 s of synthetic audio in 1800.01 s, peak block time 4.6369 ms, zero >=10 ms blocks, zero observed scalar C++ new calls. Both independent 0.6 pace runs passed. Hardware remains untested.
### Initial 0.7 code checkpoint (89beaa49, run 52096424677)
- Build job completed successfully, VM AMD EPYC 7763, 4 logical processors, 17,174,360,064 bytes RAM. Synthetic UI 30.004 s, 3000 blocks, CPU 2.955%, peak working set 76.80 MB, zero late blocks; hardware xrun counter unavailable (-1). Conventional built-ins only, no third-party worker CPU included.
- Accelerated DSP processed 1800 s in 105.807 s, max 11.7705 ms, one block >=10 ms, zero scalar C++ new calls. This is not a real-time deadline pass.
- Two JUCE fixture VST3s (GainPlugin, NoiseGatePlugin) verified isolated scan, 20 blocks, native editor confirmation and saved state (197 and 202 bytes respectively), then forced worker termination and delayed dry fallback. Invalid fixture rejected. This does not verify real ReaPlugs or RVC, nor plugin-specific processing latencies.
- Uninstall before/after snapshots identical. Startup/exit 57/48 ms.
- Final feature commit b479694d still requires its own Windows checks.
- Feature source b479694d host artifact 17971950793 verified SHA-256 111460b39a00486bead97c66e548437f5d2f9d071e045dac2710b484121f866f. Host build and uninstall passed, startup 50 ms / close 60 ms. Manual review found only first settings tab displayed icon due to JUCE trailing signed integer parsing. Fixed and strengthened tests in code ae9066d7. Do not package b479694d as final.
- [Final patch run 52098179973](https://github.com/XandMe-HX/XandMe-Equalizer/actions/runs/52098179973) in progress. The revised fixture test requires each worker output packet within a 100 ms bounded timeout; it checks functional round trips rather than claiming 10 ms latency.
- Feature-candidate build b479694d completed all build-job checks: 88 PASS lines in job log, 30.008 s synthetic, CPU 3.489%, RAM 76.94 MB, 3000 blocks, late 0; accelerated 1800 s in 183.708 s, one >=10 ms block, zero scalar new calls. Both plugin fixtures confirmed state/editor and forced crash dry fallback. Its manual UI issue was corrected in ae9066d7.
- Final patch ae9066d7 host artifact 17971109685 (SHA-256 cf40bc6e17bb80e94ef985d3f5ec42d738432c4c600774f9024f3db1980e47b3) verified. All six preference icons displayed in both themes on the actual screenshots; workspace 12 + settings 12 snapshots inspected. Host checks, preset migration and regression suites passed; uninstall JSON before/after identical; startup 44 ms, exit 49 ms. Processor AMD EPYC 9V74, 4 logical CPUs, 17,174,360,064 bytes RAM. No active hardware endpoint enumerated.

### Final 0.7.0 cloud build — verified candidate
Source `ae9066d7c8c60832e41e92b9122756d7f359867e`, [run 52098179973](https://github.com/XandMe-HX/XandMe-Equalizer/actions/runs/52098179973), build job 161092659932 SUCCESS.
- 88 PASS core log lines, CTest and host checks. Two JUCE VST3 fixtures GainPlugin / NoiseGatePlugin each completed 20 worker round trips (bounded 100 ms functional test; not plugin real-time performance), native editor confirmation and 197/202-byte state respectively, reloaded state and forced worker termination with dry fallback. Invalid fixture rejected.
- AMD EPYC 9V74, 4 logical processors, 17,174,360,064 bytes VM memory. 30.010 s synthetic audio/UI, 3000 blocks, average CPU 1.848%, peak working set 78.81 MB, zero late blocks; no device XRuns data (-1), no physical endpoints.
- 1800 s accelerated DSP in 85.9262 s; maximum block 10.7169 ms, one >=10 ms block, zero observed C++ scalar new calls. Not a no-underrun real-time pass. Latest 1800 s wall-clock pace job 161092659735 still running independently.
- Conventional internal delay 34.331 ms at 44.1 kHz / 448 samples; 19.979 ms at 48 kHz RNNoise. Driver/virtual cable and external plugins not included.
- Uninstall before/after snapshots identical. 24 captured screenshots reviewed, 6 settings tab icons corrected. Scrolling needed at 1366x768 150%; no observed overlap. App startup 44 ms, exit 49 ms.
- Artifact 17972271826 SHA-256 `a9b6e2f6929669d15e95f4a1e7b57fd88363f510ec77346820adeba563fc9b27`; unsigned installer SHA-256 `cb87df1b3051b73cbda0832549d0025677ce5e4cbedb9c726ce946de7f09853d`; host executable SHA-256 `0f1953becd8e45a116e188759594841e1ea01c2868a5d9466feb18564e46f545`. Artifact archive downloaded and extracted; host matches separately uploaded host artifact.
- Not stable: physical Realtek/IM headphone/VB-CABLE end-to-end audio and hotplug, actual OBS/ReaPlugs, RVC AI/runtime, standalone VST2, direct APO, full localization and all decorative motion effects still pending. Single-mic DSP cannot guarantee keyboard/mouse separation or acoustic echo cancellation. No installation or deletion on user's laptop. Repository currently public, main and Releases unchanged.
- Verified candidate ZIP for owner saved separately, SHA-256 `c213b0da286751e92ab1d0a6b17cc099f11a66313af46d7527da792f86b89f1c`, 16,343,989 bytes; archive integrity and included installer digest checked. No external release was created.

### Final paced 0.7.0 result
- Job 161092659735 of run 52098179973 completed successfully: 1800.01 s synthetic wall-clock DSP; maximum block time 6.7402 ms; zero blocks >=10 ms and zero observed scalar C++ new calls. This closes the preceding pending cloud test, not the hardware gate.

### 0.8.0 consolidated patch
- Local C++ monitor jitter test passed: 180,000 blocks per case at 44.1/48 kHz, +/-2000 ppm; queue 2–4. Diff whitespace check passed.
- New regression assertions cover worker busy dry fallback, local-only VST3 path, and A/B playback stop/switch mid-block. Windows execution pending; no new installer accepted until CI passes.
- Existing RNNoise/SpeexDSP and DSP kernel preserved. Plugin-reported latency is diagnostic only, not automatic delay compensation. RVC action loads an installed compatible VST3; no model, GPU runtime or voice-conversion performance verified.
- OBS Lua 5.4 controller mock passed (native chain, no-overwrite, optional stages, Speex, rollback, invalid mode, render capture rejection); this is a mock, not actual OBS audio.
- Exact source d8e3fee5fa71a349228bc6ea866650a502857201 [run 52162620778](https://github.com/XandMe-HX/XandMe-Equalizer/actions/runs/52162620778): Windows headless DSP build and CTest passed. Host build and real-time paced synthetic test still in progress at this checkpoint.
- Initial 0.8 host executable compiled and generated all 24 screenshots; UI regression step failed after snapshot capture. Host artifact 17996494786 digest verified, installer/uninstaller snapshots before and after byte-identical; startup 57 ms, close 56 ms. Do not distribute this build. The A/B test left a partial silent monitor block before the independent FIFO measurement, so the follow-up explicitly resets the listener and additionally protects end-of-clip state transitions from overwriting a concurrent selection. Final Windows verification required.
- Local extracted-code C++ regression harness (uses actual Clip, Listener, Pipe, MonitorClock and monitor test expressions, with a stub JUCE callback interface only): initial source exit 71, corrected source exit 0. This proves the sequential FIFO regression and correction without claiming hardware operation or concurrent stress acceptance.
- Corrected code source 41d8c9270dbb707762605240a01861ba38fe0f02: [Windows run 52163785239](https://github.com/XandMe-HX/XandMe-Equalizer/actions/runs/52163785239) started. Final host/plug-in artifacts and paced test are not yet accepted.
- Initial run 52162620778 job 161298854015 completed: log confirms host check exit 71 exactly. 89 PASS core log lines; accelerated 1800 s in 194.353 s, max 14.3544 ms, one block >=10 ms, zero observed scalar C++ new calls (not a real-time pass). Both GainPlugin and NoiseGatePlugin fixture tests passed isolated scan, 20 worker round trips each, native editor, 197/202 bytes saved state, forced termination and dry fallback; malformed fixture rejected. Corrected source uses the identical worker implementation, but host run must still pass before distributing.
- Manual review of initial 0.8 screenshots found a stale 0.7.0 footer despite 0.8.0 executable metadata. Centralized desktop version strings from CMake and passed the same version to NSIS; production version now appears in CMakeLists.txt only. Compiler string-macro test and A/B harness passed locally; CMake is unavailable on the Linux scratch host, so actual Windows CMake/NSIS verification remains mandatory.
- A/B-corrected source 41d8c927, run 52163785239: host build/test/package step SUCCESS. Artifact 17998236278 downloaded; SHA-256 f0cfa04d2ce5a9783aa38fd467bcd3b7bc31bb8cc533b2914f28955440f23eb6 matched. UI results include A/B, live monitor, raw/filtered routing, 128-frame carry, session/preset, layout, theme, undo/redo, OBS route rejection. Startup 52 ms, clean exit 36 ms; before/after uninstall snapshots byte-identical. VM AMD EPYC 9V45, 4 logical CPUs, 17,174,360,064 bytes RAM; zero active endpoints. Internal delay 19.979 ms at 48 kHz and 34.331 ms at 44.1 kHz, excluding hardware/virtual cable/external plugins. This intermediate artifact still has the old footer label and is not distributed.
- Final source a4527e3901d729eb5fbbf278f77f0d08f2798efe (CMake version consistency): [Windows run 52164507311](https://github.com/XandMe-HX/XandMe-Equalizer/actions/runs/52164507311) started. No final installer accepted yet. Remaining physical audio, actual external Rea/RVC and standalone VST2, APO, full localization and decorative motion requirements remain open.

### 0.9.0 Direct Mic lab
- Verified upstream blob hashes locally, generated new CLSID A6DC49DB-8FF2-45BC-B227-E40CD9978894 and separate XandMeEqualizer/MicPlugin folder. Upstream DSP untouched; its actual production behavior is not verified by local source tests.
- Local g++ C++20 tests passed for 44.1/48 kHz ring wrap, clean mic reading, 4-block prime, processed signal, stale publisher and invalid header disable; local protocol test only. Added Windows isolated upstream testhost integration and CI.
- Direct route is experimental and requires a separately provisioned APO; no installer enables it. Host never feeds post-APO samples into DSP, and no desktop capture is used. Host worker uses existing DSP, not a rewritten equalizer.
- Windows VM tests cannot establish endpoint attachment, driver effects, OS signature acceptance or actual no-underrun end-to-end. 30 ms requested APO lead plus RNNoise/pipeline/device delays may exceed 50 ms. Do not claim target reached.
- Final 0.8.0 run 52164507311 now fully green: 89 PASS, 30.002 s synthetic CPU 1.445%, RAM 79.22 MB, 3000 blocks, no late blocks. Accelerated 1800 s maximum 8.9522 ms, zero late; paced 1800 s in 1800 s, maximum 5.7098 ms, zero late and scalar C++ new. Both JUCE fixtures and uninstall passed. These are baseline, not 0.9 performance.
- 0.9 source 0031d75ea35ddf48d7fe4f26c8e1b3de769f1f51 [run 52240819415](https://github.com/XandMe-HX/XandMe-Equalizer/actions/runs/52240819415), directmic job 161549635480 SUCCESS: the actual namespaced GPL APO DLL in upstream testhost passed both 44.1 and 48 kHz, two concurrent recording instances, 500 blocks each per instance, 299/300 host bridge blocks. Processed value .25 and raw .125 after host close passed verification; second writer refused. Artifact 18027692110; uploaded SHA256 165890e03982dac2e93cf3f069714b42100337252aac48c471d26ab8972b396a. This is no endpoint registration or signed APO package; do not install it on a physical microphone. Host build and paced DSP still running.
- Follow-up lab test measures deterministic-noise correlation/delay and kills the writer process to check heartbeat fallback; generated GPL source now carries a dated modification notice. Windows execution pending, no claim of measured delay until result.
- Expanded lab source 9de32606d6bf90fe80ede5ff37bf7d48a6063622 [run 52241229319](https://github.com/XandMe-HX/XandMe-Equalizer/actions/runs/52241229319), job 161550943303 SUCCESS: the actual APO DLL recovered raw deterministic noise after forced writer termination, measured lab ring delay 30.00 ms, correlation 1.000. Both sample rates/two recorder instances still passed. Artifact 18026963798 SHA256 ac4e382a0e0c5568c10940a6680da6e8ca129140fc0138d5112d479f11c873d9. Does not include physical WASAPI, RNNoise or plugins.
- Host adapter small follow-up: tolerate up to 50 ms publisher timestamp ahead of concurrent read, as pinned upstream does; reset the existing resampler on publisher generation changes. Local C++ regression passed, Windows exact-source CI pending.
- Exact source 7156876e3d1a995fcee4076a173c0a9a6a4af5d5 [run 52241510987](https://github.com/XandMe-HX/XandMe-Equalizer/actions/runs/52241510987), directmic job 161551823189 SUCCESS: 44.1/48 kHz, two simultaneous recorders, 299/299 direct blocks, 30.00 ms transport, correlation 1.000, forced writer exit restored dry audio. Artifact 18028651409, SHA256 0282ec07815603548cadad6d2915e59006599a09aa296bc632feb8ffac3a2f17. Production endpoint remains untested. Host and paced jobs pending at this checkpoint.
- Follow-up UI status invalidates only the status pill when ready/active changes and displays the live state in the status dialog. No unrelated DSP change. Windows verification pending.
- Final UI-status checkpoint f5069fd57d15779f0083389ac9aa8590d93246a5, [run 52242007348](https://github.com/XandMe-HX/XandMe-Equalizer/actions/runs/52242007348). Local protocol and source hash verification repeated successfully. Windows run in progress; no stable release, installer or endpoint registration accepted.

### Final 0.9 source f5069fd5, run 52242007348
- All three jobs completed successfully. CTest 2/2; host visual checks, A/B, monitoring and clean uninstall passed in VM; startup 47 ms, exit 49 ms. 30.004 s synthetic: average CPU 3.593%, peak RAM 77.05 MB, 3000 blocks, no late blocks. Accelerated 1800 s had 1 block >=10 ms; paced 1800.01 s had 2 blocks >=10 ms (max 13.5162 ms), zero observed scalar new calls. Therefore the strict no-late-block gate is NOT satisfied even though CI returned success. Actual hardware xruns unavailable.
- Actual isolated APO lab test passed at 44.1 and 48 kHz, two simultaneous instances, 30 ms ring delay/correlation 1.000, forced writer termination reverted to dry. No signed package or endpoint binding.
- 28 Dec follow-up, remote authorized Windows device reports offline. No audio capture, registry operation, physical setup, or installed user files modified.
- New follow-up tests: native animation math, UI visual checks, read-only VM inventory and pinned upstream RVC VST3 native editor compatibility (no runtime/model). Pending CI. AI inference, real model quality, and end-to-end delay remain unverified.

- Follow-up source abd9772985b6d47adbec1e6e2cbf2c11517eb09a, [Windows run 52287504108](https://github.com/XandMe-HX/XandMe-Equalizer/actions/runs/52287504108). Local C++20 motion curve test passed: bounded offset, zero/one boundaries, monotonic alpha, invalid zero-size fallback. Windows compatibility test pending; do not publish as stable.

### Run 52287504108 completion
- Host compile, installer, clean uninstall, close, visual and sample VST3 checks passed. Actual RVC upstream VST3 compiled and the existing verification reached return code 26 (state OR native editor). No inference model/runtime. The test did not report enough diagnostic detail; new code now splits state and editor results, reports state size and worker status, and refuses generic-editor substitution. The deadline for native editor creation is bounded at five seconds.
- Exact paced job 161702568723 passed 1800.01 s, max 7.0256 ms, zero >=10 ms and zero observed scalar C++ new calls. Synthetic, not device underruns.
- Exact isolated APO job 161702568196 passed two streams at both sample rates, abrupt writer failure and 30.00 ms lab ring transport.
- Next change: actual NSIS staging/promotion/rollback (test-only failure injection never bundled in dist), refusal for unknown files, running-app close on update. Windows tests pending. No actual signed APO package, endpoint registration, or physical acceptance.

- Upgrade/RVC checkpoint e95d815616ac8a518c894750ec69b2507e80567b, [run 52294164650](https://github.com/XandMe-HX/XandMe-Equalizer/actions/runs/52294164650), isolated directmic job 161724767100 SUCCESS: both sample rates, two instances, fail-dry, 30.00 ms correlation 1.000. Local DirectMicWire tests and candidate release gate (strict exit 1) passed. Installer transaction and RVC native editor exact-source Windows checks are running; do not claim pass until completed.
