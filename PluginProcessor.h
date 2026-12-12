#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>

struct ScratchKeySlot
{
    juce::AudioBuffer<float> buffer;
    double sampleRate = 44100.0;
    juce::String name;
    bool loaded = false;

    float regionStart = 0.22f;
    float regionEnd = 0.78f;

    std::array<float, 17> waveCurve {};
    std::array<float, 17> volCurve {};
    std::array<bool, 16> muteSteps {};
};

class ScratchAudioProcessor : public juce::AudioProcessor
{
public:
    static constexpr int kFirstMidiNote = 48; // C3
    static constexpr int kNumKeys = 12;       // 1 octave: C3..B3 (12 independent sample slots)

    ScratchAudioProcessor();
    ~ScratchAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.5; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    bool loadSampleForKey(int keyIndex, const juce::File& file);
    void triggerNoteFromUI(int keyIndex, bool noteOn);

    int getSelectedKey() const noexcept { return selectedKey.load(std::memory_order_relaxed); }
    void setSelectedKey(int keyIndex) noexcept { selectedKey.store(juce::jlimit(0, kNumKeys - 1, keyIndex), std::memory_order_relaxed); }

    double getHostBpm() const noexcept { return hostBpm.load(std::memory_order_relaxed); }
    float getPlayheadNormalized() const noexcept { return playheadNorm.load(std::memory_order_relaxed); }
    float getInputLevel() const noexcept { return inputLevel.load(std::memory_order_relaxed); }
    float getOutputLevel() const noexcept { return outputLevel.load(std::memory_order_relaxed); }
    bool isPlaying() const noexcept { return voiceActive.load(std::memory_order_relaxed); }

    ScratchKeySlot getKeySlotCopy(int keyIndex);
    void setKeyRegion(int keyIndex, float startNorm, float endNorm);
    void setKeyWavePoint(int keyIndex, int pointIdx, float val);
    void setKeyVolPoint(int keyIndex, int pointIdx, float val);
    void setKeyMuteStep(int keyIndex, int stepIdx, bool muted);
    void clearKeyMutes(int keyIndex);
    void applyScratchPattern(int keyIndex, int patternId); // 0=Direct, 1=Baby, 2=Chirp, 3=Transform

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void initDefaultSlot(ScratchKeySlot& slot);
    void generateBuiltInSample(ScratchKeySlot& slot, double sr);
    float evaluateCurve(const std::array<float, 17>& pts, float t) const noexcept;
    float readSampleHermite(const juce::AudioBuffer<float>& buf, int ch, double samplePos) const noexcept;

    std::array<ScratchKeySlot, kNumKeys> keySlots;
    juce::SpinLock slotLock;

    juce::AudioFormatManager formatManager;
    std::array<juce::dsp::IIR::Filter<float>, 2> toneFilters;

    double currentSampleRate = 44100.0;
    double scratchPhase = 0.0;
    float envGain = 0.0f;
    float muteGainSmoothed = 1.0f;
    bool gateHeld = false;
    bool uiTriggerHeld = false;
    int activeKeyIndex = 0; // C3

    std::atomic<int> selectedKey { 0 }; // C3
    std::atomic<double> hostBpm { 120.0 };
    std::atomic<float> playheadNorm { 0.0f };
    std::atomic<float> inputLevel { 0.0f };
    std::atomic<float> outputLevel { 0.0f };
    std::atomic<bool> voiceActive { false };
    std::atomic<int> pendingUiNote { -1 }; // -1=none, >=0 noteOn, -2 noteOff

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ScratchAudioProcessor)
};
