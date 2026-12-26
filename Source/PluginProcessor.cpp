#include "PluginProcessor.h"
#include "PluginEditor.h"

using Layout = juce::AudioProcessorValueTreeState::ParameterLayout;

Layout ReverbLunaProcessor::createLayout()
{
    Layout layout;
    auto add = [&] (const char* id, const char* name, float lo, float hi, float def,
                    const juce::String& unit, int decimals, float centre = 0.0f)
    {
        juce::NormalisableRange<float> range (lo, hi);
        if (centre > 0.0f) range.setSkewForCentre (centre);
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, name, range, def,
            juce::AudioParameterFloatAttributes()
                .withLabel (unit)
                .withStringFromValueFunction ([unit, decimals] (float v, int)
                    { return (decimals == 0 ? juce::String (juce::roundToInt (v)) : juce::String (v, decimals)) + " " + unit; })
                .withValueFromStringFunction ([] (const juce::String& s) { return s.getFloatValue(); })));
    };
    add ("mix",        "Mix",               0, 100, 30, "%", 0);
    add ("predelay",   "Pre-Delay",         0, 250, 20, "ms", 0, 60);
    add ("decay",      "Decay",             0.1f, 20, 2.5f, "s", 2, 2.5f);
    add ("damping",    "High Damping",      0, 100, 50, "%", 0);
    add ("tone",       "Tone",              0, 100, 50, "%", 0);
    add ("width",      "Width",             0, 200, 100, "%", 0);
    add ("size",       "Size",              0, 100, 50, "%", 0);
    add ("diffusion",  "Diffusion",         0, 100, 70, "%", 0);
    add ("early",      "Early Reflections", 0, 100, 50, "%", 0);
    add ("level",      "Reverb Level",      -60, 12, 0, "dB", 1, -12);
    add ("lowcut",     "Low Cut",           20, 1000, 120, "Hz", 0, 180);
    add ("highcut",    "High Cut",          1000, 20000, 12000, "Hz", 0, 6000);
    add ("inlowcut",   "Input Low Cut",     20, 500, 80, "Hz", 0, 120);
    add ("inhighcut",  "Input High Cut",    2000, 20000, 16000, "Hz", 0, 8000);
    add ("modulation", "Modulation",        0, 100, 30, "%", 0);
    add ("depth",      "Stereo Depth",      0, 100, 100, "%", 0);
    add ("tail",       "Tail Level",        0, 100, 100, "%", 0);
    add ("ducking",    "Ducking",           0, 100, 0, "%", 0);

    juce::StringArray modes;
    for (int i = 0; i < luna::kNumModes; ++i) modes.add (luna::getMode (i).name);
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "mode", 1 }, "Mode", modes, 3));
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "sync", 1 }, "Pre-Delay Sync",
                    juce::StringArray { "ms", "Negra 1/4", "Corchea 1/8", "Semicorchea 1/16" }, 0));
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "freeze", 1 }, "Freeze", false));
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "bypass", 1 }, "Bypass", false));
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "protect", 1 }, "Clip Protect", true));
    return layout;
}

ReverbLunaProcessor::ReverbLunaProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "ReverbLuna", createLayout()),
      presets (apvts)
{
}

luna::Params ReverbLunaProcessor::readParams (double bpm) const
{
    luna::Params p;
    p.mode = (int) value ("mode");
    p.mix = value ("mix") * 0.01f;
    const int sync = (int) value ("sync");
    const float beats[] = { 0.0f, 1.0f, 0.5f, 0.25f };
    p.preDelayMs = sync == 0 ? value ("predelay") : (float) (60000.0 / bpm) * beats[juce::jlimit (0, 3, sync)];
    p.decay = value ("decay");
    p.damping = value ("damping") * 0.01f;
    p.tone = value ("tone") * 0.01f;
    p.width = value ("width") * 0.01f;
    p.size = value ("size") * 0.01f;
    p.diffusion = value ("diffusion") * 0.01f;
    p.early = value ("early") * 0.01f;
    p.levelDb = value ("level");
    p.lowCut = value ("lowcut");
    p.highCut = value ("highcut");
    p.inLowCut = value ("inlowcut");
    p.inHighCut = value ("inhighcut");
    p.modulation = value ("modulation") * 0.01f;
    p.depth = value ("depth") * 0.01f;
    p.tail = value ("tail") * 0.01f;
    p.ducking = value ("ducking") * 0.01f;
    p.freeze = value ("freeze") > 0.5f;
    p.bypass = value ("bypass") > 0.5f;
    p.protect = value ("protect") > 0.5f;
    return p;
}

void ReverbLunaProcessor::prepareToPlay (double sampleRate, int)
{
    engine.setParams (readParams (lastBpm));
    engine.prepare (sampleRate);
    setLatencySamples (0);
}

bool ReverbLunaProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    const auto mono = juce::AudioChannelSet::mono(), stereo = juce::AudioChannelSet::stereo();
    return (in == mono && (out == mono || out == stereo)) || (in == stereo && out == stereo);
}

void ReverbLunaProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples(), outs = getTotalNumOutputChannels();
    if (n == 0 || buffer.getNumChannels() == 0) return;
    if (getTotalNumInputChannels() == 1 && outs == 2)
        buffer.copyFrom (1, 0, buffer, 0, 0, n);

    if (auto* head = getPlayHead())
        if (auto pos = head->getPosition())
            if (auto bpm = pos->getBpm())
                if (*bpm > 1.0) lastBpm = *bpm;

    engine.setParams (readParams (lastBpm));
    const auto lv = engine.process (buffer.getWritePointer (0),
                                    outs > 1 ? buffer.getWritePointer (1) : nullptr, n);
    meterIn.store (juce::jmax (meterIn.load(), lv.in));
    meterOut.store (juce::jmax (meterOut.load(), lv.out));
    meterWet.store (juce::jmax (meterWet.load(), lv.wet));
    if (lv.clip) clipped.store (true);
}

double ReverbLunaProcessor::getTailLengthSeconds() const
{
    return value ("freeze") > 0.5f ? 60.0 : (double) value ("decay") + 1.5;
}

void ReverbLunaProcessor::getStateInformation (juce::MemoryBlock& data)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, data);
}

void ReverbLunaProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* ReverbLunaProcessor::createEditor() { return new ReverbLunaEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ReverbLunaProcessor(); }
