#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

/** Presets de fábrica y de usuario. Solo se usa desde el hilo de la interfaz. */
class PresetManager
{
public:
    explicit PresetManager (juce::AudioProcessorValueTreeState& s) : state (s) {}

    static int numFactory();
    static juce::String factoryName (int index);
    void loadFactory (int index);
    void restoreDefaults();
    bool saveUser (const juce::File& file);
    bool loadUser (const juce::File& file);
    static juce::File userFolder();
    juce::String currentName() const { return state.state.getProperty ("presetName", "Default").toString(); }
    juce::File currentFile() const { return juce::File (state.state.getProperty ("presetFile", "").toString()); }

private:
    void set (const juce::String& id, float value);
    void setName (const juce::String& name, const juce::String& path = {});
    juce::AudioProcessorValueTreeState& state;
};
