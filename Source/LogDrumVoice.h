#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <atomic>
#include <cmath>

// ---------------------------------------------------------------------------
//  MBK TRACK Bass - moteur Log Drum
//  Sinus + chute de pitch (le "pop" du log drum) + harmonique boisee courte
//  + sub + click de bruit + saturation + filtre low-pass avec enveloppe.
// ---------------------------------------------------------------------------
class LogDrumSound : public juce::SynthesiserSound
{
public:
    bool appliesToNote (int) override    { return true; }
    bool appliesToChannel (int) override { return true; }
};

class LogDrumVoice : public juce::SynthesiserVoice
{
public:
    LogDrumVoice (juce::AudioProcessorValueTreeState& s, std::atomic<float>& lastFreqRef)
        : apvts (s), lastFreq (lastFreqRef) {}

    bool canPlaySound (juce::SynthesiserSound* s) override
    {
        return dynamic_cast<LogDrumSound*> (s) != nullptr;
    }

    void setCurrentPlaybackSampleRate (double sr) override
    {
        juce::SynthesiserVoice::setCurrentPlaybackSampleRate (sr);
        if (sr > 0.0)
        {
            adsr.setSampleRate (sr);
            juce::dsp::ProcessSpec spec { sr, 512, 1 };
            filter.prepare (spec);
            filter.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
        }
    }

    void startNote (int midiNote, float velocity, juce::SynthesiserSound*, int pitchWheel) override
    {
        targetFreq = (float) juce::MidiMessage::getMidiNoteInHertz (midiNote);
        const float glideMs = param ("glide");
        const float previous = lastFreq.load();
        currentFreq = (glideMs > 0.5f && previous > 0.0f) ? previous : targetFreq;
        lastFreq.store (targetFreq);

        vel = velocity;
        bend = ((float) pitchWheel - 8192.0f) / 8192.0f * 2.0f;

        pEnv = 1.0f; o2Env = 1.0f; clickEnv = 1.0f; fEnv = 1.0f;
        phase1 = phase2 = phaseSub = 0.0;
        clickLP = 0.0f;

        adsr.setParameters ({ param ("attack") * 0.001f, param ("decay") * 0.001f,
                              param ("sustain"), param ("release") * 0.001f });
        adsr.noteOn();
        filter.reset();
    }

    void stopNote (float, bool allowTailOff) override
    {
        if (allowTailOff)
            adsr.noteOff();
        else
        {
            adsr.reset();
            clearCurrentNote();
        }
    }

    void pitchWheelMoved (int v) override { bend = ((float) v - 8192.0f) / 8192.0f * 2.0f; }
    void controllerMoved (int, int) override {}

    void renderNextBlock (juce::AudioBuffer<float>& out, int startSample, int numSamples) override
    {
        if (! isVoiceActive())
            return;

        const double sr = getSampleRate();
        if (sr <= 0.0) return;

        const float tune     = param ("tune");
        const float pAmt     = param ("pitchAmt");
        const float pTime    = juce::jmax (0.1f, param ("pitchTime"));
        const float glideMs  = param ("glide");
        const float lfoRate  = param ("lfoRate");
        const float lfoDepth = param ("lfoDepth");
        const float velSens  = param ("velSens");
        const float body     = param ("body");
        const float ratio    = param ("ratio");
        const float sub      = param ("sub");
        const float click    = param ("click");
        const float clickTn  = param ("clickTone");
        const float drive    = param ("drive");
        const float cutoff   = param ("cutoff");
        const float reso     = param ("reso");
        const float fenvAmt  = param ("fenv");
        const float gain     = param ("gain");
        const float decayMs  = param ("decay");

        adsr.setParameters ({ param ("attack") * 0.001f, decayMs * 0.001f,
                              param ("sustain"), param ("release") * 0.001f });
        filter.setResonance (reso);

        const float pDecay     = std::exp (-1.0f / (pTime * 0.001f * (float) sr));
        const float o2Decay    = std::exp (-1.0f / (0.12f * (float) sr));
        const float clickDecay = std::exp (-1.0f / (0.004f * (float) sr));
        const float fDecay     = std::exp (-1.0f / (juce::jmax (10.0f, decayMs * 0.5f) * 0.001f * (float) sr));
        const float gCoef      = glideMs <= 0.5f ? 1.0f : 1.0f - std::exp (-1.0f / (glideMs * 0.001f * (float) sr));
        const float clickA     = 0.03f + 0.97f * clickTn * clickTn;
        const float lfoInc     = juce::MathConstants<float>::twoPi * lfoRate / (float) sr;
        const float velGain    = (1.0f - velSens) + velSens * vel;
        const float driveK     = 1.0f + drive * 10.0f;
        const float driveNorm  = 1.0f / std::tanh (driveK);
        const double twoPi     = juce::MathConstants<double>::twoPi;

        for (int i = 0; i < numSamples; ++i)
        {
            const float env = adsr.getNextSample();
            if (! adsr.isActive())
            {
                clearCurrentNote();
                break;
            }

            currentFreq += (targetFreq - currentFreq) * gCoef;
            pEnv *= pDecay; o2Env *= o2Decay; clickEnv *= clickDecay; fEnv *= fDecay;

            lfoPhase += lfoInc;
            if (lfoPhase > juce::MathConstants<float>::twoPi) lfoPhase -= juce::MathConstants<float>::twoPi;

            const float semis = tune + pAmt * pEnv + lfoDepth * std::sin (lfoPhase) + bend;
            const double f = (double) currentFreq * std::exp2 ((double) semis / 12.0);

            phase1   += f / sr;               phase1   -= std::floor (phase1);
            phase2   += f * ratio / sr;       phase2   -= std::floor (phase2);
            phaseSub += f * 0.5 / sr;         phaseSub -= std::floor (phaseSub);

            float x = (float) std::sin (twoPi * phase1)
                    + body * o2Env * (float) std::sin (twoPi * phase2)
                    + sub * (float) std::sin (twoPi * phaseSub);

            const float n = rng.nextFloat() * 2.0f - 1.0f;
            clickLP += clickA * (n - clickLP);
            x += click * clickEnv * clickLP * 3.0f;

            x *= 0.6f;
            const float shaped = std::tanh (driveK * x) * driveNorm;
            x = x * (1.0f - drive) + shaped * drive;

            if ((i & 7) == 0)
            {
                float cf = cutoff * std::exp2 (fenvAmt * fEnv * 5.0f);
                cf = juce::jlimit (20.0f, 0.45f * (float) sr, cf);
                filter.setCutoffFrequency (cf);
            }
            x = filter.processSample (0, x);

            x *= env * velGain * gain;
            x = juce::jlimit (-1.0f, 1.0f, x);

            for (int ch = 0; ch < out.getNumChannels(); ++ch)
                out.addSample (ch, startSample + i, x);
        }
    }

private:
    float param (const char* id) const { return apvts.getRawParameterValue (id)->load(); }

    juce::AudioProcessorValueTreeState& apvts;
    std::atomic<float>& lastFreq;

    juce::ADSR adsr;
    juce::dsp::StateVariableTPTFilter<float> filter;
    juce::Random rng;

    float targetFreq = 110.0f, currentFreq = 110.0f, vel = 1.0f, bend = 0.0f;
    float pEnv = 1.0f, o2Env = 1.0f, clickEnv = 1.0f, fEnv = 1.0f, clickLP = 0.0f, lfoPhase = 0.0f;
    double phase1 = 0.0, phase2 = 0.0, phaseSub = 0.0;
};
