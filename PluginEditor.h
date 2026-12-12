#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include <array>

class ScratchLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle,
                          float rotaryEndAngle, juce::Slider& slider) override;

    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                          bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
};

class ScratchAudioProcessorEditor : public juce::AudioProcessorEditor,
                                  private juce::Timer
{
public:
    explicit ScratchAudioProcessorEditor(ScratchAudioProcessor&);
    ~ScratchAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;

private:
    enum class DragTarget { None, StartMarker, EndMarker, CurvePoint, MuteStep };

    void timerCallback() override;
    void openSampleChooser();
    void applyPreset(int presetId);
    void saveUserPresetToDisk();
    void refreshPresetList();
    void setSyncLengthIndex(int idx);

    void drawTempoGrid(juce::Graphics& g, juce::Rectangle<float> area, int syncIdx) const;
    void drawWaveformAndRegion(juce::Graphics& g, const ScratchKeySlot& slot) const;
    void drawTempoCurveAndMutes(juce::Graphics& g, const ScratchKeySlot& slot) const;
    void drawSyncPills(juce::Graphics& g) const;
    void drawSampleKeyboard(juce::Graphics& g) const;
    void drawLedBarVertical(juce::Graphics& g, juce::Rectangle<float> bounds, float level) const;
    int hitTestKeyboard(juce::Point<int> pos) const;

    ScratchAudioProcessor& audioProcessor;
    ScratchLookAndFeel scratchLnf;
    juce::Image bgPlate;

    juce::Slider speedSlider, toneSlider, attackSlider, releaseSlider, mixSlider, outputSlider;
    juce::ToggleButton tempoSyncButton, bypassButton;
    juce::TextButton initButton, saveButton, fullRegionButton, loadSampleButton;
    juce::TextButton waveTabButton, volTabButton;
    juce::TextButton directBtn, babyBtn, chirpBtn, transformBtn, clearMutesBtn;
    std::array<juce::TextButton, 7> syncPillButtons;
    juce::ComboBox presetBox;

    std::unique_ptr<juce::FileChooser> fileChooser;
    juce::File presetsFolder;
    juce::Array<juce::File> userPresetFiles;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<SliderAttachment> speedAtt, toneAtt, attackAtt, releaseAtt, mixAtt, outputAtt;
    std::unique_ptr<ButtonAttachment> tempoSyncAtt, bypassAtt;

    bool editingVolTab = false;
    DragTarget dragTarget = DragTarget::None;
    int draggedPointIndex = -1;
    int activeMouseKey = -1;
    bool mutePaintState = true;

    float smoothedIn = 0.0f;
    float smoothedOut = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ScratchAudioProcessorEditor)
};
