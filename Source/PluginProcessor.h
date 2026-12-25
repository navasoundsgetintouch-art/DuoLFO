#pragma once
#include <JuceHeader.h>

class DuoLFOAudioProcessor final : public juce::AudioProcessor
{
public:
    DuoLFOAudioProcessor();
    ~DuoLFOAudioProcessor() override = default;
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void setTestLoopPlaying(bool shouldPlay) noexcept { testLoopPlaying.store(shouldPlay); }
    bool isTestLoopPlaying() const noexcept { return testLoopPlaying.load(); }
    bool hasTestLoop() const noexcept { return testLoop.getNumSamples() > 0; }
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Duo LFO"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioProcessorValueTreeState parameters;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    double currentSampleRate = 44100.0;
    double phase1 = 0.0, phase2 = 0.0, previousPhase1 = 0.0, previousPhase2 = 0.0;
    float held1 = 0.0f, held2 = 0.0f;
    juce::Random random;
    juce::AudioBuffer<float> testLoop;
    std::atomic<bool> testLoopPlaying { false };
    int testLoopPosition = 0;
    static float waveform(int shape, double phase, float held);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DuoLFOAudioProcessor)
};

