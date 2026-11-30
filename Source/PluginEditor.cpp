#include "PluginEditor.h"
#include <BinaryData.h>

static const juce::Colour accent (0xff00dcff);

MBKEditor::MBKEditor (MBKProcessor& p)
    : AudioProcessorEditor (&p), proc (p),
      keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    // L'ordre = disposition : 7 boutons par ligne
    addKnob ("tune", "Tune");        addKnob ("pitchAmt", "Pitch Drop"); addKnob ("pitchTime", "Drop Time");
    addKnob ("glide", "Glide");      addKnob ("lfoRate", "LFO Rate");    addKnob ("lfoDepth", "LFO Depth");
    addKnob ("velSens", "Velocity");

    addKnob ("attack", "Attack");    addKnob ("decay", "Decay");         addKnob ("sustain", "Sustain");
    addKnob ("release", "Release");  addKnob ("body", "Body");           addKnob ("ratio", "Ratio");
    addKnob ("gain", "Gain");

    addKnob ("click", "Click");      addKnob ("clickTone", "Click Tone"); addKnob ("drive", "Drive");
    addKnob ("sub", "Sub");          addKnob ("cutoff", "Cutoff");       addKnob ("reso", "Reso");
    addKnob ("fenv", "Filter Env");

    keyboard.setKeyWidth (26.0f);
    keyboard.setLowestVisibleKey (36);
    keyboard.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, accent.withAlpha (0.7f));
    keyboard.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, accent.withAlpha (0.3f));
    addAndMakeVisible (keyboard);

    logo = juce::ImageFileFormat::loadFrom (BinaryData::logo_png, (size_t) BinaryData::logo_pngSize);

    setSize (780, 600);
}

void MBKEditor::addKnob (const juce::String& id, const juce::String& text)
{
    auto k = std::make_unique<Knob>();
    k->slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k->slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 16);
    k->slider.setColour (juce::Slider::rotarySliderFillColourId, accent);
    k->slider.setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xff2a3050));
    k->slider.setColour (juce::Slider::thumbColourId, juce::Colours::white);
    k->slider.setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
    k->slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    k->slider.setDoubleClickReturnValue (true, proc.apvts.getParameter (id)->convertFrom0to1 (
                                                   proc.apvts.getParameter (id)->getDefaultValue()));

    k->label.setText (text, juce::dontSendNotification);
    k->label.setJustificationType (juce::Justification::centred);
    k->label.setColour (juce::Label::textColourId, juce::Colour (0xffb8c0e0));
    k->label.setFont (juce::FontOptions (13.0f));

    k->attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        proc.apvts, id, k->slider);

    addAndMakeVisible (k->slider);
    addAndMakeVisible (k->label);
    knobs.push_back (std::move (k));
}

void MBKEditor::paint (juce::Graphics& g)
{
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff0b0e1a), 0.0f, 0.0f,
                                             juce::Colour (0xff1c1145), (float) getWidth(), (float) getHeight(), false));
    g.fillAll();

    if (logo.isValid())
        g.drawImage (logo, juce::Rectangle<float> (20.0f, 12.0f, 52.0f, 52.0f));

    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (26.0f, juce::Font::bold));
    g.drawText ("MBK TRACK Bass", 84, 10, 400, 32, juce::Justification::left);
    g.setColour (accent);
    g.setFont (juce::FontOptions (13.0f));
    g.drawText ("LOG DRUM  -  AMAPIANO / AFRO", 86, 40, 400, 20, juce::Justification::left);

    const char* titles[] = { "PITCH  /  MOD", "AMP  /  BODY", "CLICK  /  DRIVE  /  FILTER" };
    for (int r = 0; r < 3; ++r)
    {
        const int y = 80 + r * 135;
        g.setColour (accent.withAlpha (0.8f));
        g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
        g.drawText (titles[r], 20, y, 300, 16, juce::Justification::left);
        g.setColour (juce::Colours::white.withAlpha (0.12f));
        g.drawLine (20.0f, (float) y + 18.0f, (float) getWidth() - 20.0f, (float) y + 18.0f);
    }
}

void MBKEditor::resized()
{
    const int cw = (getWidth() - 40) / cols;
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        const int row = (int) i / cols, col = (int) i % cols;
        const int x = 20 + col * cw, y = 80 + row * 135 + 22;
        knobs[i]->label.setBounds (x, y, cw, 16);
        knobs[i]->slider.setBounds (x + 8, y + 16, cw - 16, 92);
    }
    keyboard.setBounds (20, 495, getWidth() - 40, 90);
}
