# Sumber dan lisensi

Versi build dikunci di CMake. Tautan berikut diperiksa saat penyusunan proyek.

- [JUCE 8.0.14, komit 2cdfca8](https://github.com/juce-framework/JUCE/tree/2cdfca8feb300fb424002ba2c2751569e5bacb64) dan [lisensi](https://github.com/juce-framework/JUCE/blob/8.0.14/LICENSE.md). Jalur AGPLv3 untuk pengembangan pribadi. Tidak menganggap pemilik punya lisensi komersial. Sebelum membagikan hasil ke orang lain, penuhi lisensi yang berlaku termasuk penyediaan source terkait atau pilih lisensi komersial yang sesuai. Repo privat sendiri tidak memenuhi kewajiban distribusi ke pihak luar.
- [WASAPI Microsoft](https://learn.microsoft.com/en-us/windows/win32/coreaudio/wasapi) dan [implementasi Windows JUCE](https://github.com/juce-framework/JUCE/blob/8.0.14/modules/juce_audio_devices/native/juce_WASAPI_windows.cpp). Perangkat mode shared 48 kHz. [WM_HOTKEY](https://learn.microsoft.com/en-us/windows/win32/inputdev/wm-hotkey), [Run per pengguna](https://learn.microsoft.com/en-us/windows/win32/setupapi/run-and-runonce-registry-keys).
- [VST3 Steinberg](https://github.com/steinbergmedia/vst3sdk) dan [lisensi SDK yang dibawa JUCE](https://github.com/juce-framework/JUCE/blob/8.0.14/modules/juce_audio_processors_headless/format_types/VST3_SDK/LICENSE.txt) MIT. VST adalah merek Steinberg. VST2 dimatikan. Lisensi setiap plugin tetap milik pembuatnya.
- [GainPluginDemo](https://github.com/juce-framework/JUCE/blob/8.0.14/examples/Plugins/GainPluginDemo.h) dan [NoiseGatePluginDemo](https://github.com/juce-framework/JUCE/blob/8.0.14/examples/Plugins/NoiseGatePluginDemo.h) contoh JUCE berlisensi ISC, dikompilasi hanya untuk pengujian. Tidak disertakan dalam instalasi.
- [Xiph RNNoise](https://github.com/xiph/rnnoise/tree/70f1d256acd4b34a572f999a05c87bf00b67730d) BSD 3-Clause, lihat [COPYING](https://github.com/xiph/rnnoise/blob/70f1d256acd4b34a572f999a05c87bf00b67730d/COPYING). Sumber mengikuti Makefile.am. Bobot dari media.xiph.org diperiksa SHA-256 sesuai model_version. Tidak ada pengunduhan model saat aplikasi berjalan. [Klarifikasi Xiph tentang bobot](https://github.com/xiph/rnnoise/issues/284#issuecomment-7873150126). Proyek ini memakai BSD-3-Clause untuk kode dan bobot.
- [VB-CABLE](https://vb-audio.com/Cable/) donationware terpisah. Tidak disertakan, dipasang, diubah, atau dihapus aplikasi. Izin distribusinya tidak diasumsikan.
- [OBS Studio](https://obsproject.com/kb/noise-suppression-filter) dan [filter compressor](https://obsproject.com/kb/compressor-filter) untuk perilaku dan istilah. Tidak menyalin kode OBS.
- [Audio EQ Cookbook](https://www.w3.org/TR/audio-eq-cookbook/) untuk peaking, notch, high-pass. Perhitungan biquad ditulis ulang di C++.
- [NSIS](https://nsis.sourceforge.io/License), [mode pengguna](https://nsis.sourceforge.io/Reference/RequestExecutionLevel). Lisensi zlib/libpng untuk inti. Installer hanya memakai fitur standar dan kompresi zlib, tanpa plugin eksternal tambahan. [CMake](https://cmake.org/licensing/) BSD 3-Clause sebagai alat build.
- Logo XandMe dari pemilik. Hak atas merek tidak dipindahkan. Tanpa koleksi ikon atau fon pihak ketiga.
- [XRun dan latensi JUCE](https://docs.juce.com/master/classjuce_1_1AudioIODevice.html) dan [GetStreamLatency](https://learn.microsoft.com/en-us/windows/win32/api/audioclient/nf-audioclient-iaudioclient-getstreamlatency). Latensi yang dilaporkan driver dan jeda DSP internal harus dibedakan dari latensi ujung ke ujung.
- [GitHub CLI Releases](https://cli.github.com/manual/gh_release_create), [izin token Actions](https://docs.github.com/en/actions/security-for-github-actions/security-guides/automatic-token-authentication). Runner verifikasi tidak menyimpan kredensial Git.

- [Pemilihan instruksi CPU di RNNoise](https://github.com/xiph/rnnoise/tree/70f1d256acd4b34a572f999a05c87bf00b67730d/src/x86) dan [jalur vektor Xiph](https://github.com/xiph/rnnoise/blob/70f1d256acd4b34a572f999a05c87bf00b67730d/src/vec_avx.h). Dukungan SSE4.1 dan AVX2 dibatasi pada unit kompilasi masing-masing. Jalur C tersedia sebagai cadangan.

- [Windows GetMixFormat](https://learn.microsoft.com/en-us/windows/win32/api/audioclient/nf-audioclient-iaudioclient-getmixformat), [GetDevicePeriod](https://learn.microsoft.com/en-us/windows/win32/api/audioclient/nf-audioclient-iaudioclient-getdeviceperiod), [interpolasi JUCE](https://github.com/juce-framework/JUCE/blob/8.0.14/modules/juce_audio_basics/utilities/juce_GenericInterpolator.h). Konversi ke dan dari frame RNNoise memakai WindowedSincInterpolator yang disediakan JUCE.

## Perubahan 0.2

- [Unslop](https://github.com/heydamir/unslop) sebagai referensi audit desain. Tidak menjalankan pemasang atau mengambil kode UI dari proyek tersebut. Kontrol digambar oleh aplikasi dengan [JUCE LookAndFeel](https://docs.juce.com/master/classjuce_1_1LookAndFeel__V4.html).
- [Preferensi animasi Windows](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-systemparametersinfow), [JUCE AlertWindow](https://docs.juce.com/master/classjuce_1_1AlertWindow.html), [JSON](https://docs.juce.com/master/classjuce_1_1JSON.html) dan [var](https://docs.juce.com/master/classjuce_1_1var.html) untuk gerak, konfirmasi dan impor data.
- [OBS Audio Mixer](https://obsproject.com/kb/audio-mixer-guide), [OBS VST 2.x](https://obsproject.com/kb/vst-2-x-plugin-filter), [ReaPlugs](https://www.reaper.fm/reaplugs/). ReaPlugs tidak disertakan. Tidak ada pemuat VST2 ataupun modul OBS dalam program.
- Referensi parameter [gain](https://github.com/obsproject/obs-studio/blob/master/plugins/obs-filters/gain-filter.c), [kompresor](https://github.com/obsproject/obs-studio/blob/master/plugins/obs-filters/compressor-filter.c), [peredaman derau](https://github.com/obsproject/obs-studio/blob/master/plugins/obs-filters/noise-suppress-filter.c) OBS. Pengurai buatan proyek hanya membaca sebagian atribut dari JSON dan membatasi nilainya.
- [IAudioCaptureClient::GetBuffer](https://learn.microsoft.com/en-us/windows/win32/api/audioclient/nf-audioclient-iaudiocaptureclient-getbuffer) dan [flag paket WASAPI](https://learn.microsoft.com/en-us/windows/win32/api/audioclient/ne-audioclient-_audclnt_bufferflags) untuk menafsirkan peringatan diskontinuitas. Penyebab pastinya tidak diketahui dari penghitung saja.
- [Paket artefak GitHub Actions](https://docs.github.com/en/rest/actions/artifacts#download-an-artifact) dan [git bundle](https://git-scm.com/docs/git-bundle) untuk memeriksa integritas arsip serta mengambil riwayat tanpa menyimpan kredensial.
- [JUCE Graphics](https://docs.juce.com/master/classjuce_1_1Graphics.html) dan [skala fisik konteks grafis](https://docs.juce.com/master/classjuce_1_1LowLevelGraphicsContext.html) untuk menyimpan gambar kisi dan respons menurut skala layar. [Inisialisasi RNNoise](https://github.com/xiph/rnnoise/blob/70f1d256acd4b34a572f999a05c87bf00b67730d/src/denoise.c) untuk pemanasan dengan state sementara di luar callback.

## Pendamping OBS 33.0.3

- [Kode resmi obs-filters](https://github.com/obsproject/obs-studio/tree/33.0.3/plugins/obs-filters) untuk ID, setelan, EQ tiga band dan segmen RNNoise 10 ms.
- [Kode resmi obs-vst](https://github.com/obsproject/obs-studio/blob/33.0.3/plugins/obs-vst/obs-vst.cpp) untuk daftar DLL, kondisi plugin dan tombol editor.
- [Penyusunan filter dan callback libobs](https://github.com/obsproject/obs-studio/blob/33.0.3/libobs/obs-source.c) dan [API skrip OBS](https://docs.obsproject.com/scripting).
- Skrip pendamping karya proyek dirilis dengan GPL-2.0-or-later. OBS, ReaPlugs, SDK VST2 dan VB-CABLE tidak didistribusikan bersama installer. Pengolahan mandiri XandMe menggunakan JUCE dan RNNoise. Mode skrip menggunakan filter serta antarmuka plugin milik OBS di proses OBS.


## Cloud revision 27 December 2026
- [Microsoft: Deploying Audio Processing Objects](https://learn.microsoft.com/en-us/windows-hardware/drivers/dashboard/deploying-audio-processing-objects): system-wide user-mode effects are driver-package components, not a plain WASAPI application's replacement microphone. Windows 11 APO packaging requires AudioProcessingObject INF class. No APO or Realtek modifications in this candidate.
- [Microsoft: Endpoint ID Strings](https://learn.microsoft.com/en-us/windows/win32/coreaudio/endpoint-id-strings): endpoint IDs distinguish identical friendly names. Windows 11 24H2 stable IDs may persist across driver updates. The candidate adds a small read-only accessor to the pinned JUCE WASAPI source at configure time (cmake/WASAPIEndpoint.cmake). It uses the source’s existing paired names/IDs arrays instead of matching independently by friendly name. No driver changes; not the 24H2 stable property.
- [Microsoft: WASAPI Loopback Recording](https://learn.microsoft.com/en-gb/windows/win32/coreaudio/loopback-recording): render loopback captures playback, not microphone isolation. Not used as the microphone input.

- [OBS 33.0.3 obs-filters source](https://github.com/obsproject/obs-studio/tree/33.0.3/plugins/obs-filters): optional native Speex and RNNoise from noise-suppress-filter.c, upward compressor from expander-filter.c, gate from noise-gate-filter.c, polarity from invert-audio-polarity.c, three-band EQ from eq-filter.c. Controller passes settings to native registered filter IDs; no OBS internal DSP copied into XandMe.

## Cloud 0.6.0
- SpeexDSP 1.2.1: https://github.com/xiph/speexdsp/tree/1b28a0f61bc31162979e1f26f3981fc3637095c8 (BSD-style COPYING packaged). Uses the Xiph preprocessor API, not copied OBS glue or an exact OBS DSP implementation.
- OBS noise suppression guide: https://obsproject.com/kb/noise-suppression-filter

## 0.7.0 isolated VST3
- Microsoft Win32: CreateFileMapping / MapViewOfFile (pagefile-backed shared memory), Job Objects and JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE. Host uses bounded x64 lock-free atomic exchange, worker uses ordinary process privileges (not a security sandbox).
- [Microsoft Job Objects](https://learn.microsoft.com/en-us/windows/win32/procthread/job-objects), [Creating Named Shared Memory](https://learn.microsoft.com/en-us/windows/win32/memory/creating-named-shared-memory).
- [RVC Realtime VST official guide](https://github.com/RVC-Project/Retrieval-based-Voice-Conversion-WebUI/blob/main/RVCRealtimeVST/README.en.md): optional external VST3 (not bundled or verified). Third-party editor uses WebView2; XandMe itself remains native. External runtime, licensed voice model, hardware and latency require separate tests.

### 0.8.0
- JUCE AudioProcessor latency API: https://docs.juce.com/master/classjuce_1_1AudioProcessor.html (getLatencySamples; reported latency not measured end-to-end).
- RVC project's own VST guide: https://github.com/RVC-Project/Retrieval-based-Voice-Conversion-WebUI/blob/main/RVCRealtimeVST/README.en.md (external installation; not bundled).
- OBS VST host source: https://github.com/obsproject/obs-studio/tree/master/plugins/obs-vst (external OBS bridge; no standalone VST2 SDK added).

## 0.9 Direct Mic
- Onion Board upstream commit ce710deb73896186b8c9a1c9b2027d0968f4de26: https://github.com/Onion-Alien/onion-board/tree/ce710deb73896186b8c9a1c9b2027d0968f4de26
- Exact GPL-3.0 source and license in third_party/onion-board; obmic.cpp blob 66295fbb56bf43081db75f97f282be8c37dc3428, testhost.cpp blob 10d151d34aeb78b0da5e2ff5407bb8b116805a50. Build-time namespace and CLSID changes only, no DSP algorithm modifications; not an endorsed Onion Board release. See tools/prepare_directmic.py.
- Protocol source engine/mic/directmic.py and engine/mic/micring.py (ring layout, clean mic, replace mode, clock sync and fail-dry).
- Microsoft APO design https://learn.microsoft.com/windows-hardware/drivers/audio/implementing-audio-processing-objects ; APOProcess requirements https://learn.microsoft.com/windows/win32/api/audioenginebaseapo/nf-audioenginebaseapo-iaudioprocessingobjectrt-apoprocess ; Windows 11 deployment https://learn.microsoft.com/windows-hardware/drivers/dashboard/deploying-audio-processing-objects . Production signing and endpoint attachment remain a distinct gate.

## Follow-up: supported APO and RVC
- Microsoft, Implementing Audio Processing Objects: https://learn.microsoft.com/en-us/windows-hardware/drivers/audio/implementing-audio-processing-objects — Windows componentized registration uses a driver-specific PnP APO child and extension INF; an arbitrary global CLSID is not a supported replacement for OEM effects.
- Microsoft APO architecture and HLK: https://learn.microsoft.com/en-us/windows-hardware/drivers/audio/audio-processing-object-architecture — third-party effects, certification and discovery tests. Production package requires endpoint/device compatibility, reviewed signing and rollback.
- RVC official pinned upstream commit 18fe9fc8e820b9845cdfdb3b20409f5f4b17113c (MIT root license): https://github.com/RVC-Project/Retrieval-based-Voice-Conversion-WebUI/tree/18fe9fc8e820b9845cdfdb3b20409f5f4b17113c/RVCRealtimeVST . Its C++ VST3 uses a distinct Python inference worker; runtime and model are not provided by the plugin source. CI builds only its VST3 target, does not publish third-party binaries, and checks host interoperability without inference. Upstream dependency preparation checks locked submodule versions; third-party dependencies and model licenses require separate review before distribution.

- Onion Board pinned administrator code: https://github.com/Onion-Alien/onion-board/blob/ce710deb73896186b8c9a1c9b2027d0968f4de26/engine/mic/micadmin.py — audited registry snapshots, per-endpoint effect selection, ACLs, audio service restart and recovery. Its global registration is not the Windows 11 componentized model; no direct reuse of privileged mutations. See packaging/PRODUCTION-APO.md.
