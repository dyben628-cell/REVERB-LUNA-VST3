#include "PresetManager.h"

namespace
{
    constexpr int kValues = 14;
    const char* const ids[kValues] = { "mode", "mix", "predelay", "decay", "damping", "tone", "size", "diffusion", "early", "lowcut", "highcut", "width", "modulation", "ducking" };
    struct Factory { const char* name; float v[kValues]; };
    const Factory factory[] = {
    { "Male Vocal Warm", { 7.0f, 22.0f, 28.0f, 1.8f, 60.0f, 40.0f, 45.0f, 75.0f, 45.0f, 150.0f, 9000.0f, 100.0f, 25.0f, 15.0f } },
    { "Deep Male Vocal", { 0.0f, 18.0f, 35.0f, 1.4f, 65.0f, 45.0f, 40.0f, 70.0f, 40.0f, 220.0f, 8500.0f, 90.0f, 15.0f, 15.0f } },
    { "Female Vocal Soft", { 3.0f, 24.0f, 40.0f, 2.2f, 45.0f, 52.0f, 55.0f, 80.0f, 35.0f, 200.0f, 11000.0f, 115.0f, 35.0f, 20.0f } },
    { "Romantic Ballad", { 3.0f, 28.0f, 60.0f, 3.2f, 50.0f, 46.0f, 65.0f, 80.0f, 35.0f, 180.0f, 10000.0f, 130.0f, 35.0f, 30.0f } },
    { "Bachata Vocal", { 5.0f, 20.0f, 45.0f, 1.7f, 45.0f, 52.0f, 45.0f, 75.0f, 40.0f, 200.0f, 10500.0f, 115.0f, 20.0f, 25.0f } },
    { "Modern Pop Vocal", { 5.0f, 18.0f, 70.0f, 1.5f, 35.0f, 58.0f, 40.0f, 85.0f, 30.0f, 250.0f, 13000.0f, 125.0f, 25.0f, 40.0f } },
    { "Gospel Vocal", { 4.0f, 27.0f, 45.0f, 3.0f, 50.0f, 50.0f, 60.0f, 85.0f, 40.0f, 170.0f, 11000.0f, 135.0f, 35.0f, 30.0f } },
    { "Big Hall Vocal", { 4.0f, 26.0f, 55.0f, 4.2f, 50.0f, 48.0f, 75.0f, 85.0f, 35.0f, 180.0f, 10000.0f, 140.0f, 40.0f, 35.0f } },
    { "Vocal Plate", { 5.0f, 25.0f, 30.0f, 2.0f, 40.0f, 54.0f, 50.0f, 90.0f, 25.0f, 180.0f, 12000.0f, 120.0f, 30.0f, 15.0f } },
    { "Short Vocal Ambience", { 8.0f, 20.0f, 8.0f, 0.6f, 45.0f, 52.0f, 35.0f, 65.0f, 70.0f, 160.0f, 11000.0f, 110.0f, 10.0f, 0.0f } },
    { "Merengue Vocal", { 1.0f, 17.0f, 25.0f, 0.9f, 50.0f, 55.0f, 40.0f, 70.0f, 55.0f, 240.0f, 11000.0f, 105.0f, 10.0f, 30.0f } },
    { "Salsa Vocal", { 0.0f, 19.0f, 32.0f, 1.3f, 48.0f, 54.0f, 48.0f, 72.0f, 50.0f, 220.0f, 10500.0f, 110.0f, 15.0f, 30.0f } },
    { "Latin Pop Vocal", { 5.0f, 21.0f, 62.0f, 1.8f, 38.0f, 56.0f, 48.0f, 82.0f, 35.0f, 220.0f, 12500.0f, 125.0f, 25.0f, 35.0f } },
    { "Coros y Armonias", { 4.0f, 30.0f, 35.0f, 2.8f, 55.0f, 48.0f, 65.0f, 90.0f, 35.0f, 220.0f, 9500.0f, 165.0f, 45.0f, 10.0f } },
    { "Balada Cristiana", { 3.0f, 25.0f, 65.0f, 3.5f, 52.0f, 48.0f, 68.0f, 82.0f, 35.0f, 180.0f, 10000.0f, 130.0f, 35.0f, 35.0f } },
    { "Small Room", { 1.0f, 20.0f, 8.0f, 0.5f, 50.0f, 50.0f, 40.0f, 70.0f, 60.0f, 100.0f, 12000.0f, 100.0f, 10.0f, 0.0f } },
    { "Drum Room", { 0.0f, 25.0f, 5.0f, 0.9f, 40.0f, 55.0f, 45.0f, 80.0f, 70.0f, 90.0f, 13000.0f, 110.0f, 5.0f, 0.0f } },
    { "Large Room", { 2.0f, 25.0f, 22.0f, 1.9f, 45.0f, 50.0f, 60.0f, 75.0f, 50.0f, 120.0f, 11000.0f, 115.0f, 20.0f, 0.0f } },
    { "Cathedral", { 9.0f, 30.0f, 45.0f, 8.0f, 55.0f, 45.0f, 85.0f, 90.0f, 30.0f, 120.0f, 9000.0f, 150.0f, 40.0f, 0.0f } },
    { "Guitar Spring", { 6.0f, 28.0f, 15.0f, 2.2f, 45.0f, 50.0f, 50.0f, 40.0f, 35.0f, 180.0f, 6000.0f, 90.0f, 30.0f, 0.0f } },
    { "Snare Plate", { 5.0f, 30.0f, 10.0f, 1.6f, 30.0f, 60.0f, 45.0f, 95.0f, 30.0f, 250.0f, 14000.0f, 120.0f, 15.0f, 0.0f } },
    { "Luna Infinita", { 9.0f, 45.0f, 40.0f, 14.0f, 45.0f, 45.0f, 90.0f, 95.0f, 20.0f, 150.0f, 9000.0f, 170.0f, 60.0f, 20.0f } },
    };
}

int PresetManager::numFactory() { return (int) std::size (factory); }
juce::String PresetManager::factoryName (int i) { return factory[juce::jlimit (0, numFactory() - 1, i)].name; }

void PresetManager::set (const juce::String& id, float value)
{
    if (auto* p = state.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (value));
        p->endChangeGesture();
    }
}

void PresetManager::setName (const juce::String& name, const juce::String& path)
{
    state.state.setProperty ("presetName", name, nullptr);
    state.state.setProperty ("presetFile", path, nullptr);
}

void PresetManager::restoreDefaults()
{
    for (auto* base : state.processor.getParameters())
        if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (base))
            if (p->getParameterID() != "bypass")
                set (p->getParameterID(), p->convertFrom0to1 (p->getDefaultValue()));
    setName ("Default");
}

void PresetManager::loadFactory (int index)
{
    if (index < 0 || index >= numFactory()) return;
    restoreDefaults();
    for (int i = 0; i < kValues; ++i)
        set (ids[i], factory[index].v[i]);
    setName (factory[index].name);
}

juce::File PresetManager::userFolder()
{
    auto dir = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                   .getChildFile ("Joseph Tineo/Reverb Luna/Presets");
    dir.createDirectory();
    return dir;
}

bool PresetManager::saveUser (const juce::File& file)
{
    const auto target = file.withFileExtension ("lunapreset");
    setName (target.getFileNameWithoutExtension(), target.getFullPathName());
    auto xml = state.copyState().createXml();
    return xml != nullptr && xml->writeTo (target);
}

bool PresetManager::loadUser (const juce::File& file)
{
    auto xml = juce::parseXML (file);
    if (xml == nullptr || ! xml->hasTagName (state.state.getType())) return false;
    state.replaceState (juce::ValueTree::fromXml (*xml));
    setName (file.getFileNameWithoutExtension(), file.getFullPathName());
    return true;
}
