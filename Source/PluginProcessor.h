#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "ReverbEngine.h"
#include "PresetManager.h"

class ReverbLunaProcessor : public juce::AudioProcessor
{
public:
    ReverbLunaProcessor();

    void prepareToPlay (double sampleRate, int) override;
    void releaseResources() override {}
    void reset() override { engine.reset(); }
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Reverb Luna"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override;
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;
    juce::AudioProcessorParameter* getBypassParameter() const override { return apvts.getParameter ("bypass"); }

    juce::AudioProcessorValueTreeState apvts;
    PresetManager presets;
    std::atomic<float> meterIn { 0 }, meterOut { 0 }, meterWet { 0 };
    std::atomic<bool> clipped { false };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    luna::Params readParams (double bpm) const;
    float value (const char* id) const { return apvts.getRawParameterValue (id)->load(); }
    luna::ReverbEngine engine;
    double lastBpm = 120.0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ReverbLunaProcessor)
};
