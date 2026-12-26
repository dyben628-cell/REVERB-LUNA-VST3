#pragma once
#include "PluginProcessor.h"

class LunaLook : public juce::LookAndFeel_V4
{
public:
    LunaLook();
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool, bool) override;
};

/** Lienzo fijo de 700x350; el editor lo escala al redimensionar. */
class LunaPanel : public juce::Component, private juce::Timer
{
public:
    explicit LunaPanel (ReverbLunaProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Knob { juce::Slider slider; juce::Label label;
                  std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> link; };
    void timerCallback() override;
    void refreshName();
    void chooseFile (bool save);

    ReverbLunaProcessor& proc;
    juce::OwnedArray<Knob> knobs;
    juce::ComboBox mode, sync, preset;
    juce::TextButton save { "Guardar" }, saveAs { "Como..." }, load { "Cargar" }, reset { "Reset" };
    juce::ToggleButton power { "ON / OFF" }, freeze { "FREEZE" }, protect { "PROTECT" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modeLink, syncLink;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> powerLink, freezeLink, protectLink;
    std::unique_ptr<juce::FileChooser> chooser;
    float inBar = 0, outBar = 0, wetBar = 0, history[40] {};
    int clipHold = 0;
};

class ReverbLunaEditor : public juce::AudioProcessorEditor
{
public:
    explicit ReverbLunaEditor (ReverbLunaProcessor&);
    ~ReverbLunaEditor() override;
    void resized() override;
private:
    LunaLook look;
    LunaPanel panel;
};
