#include "PluginEditor.h"

namespace
{
const juce::Colour bg { 12, 16, 27 };
const juce::Colour panel { 23, 30, 47 };
const juce::Colour panel2 { 29, 38, 58 };
const juce::Colour muted { 135, 151, 178 };

void styleRotary(juce::Slider& s, juce::Colour tint, bool large = false)
{
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, large ? 76 : 64, large ? 20 : 18);
    s.setColour(juce::Slider::rotarySliderFillColourId, tint);
    s.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(65, 78, 101));
    s.setColour(juce::Slider::thumbColourId, juce::Colours::white);
    s.setColour(juce::Slider::textBoxTextColourId, juce::Colours::white);
    s.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(15, 21, 34));
    s.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
}

void styleLabel(juce::Label& label, const juce::String& text, float size = 9.5f)
{
    label.setText(text, juce::dontSendNotification);
    label.setFont(juce::Font(size, juce::Font::bold));
    label.setColour(juce::Label::textColourId, muted);
    label.setJustificationType(juce::Justification::centredLeft);
}
}

DuoLFOAudioProcessorEditor::LFOCard::LFOCard(DuoLFOAudioProcessor& p,
    juce::String headingText, juce::Colour accent, juce::String rateID,
    juce::String amountID, juce::String phaseID, juce::String waveID,
    juce::String amountText)
    : state(p.parameters), tint(accent), heading(headingText)
{
    title.setText(heading, juce::dontSendNotification);
    title.setFont(juce::Font(18.0f, juce::Font::bold));
    title.setColour(juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible(title);

    styleLabel(rateLabel, "RATE");
    styleLabel(amountLabel, amountText);
    styleLabel(phaseLabel, "PHASE");
    addAndMakeVisible(rateLabel);
    addAndMakeVisible(amountLabel);
    addAndMakeVisible(phaseLabel);

    styleRotary(rate, tint, true);
    styleRotary(amount, tint);
    styleRotary(phase, juce::Colour(145, 158, 181));
    rate.setName("RATE");
    amount.setName(amountText);
    phase.setName("PHASE");
    addAndMakeVisible(rate);
    addAndMakeVisible(amount);
    addAndMakeVisible(phase);

    rateAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(state, rateID, rate);
    amountAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(state, amountID, amount);
    phaseAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(state, phaseID, phase);

    wave.addItemList({ "SINE", "TRIANGLE", "SAW", "REV SAW", "SQUARE", "S&H" }, 1);
    wave.setColour(juce::ComboBox::backgroundColourId, juce::Colour(15, 21, 34));
    wave.setColour(juce::ComboBox::textColourId, juce::Colours::white);
    wave.setColour(juce::ComboBox::outlineColourId, juce::Colour(62, 77, 99));
    addAndMakeVisible(wave);
    waveAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(state, waveID, wave);
    wave.onChange = [this] { repaint(); };
}

void DuoLFOAudioProcessorEditor::LFOCard::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat().reduced(5.0f);
    juce::Path shadow;
    shadow.addRoundedRectangle(bounds.translated(0.0f, 5.0f), 17.0f);
    juce::DropShadow(juce::Colour(0x99000000), 18, { 0, 7 }).drawForPath(g, shadow);

    g.setGradientFill(juce::ColourGradient(juce::Colour(52, 59, 76), bounds.getTopLeft(),
                                           juce::Colour(27, 33, 47), bounds.getBottomRight(), false));
    g.fillRoundedRectangle(bounds, 17.0f);
    g.setColour(tint.withAlpha(0.92f));
    g.fillRoundedRectangle(bounds.removeFromTop(3.0f), 1.5f);
    g.setColour(juce::Colour(76, 91, 116).withAlpha(0.35f));
    g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(5.5f), 17.0f, 1.0f);

    auto graph = juce::Rectangle<float>(132.0f, 48.0f, (float)getWidth() - 158.0f, 128.0f);
    g.setColour(juce::Colour(12, 18, 30));
    g.fillRoundedRectangle(graph, 10.0f);
    g.setColour(juce::Colour(55, 69, 92));
    g.drawRoundedRectangle(graph, 10.0f, 1.0f);

    for (int i = 1; i < 4; ++i)
    {
        const float y = graph.getY() + graph.getHeight() * i / 4.0f;
        g.setColour(juce::Colour(54, 68, 88).withAlpha(0.38f));
        g.drawHorizontalLine((int)y, graph.getX() + 8.0f, graph.getRight() - 8.0f);
    }
    g.setColour(muted.withAlpha(0.45f));
    g.drawVerticalLine((int)graph.getCentreX(), graph.getY() + 7.0f, graph.getBottom() - 7.0f);

    juce::Path curve;
    const int shape = juce::jlimit(0, 5, wave.getSelectedItemIndex());
    for (int x = 0; x <= 180; ++x)
    {
        const float t = (float)x / 180.0f;
        float value = 0.0f;
        switch (shape)
        {
            case 1: value = 1.0f - 4.0f * std::abs(t - 0.5f); break;
            case 2: value = 2.0f * t - 1.0f; break;
            case 3: value = 1.0f - 2.0f * t; break;
            case 4: value = t < 0.5f ? 1.0f : -1.0f; break;
            case 5: value = std::sin(t * 6.2831853f) > 0.0f ? 0.65f : -0.65f; break;
            default: value = std::sin(t * 6.2831853f); break;
        }
        const float py = graph.getCentreY() - value * graph.getHeight() * 0.36f;
        const float px = graph.getX() + 8.0f + t * (graph.getWidth() - 16.0f);
        if (x == 0) curve.startNewSubPath(px, py); else curve.lineTo(px, py);
    }
    g.setColour(tint.withAlpha(0.18f));
    g.strokePath(curve, juce::PathStrokeType(8.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour(tint);
    g.strokePath(curve, juce::PathStrokeType(2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    g.setColour(muted);
    g.setFont(9.5f);
    g.drawText("WAVEFORM PREVIEW", graph.toNearestInt().reduced(9, 5).removeFromTop(15), juce::Justification::centredLeft);
    g.setColour(tint.withAlpha(0.9f));
    g.drawText(heading, getLocalBounds().reduced(18, 0).removeFromBottom(20), juce::Justification::centredLeft);
}

void DuoLFOAudioProcessorEditor::LFOCard::resized()
{
    title.setBounds(18, 10, 230, 28);
    wave.setBounds(getWidth() - 142, 12, 120, 25);

    rateLabel.setBounds(18, 43, 95, 14);
    rate.setBounds(8, 53, 112, 132);

    amountLabel.setBounds(20, 190, 100, 14);
    amount.setBounds(12, 202, 112, 92);

    phaseLabel.setBounds(145, 190, 80, 14);
    phase.setBounds(136, 202, 100, 92);
}

DuoLFOAudioProcessorEditor::DuoLFOAudioProcessorEditor(DuoLFOAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p),
      mainLfo(p, "01  MAIN MODULATOR", juce::Colour(92, 224, 201),
              "lfo1Rate", "lfo1Depth", "lfo1Phase", "lfo1Wave", "DEPTH"),
      rateLfo(p, "02  RATE MODULATOR", juce::Colour(145, 133, 255),
              "lfo2Rate", "lfo2Amount", "lfo2Phase", "lfo2Wave", "RATE SWING  /  OCT")
{
    setSize(980, 520);

    brand.setText("DUO LFO", juce::dontSendNotification);
    brand.setFont(juce::Font(27.0f, juce::Font::bold));
    brand.setColour(juce::Label::textColourId, juce::Colours::white);
    subtitle.setText("TWO-STAGE MODULATION  |  MIDI CC  |  FL STUDIO", juce::dontSendNotification);
    subtitle.setFont(juce::Font(10.5f, juce::Font::bold));
    subtitle.setColour(juce::Label::textColourId, muted);
    addAndMakeVisible(brand);
    addAndMakeVisible(subtitle);
    if (processor.wrapperType == juce::AudioProcessor::wrapperType_Standalone)
    {
        testLoopButton.setButtonText("PLAY TEST LOOP");
        testLoopButton.setColour(juce::TextButton::buttonColourId, juce::Colour(39, 62, 82));
        testLoopButton.setColour(juce::TextButton::buttonOnColourId, juce::Colour(34, 111, 101));
        testLoopButton.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
        testLoopButton.setClickingTogglesState(true);
        testLoopButton.setEnabled(processor.hasTestLoop());
        testLoopButton.onClick = [this]
        {
            processor.setTestLoopPlaying(testLoopButton.getToggleState());
            testLoopButton.setButtonText(testLoopButton.getToggleState() ? "STOP TEST LOOP" : "PLAY TEST LOOP");
        };
        addAndMakeVisible(testLoopButton);
    }
    addAndMakeVisible(mainLfo);
    addAndMakeVisible(rateLfo);

    outputTitle.setText("MIDI OUTPUT  /  LFO 1 TO TARGET PLUGIN", juce::dontSendNotification);
    outputTitle.setFont(juce::Font(11.0f, juce::Font::bold));
    outputTitle.setColour(juce::Label::textColourId, juce::Colour(92, 224, 201));
    styleLabel(ccLabel, "CC NUMBER");
    styleLabel(channelLabel, "MIDI CHANNEL");
    addAndMakeVisible(outputTitle);
    addAndMakeVisible(ccLabel);
    addAndMakeVisible(channelLabel);

    for (auto* s : { &ccNumber, &midiChannel })
    {
        s->setSliderStyle(juce::Slider::IncDecButtons);
        s->setTextBoxStyle(juce::Slider::TextBoxLeft, false, 54, 24);
        s->setColour(juce::Slider::textBoxTextColourId, juce::Colours::white);
        s->setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(15, 21, 34));
        s->setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        addAndMakeVisible(*s);
    }
    ccAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.parameters, "ccNumber", ccNumber);
    channelAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.parameters, "midiChannel", midiChannel);
}

void DuoLFOAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(bg);
    juce::ColourGradient gradient(juce::Colour(27, 39, 61), 0.0f, 0.0f,
                                  bg, (float)getWidth(), (float)getHeight(), false);
    g.setGradientFill(gradient);
    g.fillRect(getLocalBounds());

    g.setColour(juce::Colour(92, 224, 201).withAlpha(0.08f));
    g.fillEllipse(-180.0f, -180.0f, 470.0f, 300.0f);
    g.setColour(juce::Colour(133, 111, 255).withAlpha(0.055f));
    g.fillEllipse((float)getWidth() - 360.0f, (float)getHeight() - 250.0f, 500.0f, 350.0f);
    g.setColour(juce::Colour(75, 93, 123).withAlpha(0.45f));
    g.drawHorizontalLine(83, 24.0f, (float)getWidth() - 24.0f);

    g.setColour(muted);
    g.setFont(10.0f);
    g.drawText("MODULATION, WITH INTENTION.", 26, getHeight() - 23, 320, 15, juce::Justification::centredLeft);
    g.drawText("AUDIO PASSTHROUGH  |  ZERO INSERTION GAIN", getWidth() - 360, getHeight() - 23, 330, 15, juce::Justification::centredRight);
}

void DuoLFOAudioProcessorEditor::resized()
{
    brand.setBounds(24, 10, 270, 42);
    subtitle.setBounds(27, 49, 520, 20);
    if (testLoopButton.isVisible()) testLoopButton.setBounds(getWidth() - 210, 22, 180, 34);

    const int margin = 22;
    const int gap = 18;
    const int cardY = 92;
    const int cardH = 310;
    const int cardW = (getWidth() - margin * 2 - gap) / 2;
    mainLfo.setBounds(margin, cardY, cardW, cardH);
    rateLfo.setBounds(margin + cardW + gap, cardY, cardW, cardH);

    outputTitle.setBounds(26, 420, 270, 20);
    ccLabel.setBounds(320, 418, 85, 16);
    ccNumber.setBounds(405, 414, 100, 28);
    channelLabel.setBounds(535, 418, 100, 16);
    midiChannel.setBounds(640, 414, 100, 28);
}

