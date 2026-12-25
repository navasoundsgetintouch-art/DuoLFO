# Duo LFO — Technical Specification

## Architecture
JUCE AudioProcessor, stereo input/output, VST3 + Standalone. NEEDS_MIDI_INPUT FALSE, NEEDS_MIDI_OUTPUT TRUE, IS_MIDI_EFFECT FALSE. Intended as an audio-effect wrapper that emits MIDI CC. Normal VST3 audio should pass through unchanged. processBlock currently clears incoming MIDI before generating its own CC events. Exactly two LFOs, no general modulation matrix.

## LFO 1 — Main modulation
- lfo1Rate: 0.01–20 Hz, default 2 Hz, skew 0.45.
- lfo1Depth: 0–1, default 1.
- lfo1Phase: 0–360 degrees, default 0.
- lfo1Wave: Sine default.
Wave choices in order: Sine, Triangle, Saw, Reverse Saw, Square, Sample & Hold.
Map bipolar waveform to CC: normalized = clamp(0.5 + 0.5 * waveform * depth, 0, 1); CC = round(normalized * 127). Current code checks every 16 samples and emits if the quantized value differs from the last value sent in the current block.

## LFO 2 — LFO 1 rate modulator
- lfo2Rate: 0.01–10 Hz, default 0.20 Hz, skew 0.45.
- lfo2Amount: 0–4 octaves, default 1 octave.
- lfo2Phase: 0–360 degrees, default 0.
- lfo2Wave: same six shapes, Sine default.
Exponential rate modulation: effectiveRate1 = clamp(baseRate1 * 2^(lfo2WaveValue * lfo2Amount), 0.001, 100 Hz). LFO 2 does not send a second MIDI destination.

## MIDI
- ccNumber: 1–119.
- midiChannel: 1–16.
- smoothing: 0–100%, currently declared but not used in DSP.
In FL Studio route generated MIDI output to a target instrument/plugin. Confirm the host exposes MIDI output from this VST3 effect; compilation alone does not prove routing.

## Standalone audition loop
Embedded file: BW_Dreams_Vol_2_PL_Freeze_Gm.wav, compiled via juce_add_binary_data. Standalone UI has PLAY TEST LOOP / STOP TEST LOOP. Processor adds WAV at 0.8 gain only when wrapperType_Standalone. VST3 must never play or inject this WAV into DAW audio. Verify standalone buffer initialization/mixing semantics and avoid unintended input summing.

## UI
CubeUI-inspired dark navy/charcoal base, layered cards, clear hierarchy, shadows/depth, accent colors. Exactly two LFO cards. LFO 1 is main modulation/MIDI CC; LFO 2 controls LFO 1 rate. Test button only in Standalone.

## State
APVTS state is serialized to XML binary and restored. Preserve parameter IDs for automation/preset compatibility.

## DSP expectations
processBlock must be real-time safe: no allocation, locks, I/O, or UI calls. Verify Sample & Hold at phase wrap and high rates, robust phase accumulation, parameter smoothing, sample-accurate MIDI offsets and sensible event density. Keep VST3 audio pass-through transparent. Test mono/stereo, block sizes, sample rates, transport, automation, and state recall.

Files: Source/PluginProcessor.h/.cpp; Source/PluginEditor.h/.cpp; CMakeLists.txt; TestAssets/BW_Dreams_Vol_2_PL_Freeze_Gm.wav.
