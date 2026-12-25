You are taking over Duo LFO, a JUCE/C++17 VST3 + Standalone plugin. Read README.md, TECHNICAL_SPEC.md, KNOWN_ISSUES.md, CMakeLists.txt, and all four Source files before changes.

REQUIREMENTS
- Exactly TWO LFOs.
- LFO 1 is the main modulation oscillator and emits MIDI CC.
- LFO 2 modulates ONLY the RATE of LFO 1. This relationship must work continuously in real time.
- Six shapes: Sine, Triangle, Saw, Reverse Saw, Square, Sample & Hold.
- Main LFO: rate, depth, phase, waveform. Rate modulator: rate, amount in octaves, phase, waveform.
- Configurable MIDI CC number and MIDI channel.
- VST3 audio is transparent pass-through; never mix the test WAV into VST3.
- Standalone has PLAY TEST LOOP / STOP TEST LOOP using embedded WAV.
- Keep premium CubeUI-inspired dark two-card UI. Do not restore four LFOs.
- Preserve APVTS parameter IDs and preset/state compatibility.

FIRST TASKS
1. Inspect source and actual build state. Do not assume previous notes prove current source works.
2. Create Git baseline or safety copy before editing.
3. Build both formats using local JUCE. Do not download large dependencies without explicit permission.
4. Diagnose Standalone test WAV crash. Verify reader/stream ownership and lifetime, then launch Standalone and test play/stop and audible looping.
5. Check real-time safety of processBlock.
6. Test FL Studio MIDI output routing to a target synth. Compile is not enough.
7. Report separately what is implemented, compiled, launched, audibly tested, and DAW-host tested.

DSP REVIEW
- Check phase wrap and Sample & Hold, including rates above sample rate and phase-offset behavior.
- Review exp2-based exponential rate modulation and clamp bounds; prevent denormals and zippering.
- smoothing exists but is unused. Implement or remove safely.
- MIDI output currently checks every 16 samples; review event density and sample accuracy.
- No allocation, locks, I/O, or UI calls in processBlock.
- Ensure VST3 audio pass-through remains unchanged.

Do not rewrite the product concept. Improve the existing two-stage design, preserve behavior and visual identity, and test every claimed fix.
