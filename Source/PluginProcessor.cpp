#include "PluginProcessor.h"
#include "PluginEditor.h"

juce::AudioProcessorValueTreeState::ParameterLayout MBKProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // id, nom, min, max, defaut, "centre" du curseur (0 = lineaire), unite
    auto add = [&layout] (const char* id, const char* name, float lo, float hi, float def,
                          float centre, const char* unit)
    {
        juce::NormalisableRange<float> range (lo, hi);
        if (centre > 0.0f) range.setSkewForCentre (centre);
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, name, range, def,
            juce::AudioParameterFloatAttributes().withLabel (unit)));
    };

    // PITCH & MOD
    add ("tune",      "Tune",        -24.0f,   24.0f,    0.0f,   0.0f,    " st");
    add ("pitchAmt",  "Pitch Drop",    0.0f,   36.0f,    7.0f,   0.0f,    " st");
    add ("pitchTime", "Drop Time",     1.0f,  500.0f,   80.0f,  60.0f,    " ms");
    add ("glide",     "Glide",         0.0f,  500.0f,    0.0f,  80.0f,    " ms");
    add ("lfoRate",   "LFO Rate",      0.1f,   20.0f,    5.0f,   3.0f,    " Hz");
    add ("lfoDepth",  "LFO Depth",     0.0f,    2.0f,    0.0f,   0.0f,    " st");
    add ("velSens",   "Velocity",      0.0f,    1.0f,    0.7f,   0.0f,    "");

    // AMP & BODY
    add ("attack",    "Attack",        0.1f,  200.0f,    1.0f,  10.0f,    " ms");
    add ("decay",     "Decay",        20.0f, 3000.0f,  350.0f, 500.0f,    " ms");
    add ("sustain",   "Sustain",       0.0f,    1.0f,    0.0f,   0.0f,    "");
    add ("release",   "Release",      20.0f, 3000.0f,  200.0f, 400.0f,    " ms");
    add ("body",      "Body",          0.0f,    1.0f,    0.35f,  0.0f,    "");
    add ("ratio",     "Ratio",         0.5f,    6.0f,    2.0f,   0.0f,    "x");
    add ("gain",      "Gain",          0.0f,    1.5f,    0.8f,   0.0f,    "");

    // CLICK, DRIVE, FILTER
    add ("click",     "Click",         0.0f,    1.0f,    0.25f,  0.0f,    "");
    add ("clickTone", "Click Tone",    0.0f,    1.0f,    0.4f,   0.0f,    "");
    add ("drive",     "Drive",         0.0f,    1.0f,    0.35f,  0.0f,    "");
    add ("sub",       "Sub",           0.0f,    1.0f,    0.3f,   0.0f,    "");
    add ("cutoff",    "Cutoff",       40.0f, 18000.0f, 2500.0f, 1000.0f,  " Hz");
    add ("reso",      "Reso",          0.5f,   10.0f,    0.9f,   2.0f,    "");
    add ("fenv",      "Filter Env",    0.0f,    1.0f,    0.4f,   0.0f,    "");

    return layout;
}

MBKProcessor::MBKProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    synth.addSound (new LogDrumSound());
    for (int i = 0; i < 8; ++i)
        synth.addVoice (new LogDrumVoice (apvts, lastFreq));
}

void MBKProcessor::prepareToPlay (double sampleRate, int)
{
    synth.setCurrentPlaybackSampleRate (sampleRate);
}

bool MBKProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        || layouts.getMainOutputChannelSet() == juce::AudioChannelSet::mono();
}

void MBKProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    // Clavier virtuel de l'interface + MIDI externe (controleur, DAW)
    keyboardState.processNextMidiBuffer (midi, 0, buffer.getNumSamples(), true);
    synth.renderNextBlock (buffer, midi, 0, buffer.getNumSamples());
}

juce::AudioProcessorEditor* MBKProcessor::createEditor() { return new MBKEditor (*this); }

void MBKProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}

void MBKProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MBKProcessor(); }
