#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include <functional>

// colours: a dark metal case with one green screen. Red is only for the explosion.
namespace Pal
{
const juce::Colour body     { 0xff1c201f };
const juce::Colour edge     { 0xff3a413f };
const juce::Colour screen   { 0xff0a0f0e };
const juce::Colour line     { 0xff24302d };
const juce::Colour button   { 0xff2b302e };
const juce::Colour ink      { 0xffd3ddd7 };
const juce::Colour dim      { 0xff8a9b94 };
const juce::Colour hot      { 0xffa8e0c0 };
const juce::Colour mid      { 0xff4f7f6d };
const juce::Colour red      { 0xffd2492f };
const juce::Colour learn    { 0xfff2c14e };
}
inline juce::Font uiFont (float h, bool bold = false)
{
    return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain));
}

class TransmitterLook : public juce::LookAndFeel_V4
{
public:
    TransmitterLook();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float minPos, float maxPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool highlighted, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return uiFont (13.0f); }
    juce::Font getTextButtonFont (juce::TextButton&, int) override { return uiFont (12.5f); }
};

// one control (knob, fader, switch, menu or pad) with name, value and MIDI learn on right click
class ParamControl : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
public:
    enum Kind { Knob, Fader, Switch, Menu, Pad, Number };
    ParamControl (TransmitterProcessor& p, const juce::String& paramID, Kind kind, const juce::String& caption = {});
    ~ParamControl() override;
    void resized() override;
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void showLearnMenu();

    const juce::String id;
    const Kind kind;

private:
    void timerCallback() override;
    juce::String valueText() const;

    TransmitterProcessor& proc;
    juce::RangedAudioParameter* prm = nullptr;
    juce::String caption;
    juce::Slider slider;
    juce::ToggleButton toggle;
    juce::ComboBox combo;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sa;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> ba;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> ca;
    bool learning = false, mapped = false, padDown = false, lit = false;
    float flash = 0.0f, lastVal = -1.0f;
    int lastVersion = -1;
};

// the green screen, right side: spectrum of the last bar, chopped steps light up
class SpectrumView : public juce::Component, private juce::Timer
{
public:
    explicit SpectrumView (TransmitterProcessor& p) : proc (p) { startTimerHz (30); }
    void paint (juce::Graphics&) override;
private:
    void timerCallback() override { if (isVisible()) repaint(); }
    TransmitterProcessor& proc;
};

// the green screen, left side: the signal chain. Click a block to open its knobs.
class ChainView : public juce::Component, private juce::Timer
{
public:
    explicit ChainView (TransmitterProcessor& p) : proc (p) { startTimerHz (15); }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    std::function<void (int)> onSelect;
    int selected = 0;
    static const juce::StringArray& names();
private:
    void timerCallback() override { if (isVisible()) repaint(); }
    float levelOf (int block) const;
    TransmitterProcessor& proc;
};

// ending: all linked tracks with their roles. Click a track to give it another role.
class TrackList : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
public:
    explicit TrackList (TransmitterProcessor& p) : proc (p) { setTooltip ("Click a track to change what it does in the explosion"); startTimerHz (10); }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
private:
    void timerCallback() override { if (isVisible()) repaint(); }
    float rowHeight (int num) const { return juce::jmin (26.0f, (float) (getHeight() - 34) / (float) juce::jmax (1, num)); }
    TransmitterProcessor& proc;
};

// ending: build, explosion and silence as a timeline
class EndingView : public juce::Component, private juce::Timer
{
public:
    explicit EndingView (TransmitterProcessor& p) : proc (p) { startTimerHz (30); }
    void paint (juce::Graphics&) override;
private:
    void timerCallback() override { if (isVisible()) repaint(); }
    TransmitterProcessor& proc;
};
class SampleView : public juce::Component, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    explicit SampleView (TransmitterProcessor& p);
    void paint (juce::Graphics&) override;
    void resized() override;
    bool isInterestedInFileDrag (const juce::StringArray&) override { return true; }
    void filesDropped (const juce::StringArray& files, int, int) override;
    void fileDragEnter (const juce::StringArray&, int, int) override { dragOver = true; repaint(); }
    void fileDragExit (const juce::StringArray&) override { dragOver = false; repaint(); }
private:
    void timerCallback() override { repaint(); }
    TransmitterProcessor& proc;
    juce::TextButton loadBtn { "LOAD FILE" }, clearBtn { "CLEAR" };
    std::unique_ptr<juce::FileChooser> chooser;
    bool dragOver = false;
};

class MidiPage : public juce::Component, private juce::Timer, private juce::ListBoxModel
{
public:
    explicit MidiPage (TransmitterProcessor& p);
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override;
    int getNumRows() override;
    void paintListBoxItem (int row, juce::Graphics&, int w, int h, bool selected) override;
    TransmitterProcessor& proc;
    juce::TextButton quickBtn { "QUICK LEARN KEYLAB" }, skipBtn { "SKIP" }, stopBtn { "STOP" },
                     defaultsBtn { "KEYLAB DEFAULTS" }, clearBtn { "CLEAR ALL" }, removeBtn { "REMOVE SELECTED" }, folderBtn { "OPEN FOLDER" };
    juce::ListBox list;
    juce::String promptText;
    int lastVersion = -1;
};

class TransmitterEditor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    explicit TransmitterEditor (TransmitterProcessor&);
    ~TransmitterEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    bool isInterestedInFileDrag (const juce::StringArray&) override { return true; }
    void filesDropped (const juce::StringArray& files, int, int) override;

private:
    enum Page { Main = 0, Source, Voice, Vocoder, Chaos, Texture, Space, Midi, Ending };
    struct Row
    {
        int page = 0;
        juce::String title, title2;
        int split = -1;                 // title2 starts above this item
        std::vector<ParamControl*> items;
        int height = 112;
        juce::Rectangle<int> area;
        int splitX = 0;
    };

    void timerCallback() override;
    void showPage (int index);
    void showPresetMenu();
    void stepPreset (int delta);
    void savePresetDialog();
    void refreshPartners();
    Row& addRow (int page, const juce::String& title, std::initializer_list<std::pair<const char*, ParamControl::Kind>> items, int height = 112);

    TransmitterProcessor& proc;
    TransmitterLook look;
    juce::TooltipWindow tooltips { this, 500 };

    juce::TextButton presetBox, prevBtn { "<" }, nextBtn { ">" }, saveBtn { "SAVE" };
    juce::TextButton modeA { "TRANSMITTER" }, modeB { "ENDING" };
    juce::TextButton endPreset { "ENDING PRESETS" }, keepBtn { "KEEP THIS BAR" };
    juce::Label nameLabel { {}, "Name of this track" }, partnerLabel { {}, "Fuse with" };
    juce::TextEditor nameEdit;
    juce::ComboBox partnerBox;
    std::vector<juce::uint32> partnerIds;
    juce::String partnerKey;
    int page = 0, lastPage = 0;

    juce::OwnedArray<ParamControl> controls;
    std::vector<Row> rows;
    std::vector<ParamControl*> pads;
    ParamControl* explodePad = nullptr;
    ChainView chain;
    SpectrumView spectrum;
    TrackList trackList;
    EndingView endingView;
    SampleView sampleView;
    MidiPage midiPage;
    juce::Rectangle<int> screenArea, meterArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TransmitterEditor)
};
