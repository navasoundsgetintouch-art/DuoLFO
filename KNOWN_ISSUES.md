# Known Issues / Verification Status
1. Standalone test-loop startup regression is not confirmed fixed. Initial test-loop build compiled, but first Standalone launch crashed. Original code used createReaderFor(&stream, false) with a stack-owned stream. Source changed to heap-allocated MemoryInputStream and createReaderFor(stream, true). Subsequent rebuild/relaunch status was not conclusively confirmed.
2. Audible test-loop output has not been independently monitored. Confirm PLAY starts sound, STOP stops sound, playback loops cleanly, button matches actual playback, and selected device/stereo output work.
3. VST3 MIDI routing in FL Studio is not fully validated. Test host routing explicitly.
4. smoothing APVTS parameter is declared but not applied. Implement meaningfully or remove/deprecate carefully.
5. Original CMake hardcodes JUCE path.
6. No Git history. Original project is not a Git repository. Initialize Git in a new copy and commit a baseline before changes.
7. Previous Release build generated VST3 and Standalone artifacts, but this does not verify current source or audible playback after the last stream ownership fix.
