# Liquid Aurora — Bento layout

XandMe EQ retains its native JUCE window and existing DSP. The wide layout places the EQ graph and band controls on the left, the effect chain on the right, device controls in grouped cards, and the three meters in the footer. Compact layouts stack the main panels and preserve scrollable filter access. Cards reuse existing theme colours and glass-inspired paint; no new rendering timer or audio callback work.

The native UI snapshot regression checks panel containment and non-overlap at 1366x768 and 1920x1080, 100%, 125%, 150% scaling, in both themes. Independent geometry checks cover the minimum window size. Actual Windows build and runtime audio/hardware tests are separate from geometry checks.
