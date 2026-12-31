# Resource and Direct Mic verification (preview)

## Adaptive resources (Companion)
Select Profil beban → Adaptif. On each chat request, Windows physical memory availability is read through GlobalMemoryStatusEx. Low (less than 2 GiB available or 15% free) uses Eco, skips new semantic embedding and releases the chat model after this response. Critical (less than 768 MiB or 6% free) also limits context to 2048 and output to 96 tokens. The configured model is never replaced automatically. Existing saved memory remains available via lexical retrieval. Idle cleanup after 60 seconds when RAM pressure persists; after 300 seconds otherwise; cleanup never interrupts a locked model. This does not trim other processes or force Windows to purge memory. Unknown metrics leave the profile unchanged.

Active history compaction retains original recent turns and extracts query-relevant excerpts from omitted active turns within the existing byte limit. It does not run a separate LLM or create a durable summary of the entire archive. It is keyword-based extractive compaction; saved semantic embeddings remain independent.

## Simultaneous diagnostic (both applications)
Optional, local-only script. Install psutil in a diagnostic environment, not the audio callback/runtime. Select the actual process IDs for Companion backend, Equalizer and optionally Ollama/model worker. NVIDIA metrics obtained from nvidia-smi are adapter-wide, not assigned to individual applications. Missing or unsupported metrics appear as null. CPU values are normalized to total logical CPU capacity. No recording, upload or system setting changes.

    python -m pip install psutil
    python tools/measure_resources.py --pid 1234 --pid 5678 --seconds 1800 --output simultaneous.jsonl

For Equalizer, the script is in tools/rvc. Output must not already exist. Run for baseline idle, Equalizer alone, Companion alone, both together, both plus game, with identical devices/settings. Compare RAM trends and CPU/GPU/VRAM, RVC dropped/stale/underflow and average/worst inference time. Do not treat an unavailable GPU metric as zero. Capture end-to-end audio dropout/latency separately at 44.1 and 48 kHz. No actual microphone or GPU was tested in the Linux smoke test.

## Direct Mic APO
The isolated C++ contract tests accept only authenticated transport's physical capture/processed-mic roles, matching generation and sequence, finite samples and bounded 480-frame blocks. Dry fallback is permitted only outside explicit private-voice mode; invalid/foreign inputs are muted. The source tag in this test is not authentication, and there is no IPC, COM APO registration, driver, or Windows endpoint change here. Never install this header as an APO.

Upstream reviewed: Onion Board GPL-3.0, obmic.cpp Git blob 9b46b26d23b3cafa1ef7eef3d3ad26ff23e82b05, micadmin.py 121dcc85844acc52a95804b4a9549198975bdb38 and build_directmic.py 9646119662dd147ca1068e6f122382fba4b7d4be. See https://github.com/Onion-Alien/onion-board/blob/main/docs/CODE.md and Microsoft https://learn.microsoft.com/en-us/windows-hardware/drivers/audio/audio-processing-object-architecture. No upstream source copied into the isolated contract. The upstream project processes a shared ring with separate readers and preserves original OEM effects. A production integration needs a compatible license review, unique identity, authenticated transport, generation handling for each reader, preserved OEM effect and transactional rollback, actual Windows installation and physical endpoint test. VB-CABLE remains optional for local monitoring; Discord routing without it is not implemented yet.

## External skill review
Pinned text blobs for Superpowers TDD (46838cc9e893c06259e3bdad0fc2425b36242f15), Humanizer (d96f09988c566db5e7eb7fbdcaaae5692c9535e8) and Clipwing real-sfx (ce9f01fb88031b4f25565cbb6d1e748fd0342c66) were checked against the catalog and inspected as reference material. No arbitrary skill scripts installed/executed. This is provenance checking and partial review, not a SkillSpector pass. Real-SFX is a separate video workflow and needs authorized libraries.
