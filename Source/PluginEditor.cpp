#include "PluginEditor.h"

namespace
{
    const juce::Colour navy (0xff07123a), panelBlue (0xff0c2064), yellow (0xffffd21f), blue (0xff1e8cff);
    juce::Font font (float h, int style = juce::Font::bold, const juce::String& face = {})
    {
        return face.isEmpty() ? juce::Font (juce::FontOptions (h, style))
                              : juce::Font (juce::FontOptions (face, h, style));
    }
}

LunaLook::LunaLook()
{
    setColour (juce::Label::textColourId, juce::Colours::white);
    setColour (juce::Slider::textBoxTextColourId, yellow);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::ComboBox::backgroundColourId, panelBlue);
    setColour (juce::ComboBox::outlineColourId, blue);
    setColour (juce::ComboBox::arrowColourId, yellow);
    setColour (juce::PopupMenu::backgroundColourId, navy);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, blue);
    setColour (juce::TextButton::buttonColourId, panelBlue);
}

void LunaLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                 float start, float end, juce::Slider&)
{
    const auto area = juce::Rectangle<int> (x, y, w, h).toFloat();
    const float r = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f - 2.0f;
    const auto c = area.getCentre();
    const float angle = start + pos * (end - start);
    const float stroke = juce::jmax (2.5f, r * 0.14f);

    juce::Path back, lit;
    back.addCentredArc (c.x, c.y, r, r, 0, start, end, true);
    lit.addCentredArc (c.x, c.y, r, r, 0, start, angle, true);
    g.setColour (blue.withAlpha (0.55f));
    g.strokePath (back, juce::PathStrokeType (stroke));
    g.setColour (yellow);
    g.strokePath (lit, juce::PathStrokeType (stroke));

    const float k = r * 0.72f;                                   // cuerpo metálico
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffb8bcc4), c.x - k, c.y - k,
                                             juce::Colour (0xff23262d), c.x + k, c.y + k, false));
    g.fillEllipse (c.x - k, c.y - k, k * 2, k * 2);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawEllipse (c.x - k, c.y - k, k * 2, k * 2, 1.5f);

    juce::Path pointer;
    pointer.addRoundedRectangle (-1.8f, -k, 3.6f, k * 0.55f, 1.5f);
    g.setColour (yellow);
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (c.x, c.y));
}

void LunaLook::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool over, bool)
{
    const bool isPower = b.getName() == "power";
    const bool lit = isPower ? ! b.getToggleState() : b.getToggleState();   // el parámetro es "bypass"
    const auto r = b.getLocalBounds().toFloat().reduced (1);
    g.setColour (panelBlue.brighter (over ? 0.2f : 0.0f));
    g.fillRoundedRectangle (r, 6);
    g.setColour (lit ? yellow : blue);
    g.drawRoundedRectangle (r, 6, isPower ? 2.0f : 1.0f);
    g.setColour (lit ? juce::Colour (0xff6fd0ff) : juce::Colours::darkslategrey);
    g.fillEllipse (r.getX() + 7, r.getCentreY() - 4, 8, 8);
    g.setColour (juce::Colours::white);
    g.setFont (font (isPower ? 14.0f : 11.0f));
    g.drawText (b.getButtonText(), b.getLocalBounds().withTrimmedLeft (16), juce::Justification::centred);
}

LunaPanel::LunaPanel (ReverbLunaProcessor& p) : proc (p)
{
    const char* defs[][2] = {
        { "mix", "Mix" }, { "predelay", "Pre-Delay" }, { "decay", "Decay" }, { "damping", "High Damping" }, { "tone", "Tone" },
        { "size", "Size" }, { "diffusion", "Diffusion" }, { "early", "Early" }, { "tail", "Tail" }, { "level", "Level" },
        { "width", "Width" }, { "depth", "Depth" }, { "modulation", "Mod" }, { "ducking", "Duck" },
        { "lowcut", "Low Cut" }, { "highcut", "High Cut" }, { "inlowcut", "In LoCut" }, { "inhighcut", "In HiCut" } };
    for (int i = 0; i < 18; ++i)
    {
        auto* k = knobs.add (new Knob());
        const bool big = i < 5;
        k->slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k->slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, big ? 90 : 50, big ? 18 : 14);
        k->label.setText (defs[i][1], juce::dontSendNotification);
        k->label.setJustificationType (juce::Justification::centred);
        k->label.setFont (font (big ? 14.0f : 10.0f));
        k->label.setBorderSize ({});
        k->link = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, defs[i][0], k->slider);
        k->slider.setDoubleClickReturnValue (true, proc.apvts.getParameter (defs[i][0])->convertFrom0to1 (
                                                       proc.apvts.getParameter (defs[i][0])->getDefaultValue()));
        addAndMakeVisible (k->slider);
        addAndMakeVisible (k->label);
    }
    mode.addItemList (proc.apvts.getParameter ("mode")->getAllValueStrings(), 1);
    sync.addItemList (proc.apvts.getParameter ("sync")->getAllValueStrings(), 1);
    modeLink = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "mode", mode);
    syncLink = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "sync", sync);
    power.setName ("power");
    powerLink = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "bypass", power);
    freezeLink = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "freeze", freeze);
    protectLink = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "protect", protect);

    for (int i = 0; i < PresetManager::numFactory(); ++i)
        preset.addItem (PresetManager::factoryName (i), i + 1);
    preset.onChange = [this] { if (preset.getSelectedId() > 0) proc.presets.loadFactory (preset.getSelectedId() - 1); };
    save.onClick = [this]
    {
        const auto f = proc.presets.currentFile();
        if (f.existsAsFile()) proc.presets.saveUser (f); else chooseFile (true);
    };
    saveAs.onClick = [this] { chooseFile (true); };
    load.onClick = [this] { chooseFile (false); };
    reset.onClick = [this] { proc.presets.restoreDefaults(); refreshName(); };

    for (juce::Component* c : std::initializer_list<juce::Component*> {
             &mode, &sync, &preset, &save, &saveAs, &load, &reset, &power, &freeze, &protect })
        addAndMakeVisible (c);
    refreshName();
    startTimerHz (30);
}

void LunaPanel::refreshName()
{
    preset.setSelectedId (0, juce::dontSendNotification);
    preset.setTextWhenNothingSelected (proc.presets.currentName());
}

void LunaPanel::chooseFile (bool saving)
{
    chooser = std::make_unique<juce::FileChooser> (saving ? "Guardar preset" : "Cargar preset",
                                                   PresetManager::userFolder(), "*.lunapreset");
    const int flags = juce::FileBrowserComponent::canSelectFiles
                    | (saving ? juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting
                              : juce::FileBrowserComponent::openMode);
    chooser->launchAsync (flags, [safe = juce::Component::SafePointer<LunaPanel> (this), saving] (const juce::FileChooser& fc)
    {
        const auto file = fc.getResult();
        if (safe == nullptr || file == juce::File()) return;
        const bool ok = saving ? safe->proc.presets.saveUser (file) : safe->proc.presets.loadUser (file);
        if (! ok)
            juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Reverb Luna",
                                                    "No se pudo completar la operacion con el preset.");
        safe->refreshName();
    });
}

void LunaPanel::resized()
{
    for (int i = 0; i < knobs.size(); ++i)
    {
        auto& k = *knobs[i];
        if (i < 5)
        {
            const int x = 14 + i * 135;
            k.label.setBounds (x, 88, 132, 16);
            k.slider.setBounds (x, 104, 132, 88);
        }
        else
        {
            const int x = 12 + (i - 5) * 52;
            k.label.setBounds (x, 202, 52, 13);
            k.slider.setBounds (x, 215, 52, 58);
        }
    }
    mode.setBounds (60, 284, 130, 24);
    preset.setBounds (250, 284, 210, 24);
    save.setBounds (466, 284, 60, 24);
    saveAs.setBounds (530, 284, 56, 24);
    load.setBounds (590, 284, 52, 24);
    reset.setBounds (646, 284, 42, 24);
    sync.setBounds (60, 314, 130, 24);
    power.setBounds (250, 313, 130, 26);
    freeze.setBounds (390, 314, 90, 24);
    protect.setBounds (486, 314, 90, 24);
}

void LunaPanel::paint (juce::Graphics& g)
{
    g.fillAll (navy);
    g.setColour (yellow);
    g.drawRoundedRectangle (3, 3, 694, 344, 12, 4);

    for (int i = 0; i < 5; ++i)
    {
        g.setColour (panelBlue);
        g.fillRoundedRectangle (14.0f + i * 135, 85, 132, 110, 8);
        g.setColour (blue);
        g.drawRoundedRectangle (14.0f + i * 135, 85, 132, 110, 8, 1.2f);
    }

    g.setColour (yellow);
    g.setFont (font (42.0f, juce::Font::bold | juce::Font::italic, "Segoe Script"));
    g.drawText ("Reverb Luna", 170, 6, 330, 52, juce::Justification::centred);
    g.setColour (juce::Colours::white);
    g.setFont (font (14.0f, juce::Font::italic));
    g.drawText ("by Joseph Tineo", 170, 58, 330, 18, juce::Justification::centred);

    juce::Path moon;                                             // luna creciente
    moon.startNewSubPath (512, 12);
    moon.cubicTo (548, 14, 548, 68, 500, 70);
    moon.cubicTo (527, 56, 532, 30, 512, 12);
    g.setColour (yellow);
    g.fillPath (moon);

    // Visualización de la cola: historial real del nivel de reverberación
    for (int i = 0; i < 40; ++i)
    {
        const float h = history[i] * 46.0f;
        g.setColour (blue.withAlpha (0.4f + 0.6f * (float) i / 40.0f));
        g.fillRect (44.0f + i * 3.2f, 62.0f - h, 2.4f, h);
    }
    g.setColour (juce::Colours::white);
    g.setFont (font (9.0f));
    g.drawText ("COLA", 44, 64, 128, 12, juce::Justification::centred);

    auto meter = [&] (int x, float v, const char* name)
    {
        for (int s = 0; s < 14; ++s)
        {
            const bool on = v * 14.0f > (float) s;
            const auto colour = s >= 12 ? juce::Colours::red : (s >= 9 ? yellow : blue);
            g.setColour (on ? colour : colour.withAlpha (0.15f));
            g.fillRect (x, 60 - s * 4, 12, 3);
        }
        g.setColour (juce::Colours::white);
        g.drawText (name, x - 8, 65, 28, 12, juce::Justification::centred);
    };
    meter (18, inBar, "IN");
    meter (580, wetBar, "REV");
    meter (614, outBar, "OUT");

    g.setColour (clipHold > 0 ? juce::Colours::red : juce::Colour (0xff401018));
    g.fillEllipse (654, 18, 12, 12);
    const bool active = proc.apvts.getRawParameterValue ("bypass")->load() < 0.5f;
    g.setColour (active ? juce::Colour (0xff35e06a) : juce::Colours::darkgrey);
    g.fillEllipse (654, 44, 12, 12);
    g.setColour (juce::Colours::white);
    g.drawText ("CLIP", 640, 30, 40, 12, juce::Justification::centred);
    g.drawText (active ? "ON" : "OFF", 640, 56, 40, 12, juce::Justification::centred);

    g.setColour (yellow);
    g.setFont (font (11.0f));
    g.drawText ("Mode", 16, 284, 42, 24, juce::Justification::centredLeft);
    g.drawText ("Sync", 16, 314, 42, 24, juce::Justification::centredLeft);
    g.drawText ("Preset", 202, 284, 46, 24, juce::Justification::centredLeft);
    g.setFont (font (11.0f, juce::Font::italic));
    g.drawText ("Professional Reverb", 580, 316, 110, 20, juce::Justification::centredRight);
}

void LunaPanel::timerCallback()
{
    auto toBar = [] (float peak) { return juce::jlimit (0.0f, 1.0f, (juce::Decibels::gainToDecibels (peak) + 60.0f) / 60.0f); };
    auto fall = [] (float& bar, float v) { bar = juce::jmax (v, bar - 0.035f); };
    fall (inBar, toBar (proc.meterIn.exchange (0)));
    fall (outBar, toBar (proc.meterOut.exchange (0)));
    const float wet = toBar (proc.meterWet.exchange (0));
    fall (wetBar, wet);
    std::move (std::begin (history) + 1, std::end (history), std::begin (history));
    history[39] = wet;
    if (proc.clipped.exchange (false)) clipHold = 45; else if (clipHold > 0) --clipHold;

    knobs[1]->slider.setEnabled (sync.getSelectedId() <= 1);
    if (preset.getSelectedId() == 0) preset.setTextWhenNothingSelected (proc.presets.currentName());
    repaint (0, 0, getWidth(), 82);
}

ReverbLunaEditor::ReverbLunaEditor (ReverbLunaProcessor& p) : AudioProcessorEditor (p), panel (p)
{
    setLookAndFeel (&look);
    addAndMakeVisible (panel);
    panel.setSize (700, 350);
    setResizable (true, true);
    setResizeLimits (700, 350, 1400, 700);
    getConstrainer()->setFixedAspectRatio (2.0);
    setSize (700, 350);
}

ReverbLunaEditor::~ReverbLunaEditor() { setLookAndFeel (nullptr); }

void ReverbLunaEditor::resized()
{
    panel.setTransform (juce::AffineTransform::scale ((float) getWidth() / 700.0f));
}
