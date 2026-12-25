#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>
#include "BinaryData.h"

namespace
{
    constexpr double twoPi = juce::MathConstants<double>::twoPi;
    juce::AudioParameterFloatAttributes unit(const juce::String& suffix)
    {
        return juce::AudioParameterFloatAttributes().withLabel(suffix);
    }
}

DuoLFOAudioProcessor::DuoLFOAudioProcessor()
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "PARAMETERS", createParameterLayout())
{
    auto* stream = new juce::MemoryInputStream(BinaryData::BW_Dreams_Vol_2_PL_Freeze_Gm_wav, (size_t) BinaryData::BW_Dreams_Vol_2_PL_Freeze_Gm_wavSize, false);
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatReader> reader(wav.createReaderFor(stream, true));
    if (reader != nullptr && reader->lengthInSamples > 0)
    {
        const int channels = (int) juce::jmin((unsigned int) 2, reader->numChannels);
        const int samples = (int) reader->lengthInSamples;
        testLoop.setSize(channels, samples);
        reader->read(&testLoop, 0, samples, 0, true, true);
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout DuoLFOAudioProcessor::createParameterLayout()
{
    using Float = juce::AudioParameterFloat;
    using Choice = juce::AudioParameterChoice;
    juce::AudioProcessorValueTreeState::ParameterLayout p;
    const juce::StringArray waves { "Sine", "Triangle", "Saw", "Reverse Saw", "Square", "Sample & Hold" };
    p.add(std::make_unique<Float>("lfo1Rate", "LFO 1 Rate", juce::NormalisableRange<float>(0.01f, 20.0f, 0.001f, 0.45f), 2.0f, unit("Hz")));
    p.add(std::make_unique<Float>("lfo1Depth", "LFO 1 Depth", juce::NormalisableRange<float>(0.0f, 1.0f), 1.0f, unit("%")));
    p.add(std::make_unique<Float>("lfo1Phase", "LFO 1 Phase", juce::NormalisableRange<float>(0.0f, 360.0f), 0.0f, unit("deg")));
    p.add(std::make_unique<Choice>("lfo1Wave", "LFO 1 Waveform", waves, 0));
    p.add(std::make_unique<Float>("lfo2Rate", "LFO 2 Rate", juce::NormalisableRange<float>(0.01f, 10.0f, 0.001f, 0.45f), 0.20f, unit("Hz")));
    p.add(std::make_unique<Float>("lfo2Amount", "LFO 2 Rate Mod", juce::NormalisableRange<float>(0.0f, 4.0f), 1.0f, unit("oct")));
    p.add(std::make_unique<Float>("lfo2Phase", "LFO 2 Phase", juce::NormalisableRange<float>(0.0f, 360.0f), 0.0f, unit("deg")));
    p.add(std::make_unique<Choice>("lfo2Wave", "LFO 2 Waveform", waves, 0));
    p.add(std::make_unique<Float>("ccNumber", "MIDI CC", 1.0f, 119.0f, 1.0f));
    p.add(std::make_unique<Float>("midiChannel", "MIDI Channel", 1.0f, 16.0f, 1.0f));
    p.add(std::make_unique<Float>("smoothing", "Output Smoothing", juce::NormalisableRange<float>(0.0f, 100.0f), 0.0f, unit("%")));
    return p;
}

void DuoLFOAudioProcessor::prepareToPlay(double sampleRate, int)
{
    currentSampleRate = juce::jmax(1.0, sampleRate);
    phase1 = phase2 = previousPhase1 = previousPhase2 = 0.0;
    held1 = held2 = 0.0f;
}

bool DuoLFOAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();
    return in == out && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

float DuoLFOAudioProcessor::waveform(int shape, double phase, float held)
{
    const float p = static_cast<float>(phase);
    switch (shape)
    {
        case 1: return 1.0f - 4.0f * std::abs(p - 0.5f);
        case 2: return 2.0f * p - 1.0f;
        case 3: return 1.0f - 2.0f * p;
        case 4: return p < 0.5f ? 1.0f : -1.0f;
        case 5: return held;
        default: return std::sin(static_cast<float>(twoPi * phase));
    }
}

void DuoLFOAudioProcessor::processBlock(juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    midi.clear(); // This is a MIDI-generating audio effect; incoming audio passes through untouched.
    if (wrapperType == wrapperType_Standalone && testLoopPlaying.load() && testLoop.getNumSamples() > 0)
    {
        const int channels = juce::jmin(audio.getNumChannels(), testLoop.getNumChannels());
        const int total = testLoop.getNumSamples();
        for (int i = 0; i < audio.getNumSamples(); ++i)
        {
            for (int ch = 0; ch < channels; ++ch)
                audio.addSample(ch, i, testLoop.getSample(ch, testLoopPosition) * 0.8f);
            if (++testLoopPosition >= total) testLoopPosition = 0;
        }
    }

    const auto get = [this](const char* id) { return parameters.getRawParameterValue(id)->load(); };
    const float rate1 = get("lfo1Rate");
    const float depth1 = get("lfo1Depth");
    const double phaseOffset1 = get("lfo1Phase") / 360.0;
    const int wave1 = static_cast<int>(get("lfo1Wave"));
    const float rate2 = get("lfo2Rate");
    const float amount2 = get("lfo2Amount");
    const double phaseOffset2 = get("lfo2Phase") / 360.0;
    const int wave2 = static_cast<int>(get("lfo2Wave"));
    const int cc = juce::jlimit(1, 119, juce::roundToInt(get("ccNumber")));
    const int channel = juce::jlimit(1, 16, juce::roundToInt(get("midiChannel")));

    int lastSent = -1;
    const int n = audio.getNumSamples();
    for (int i = 0; i < n; ++i)
    {
        const double p2 = std::fmod(phase2 + phaseOffset2, 1.0);
        if (phase2 < previousPhase2) held2 = random.nextFloat() * 2.0f - 1.0f;
        const float modulator = waveform(wave2, p2, held2);
        const double effectiveRate1 = juce::jlimit(0.001, 100.0, static_cast<double>(rate1) * std::exp2(static_cast<double>(modulator * amount2)));
        const double p1 = std::fmod(phase1 + phaseOffset1, 1.0);
        if (phase1 < previousPhase1) held1 = random.nextFloat() * 2.0f - 1.0f;
        const float mainValue = waveform(wave1, p1, held1);

        if ((i & 15) == 0)
        {
            const float normalized = juce::jlimit(0.0f, 1.0f, 0.5f + 0.5f * mainValue * depth1);
            const int value = juce::jlimit(0, 127, juce::roundToInt(normalized * 127.0f));
            if (value != lastSent)
            {
                midi.addEvent(juce::MidiMessage::controllerEvent(channel, cc, value), i);
                lastSent = value;
            }
        }

        previousPhase1 = phase1;
        previousPhase2 = phase2;
        phase1 += effectiveRate1 / currentSampleRate;
        phase2 += static_cast<double>(rate2) / currentSampleRate;
        if (phase1 >= 1.0) phase1 -= std::floor(phase1);
        if (phase2 >= 1.0) phase2 -= std::floor(phase2);
    }
}

juce::AudioProcessorEditor* DuoLFOAudioProcessor::createEditor() { return new DuoLFOAudioProcessorEditor(*this); }

void DuoLFOAudioProcessor::getStateInformation(juce::MemoryBlock& dest)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, dest);
}

void DuoLFOAudioProcessor::setStateInformation(const void* data, int size)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, size));
    if (xml != nullptr && xml->hasTagName(parameters.state.getType()))
        parameters.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DuoLFOAudioProcessor();
}










