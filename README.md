# Duo LFO — AI Developer Handoff
Snapshot: 2026-12-25. Original project: C:\AudioDev\DuoLFO.
Plugin: Duo LFO | AudioDev | bundle com.audiodev.duolfo.
Plugin codes: manufacturer AuDv, plugin DuLf.
Windows x64, JUCE, C++17, CMake. Formats: VST3 and Standalone. Target DAW: FL Studio.

Included: four C++ source files, original CMakeLists, embedded WAV, technical specification, known issues, and a ready-to-paste next-AI prompt.

PRODUCT INTENT
Exactly TWO LFOs. LFO 1 is the main modulation source and emits MIDI CC. LFO 2 is a second oscillator whose only modulation destination is the RATE of LFO 1. It must genuinely change LFO 1 cycle speed over time. Do not turn this into a generic modulation matrix or add extra LFOs.

VISUAL DIRECTION
Earlier CubeUI-inspired dark premium panels, clear waveform displays, prominent rate controls, polished spacing and depth. Keep the two-card composition.

BUILD
JUCE is not bundled. Original PC JUCE path: C:\AudioDev\JUCE\juce-framework-JUCE-ae9ad0d
The original CMakeLists hardcodes that path. Change the add_subdirectory JUCE path if building elsewhere.
Configure: cmake -S . -B Build -DCMAKE_BUILD_TYPE=Release
Build: cmake --build Build --config Release --target DuoLFO_VST3 DuoLFO_Standalone --parallel 4
Expected artifacts:
Build/DuoLFO_artefacts/Release/VST3/Duo LFO.vst3
Build/DuoLFO_artefacts/Release/Standalone/Duo LFO.exe

Do not download another JUCE copy or large dependencies without permission.

IMPORTANT VERIFICATION NOTE
A previous Release build generated both formats, but the first Standalone launch after adding the embedded WAV crashed. Source was changed so WavAudioFormat::createReaderFor(stream, true) owns a heap-allocated MemoryInputStream. The subsequent rebuild/relaunch status was not conclusively confirmed. Rebuild from THIS source, launch Standalone, test PLAY TEST LOOP audibly, and only then mark fixed.

Original project has no Git repository. Make a safety copy or initialize Git before substantial edits. Do not overwrite or delete the original project/backups.
