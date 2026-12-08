#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include "PluginProcessor.h"

// ---------------------------------------------------------------- look & feel
class CymaticsLAF : public juce::LookAndFeel_V4
{
public:
    CymaticsLAF();
    juce::Colour accent { 0xfff0b03c };
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool over, bool down) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool over, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getTextButtonFont (juce::TextButton&, int) override;
    juce::Label* createSliderTextBox (juce::Slider&) override;
};

// ---------------------------------------------------------------- plato cimático
// Figuras de Chladni reactivas: la FFT del audio reparte energía entre 16 modos (n, m);
// la "arena" se junta en las líneas nodales de la suma ponderada de esos modos.
class CymaticsView : public juce::Component
{
public:
    explicit CymaticsView (CymaticsProcessor& p);
    void paint (juce::Graphics&) override;
    void advance();
    void setStyle (juce::Colour accent, int symmetry);
    juce::Colour accent { 0xfff0b03c };

    static constexpr int kRes = 200, kMaxN = 10, kPairs = 16;
private:
    void buildTables();
    void buildPalette();
    CymaticsProcessor& proc;
    juce::dsp::FFT fft { 11 };
    std::vector<float> fftData, window, cosU, cosV, mask, field;
    float w[kPairs] {}, wT[kPairs] {};
    juce::Image img { juce::Image::ARGB, kRes, kRes, true };
    juce::PixelARGB pal[256];
    float lvl = 0, rot = 0, t = 0, sharp = 8.0f;
    int sym = 6;
};

class ScopeView : public juce::Component
{
public:
    explicit ScopeView (CymaticsProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    juce::Colour accent { 0xfff0b03c };
private:
    CymaticsProcessor& proc;
};

// ---------------------------------------------------------------- editor
class CymaticsEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit CymaticsEditor (CymaticsProcessor&);
    ~CymaticsEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseEnter (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;

private:
    void timerCallback() override;
    void refreshStyle (int style);
    void syncPresetBox();

    struct Knob
    {
        juce::Slider slider;
        juce::Label  label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
    };
    void makeKnob (Knob&, const char* id, const char* name, const char* hint);

    CymaticsProcessor& proc;
    CymaticsLAF laf;
    CymaticsView cymatics;
    ScopeView scope;

    std::array<Knob, 14> knobs;   // 6 core · 4 character · 2 fx · volume · glide
    juce::OwnedArray<juce::TextButton> styleButtons;
    juce::ComboBox presetBox, arpMode, arpRate, arpOct, scaleBox;
    juce::Label arpModeL, arpRateL, arpOctL, scaleL;
    juce::TextButton prevBtn { "<" }, nextBtn { ">" }, mutateBtn { "MUTATE" };
    juce::ToggleButton holdBtn { "HOLD / DRONE" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> arpModeA, arpRateA, arpOctA, scaleA;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> holdA;

    juce::Image logo;
    juce::String hint, defaultHint;
    int shownStyle = -1, shownProgram = -1;
    float meter = 0;
    juce::Rectangle<int> secCore, secChar, secFx, secArp, secMaster, secVis, secInfo, meterArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CymaticsEditor)
};
