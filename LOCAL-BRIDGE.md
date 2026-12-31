# XandMe local processed microphone bridge (preview)
 
Both apps remain separate. This is an optional local transport to Companion ASR only, not a microphone driver or an APO.
 
1. Start Equalizer with physical mic; cable can remain empty.
2. In Companion select the desired private output first, then enable Mic Equalizer langsung and click Pair Equalizer. Confirm and copy the temporary port:token.
3. In Equalizer Settings choose Pair Lumi (local), paste the code, confirm.
4. In Companion choose speaker identification Off (processed audio cannot reliably authenticate a speaker), start conversation and use the normal wake word. Companion skips a second DSP pass.
5. Stop the mic or use Emergency Stop to stop polling. Equalizer only sends after a valid receiver heartbeat; it stops sending within one second of the last acknowledgement. Stop pairing from Equalizer Settings or stop Equalizer audio to close the sender. New pairing requires a new code.

Protocol: IPv4 loopback only, ephemeral receiver port, random 128-bit pairing token; HELLO/ACK and 10 ms mono signed PCM16 48 kHz packets with little-endian sequence. Only the local producer endpoint and token are accepted. The receiver discards buffered audio after inactivity and drops old/duplicate packets, resets VAD on gaps. The sender uses a bounded SPSC queue and non-audio thread; no socket operations on the DSP callback. No audio is written to disk by the bridge. Usual Companion conversation storage preferences still apply. The token is an opt-in local capability, not cryptographic encryption or protection against a privileged malicious local process. Do not share the code or record anyone without permission.

Tests: local socket fixtures, protocol byte-layout checks, browser PCM-to-VAD simulation, HTTP origin and confirmation. Windows native sender/Companion actual physical microphone latency and interoperability still need a hardware test. Direct Mic to Discord/OBS without VB-CABLE remains unimplemented; neither driver nor APO registration is modified.
