# Cross-app DSP arbitration preview

Equalizer acquires the session-local Windows named mutex `Local\\XandMe.AudioDSP.v1` on its control thread before starting the audio device. It releases it after stopping the callbacks and destroying its DSP. Lumi uses the same mutex only while applying its own DSP; if busy, it runs raw ASR on the physical input instead. No mutex wait or IPC occurs in the real-time callback. No audio, credentials or user data are transported by the mutex.

The first active Equalizer stream keeps priority once running. A new Equalizer start during a short Lumi DSP block returns a retry message. A new instance always creates fresh DSP state after abandonment. This is not a unified audio service, shared RVC inference, a virtual microphone, an APO or a mixer. It does not assert that the physical microphone has already been processed. With both applications active, Lumi may hear raw speech while Equalizer applies effects to its independent output. Maintain separate source and output routing. Windows physical hardware validation is still required.


## Optional processed mic consumption by Companion

Companion has a separately confirmed primary VB-CABLE input mode; only Equalizer should write into primary CABLE Input. CABLE-A/B remain reserved for RVC/AI and are not accepted as Companion mic input. The label check is not source authentication. Standalone physical mic retains its default behavior; Direct Mic APO and a shared audio service are not delivered by this path.

## Diagnostic summary

Run `python tools/rvc/summarize_resources.py simultaneous.jsonl` after collecting simultaneous diagnostics. Reports CPU p95 and peak, RSS growth signal, missing samples and adapter-wide NVIDIA metrics; no measurement means null, not zero. Review trends at steady workload; a rising RSS signal alone is not a memory leak diagnosis. CI includes a two-process diagnostic smoke test and synthetic GPU/long-run trend fixtures.
