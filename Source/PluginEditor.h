#pragma once
#include "PluginProcessor.h"

// Colores del plugin: negro y amarillo
namespace hhcol
{
inline const juce::Colour bg { 0xff0b0b0c };
inline const juce::Colour panel { 0xff121214 };
inline const juce::Colour line { 0xff3a2f12 };
inline const juce::Colour gold { 0xffd4af37 };
inline const juce::Colour yellow { 0xffffd84a };
inline const juce::Colour pale { 0xfffff3b0 };
inline const juce::Colour dim { 0xff8a6a25 };
}

class GoldLook : public juce::LookAndFeel_V4
{
public:
    GoldLook();
};

// Recuadro donde se arrastra (o se elige) el hi-hat
class SampleZone : public juce::Component, public juce::FileDragAndDropTarget
{
public:
    explicit SampleZone (HitHatProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void resized() override { refresh(); }
    bool isInterestedInFileDrag (const juce::StringArray& files) override { return files.size() > 0; }
    void filesDropped (const juce::StringArray& files, int, int) override;
    void fileDragEnter (const juce::StringArray&, int, int) override { hot = true; repaint(); }
    void fileDragExit (const juce::StringArray&) override { hot = false; repaint(); }
    void refresh();

private:
    void load (const juce::File& f);

    HitHatProcessor& proc;
    std::vector<float> peaks;
    bool hot = false;
    juce::String msg;
    std::unique_ptr<juce::FileChooser> chooser;
};

// Golpes en vivo (canal L y R) y curva de tono
class Visualizer : public juce::Component
{
public:
    explicit Visualizer (HitHatProcessor& p) : proc (p) {}
    void setStep (double s) { step = s; }
    void paint (juce::Graphics&) override;

private:
    HitHatProcessor& proc;
    double step = 0.0;
};

// Botón para arrastrar el patrón como MIDI al piano roll de FL Studio
class MidiDragButton : public juce::Component
{
public:
    explicit MidiDragButton (HitHatProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    juce::File makeFile (bool toDocuments);

    HitHatProcessor& proc;
    juce::File prepared;
    bool dragging = false;
    juce::String status;
};

class HitHatEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit HitHatEditor (HitHatProcessor&);
    ~HitHatEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void setParamValue (const char* id, float value);
    void refreshButtons();

    HitHatProcessor& proc;
    GoldLook look;

    SampleZone zone;
    Visualizer viz;
    MidiDragButton midiBtn;

    juce::TextButton folderBtn[3];
    juce::TextButton patBtn[10];
    juce::ComboBox moveBox;
    juce::Label moveLabel;
    juce::Slider tone, fall, pan, vol;
    juce::Label toneL, fallL, panL, volL;

    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    std::unique_ptr<SA> toneA, fallA, panA, volA;
    std::unique_ptr<CA> moveA;

    int shownFolder = -1, shownPattern = -1;
    double lastMs = 0.0, previewStep = 0.0;
    juce::String lastSampleName;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HitHatEditor)
};
