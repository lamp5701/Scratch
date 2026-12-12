#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

ScratchAudioProcessor::ScratchAudioProcessor()
    : AudioProcessor(BusesProperties()
          .withInput("Input", juce::AudioChannelSet::stereo(), true)
          .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "Parameters", createParameterLayout())
{
    formatManager.registerBasicFormats();
    for (auto& slot : keySlots)
        initDefaultSlot(slot);

    generateBuiltInSample(keySlots[0], 44100.0); // C3 default sample
}

juce::AudioProcessorValueTreeState::ParameterLayout ScratchAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("tempoSync", 1), "Tempo Sync", true));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("syncLength", 1), "Sync Length",
        juce::StringArray { "1/16", "1/8", "1/4", "1/2", "1 Bar", "2 Bars", "4 Bars" }, 4));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("speed", 1), "Speed",
        juce::NormalisableRange<float>(0.25f, 4.0f, 0.01f, 0.7f), 1.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("tone", 1), "Tone",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f), 85.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("attack", 1), "Attack",
        juce::NormalisableRange<float>(0.002f, 0.5f, 0.001f, 0.5f), 0.01f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("release", 1), "Release",
        juce::NormalisableRange<float>(0.01f, 1.5f, 0.001f, 0.5f), 0.18f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("mix", 1), "Mix",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f), 100.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("output", 1), "Output",
        juce::NormalisableRange<float>(-18.0f, 12.0f, 0.1f), 0.0f));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("bypass", 1), "Bypass", false));

    return { params.begin(), params.end() };
}

void ScratchAudioProcessor::initDefaultSlot(ScratchKeySlot& slot)
{
    slot.regionStart = 0.22f;
    slot.regionEnd = 0.78f;
    slot.muteSteps.fill(false);
    slot.volCurve.fill(1.0f);

    for (int i = 0; i <= 16; ++i)
    {
        const float t = static_cast<float>(i) / 16.0f;
        slot.waveCurve[static_cast<size_t>(i)] =
            0.5f + 0.45f * std::sin(t * juce::MathConstants<float>::twoPi * 2.0f - juce::MathConstants<float>::halfPi);
    }
}

void ScratchAudioProcessor::generateBuiltInSample(ScratchKeySlot& slot, double sr)
{
    const int numSamples = static_cast<int>(sr * 1.5);
    slot.buffer.setSize(2, numSamples);
    slot.sampleRate = sr;
    slot.name = "scratch_sample.wav";
    slot.loaded = true;

    double phase = 0.0;
    for (int n = 0; n < numSamples; ++n)
    {
        const float t = static_cast<float>(n) / static_cast<float>(numSamples);
        const double freq = 110.0 + 330.0 * t + 45.0 * std::sin(t * 24.0);
        phase += juce::MathConstants<double>::twoPi * freq / sr;
        const float env = std::sin(t * juce::MathConstants<float>::pi);
        const float s = static_cast<float>(std::tanh(1.6 * std::sin(phase) + 0.4 * std::sin(phase * 2.0))) * env * 0.7f;
        slot.buffer.setSample(0, n, s);
        slot.buffer.setSample(1, n, s);
    }
}

void ScratchAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate > 0.0 ? sampleRate : 44100.0;
    scratchPhase = 0.0;
    envGain = 0.0f;
    muteGainSmoothed = 1.0f;

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = currentSampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32>(juce::jmax(1, samplesPerBlock));
    spec.numChannels = 1;

    for (auto& f : toneFilters)
        f.prepare(spec);
}

void ScratchAudioProcessor::releaseResources()
{
    for (auto& f : toneFilters)
        f.reset();
}

bool ScratchAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto& mainOut = layouts.getMainOutputChannelSet();
    return mainOut == juce::AudioChannelSet::mono() || mainOut == juce::AudioChannelSet::stereo();
}

bool ScratchAudioProcessor::loadSampleForKey(int keyIndex, const juce::File& file)
{
    if (keyIndex < 0 || keyIndex >= kNumKeys)
        return false;

    std::unique_ptr<juce::AudioFormatReader> reader(formatManager.createReaderFor(file));
    if (reader == nullptr || reader->lengthInSamples <= 0)
        return false;

    const int maxSamples = static_cast<int>(juce::jmin<juce::int64>(reader->lengthInSamples, static_cast<juce::int64>(reader->sampleRate * 30.0)));
    juce::AudioBuffer<float> loadedBuf(2, maxSamples);
    loadedBuf.clear();

    reader->read(&loadedBuf, 0, maxSamples, 0, true, reader->numChannels > 1);
    if (reader->numChannels == 1)
        loadedBuf.copyFrom(1, 0, loadedBuf, 0, 0, maxSamples);

    const juce::SpinLock::ScopedLockType lock(slotLock);
    auto& slot = keySlots[static_cast<size_t>(keyIndex)];
    slot.buffer = std::move(loadedBuf);
    slot.sampleRate = reader->sampleRate > 0.0 ? reader->sampleRate : 44100.0;
    slot.name = file.getFileName();
    slot.loaded = true;
    selectedKey.store(keyIndex, std::memory_order_relaxed);
    return true;
}

void ScratchAudioProcessor::triggerNoteFromUI(int keyIndex, bool noteOn)
{
    if (noteOn)
    {
        setSelectedKey(keyIndex);
        pendingUiNote.store(keyIndex, std::memory_order_relaxed);
    }
    else
    {
        pendingUiNote.store(-2, std::memory_order_relaxed);
    }
}

ScratchKeySlot ScratchAudioProcessor::getKeySlotCopy(int keyIndex)
{
    const juce::SpinLock::ScopedLockType lock(slotLock);
    return keySlots[static_cast<size_t>(juce::jlimit(0, kNumKeys - 1, keyIndex))];
}

void ScratchAudioProcessor::setKeyRegion(int keyIndex, float startNorm, float endNorm)
{
    const juce::SpinLock::ScopedLockType lock(slotLock);
    auto& slot = keySlots[static_cast<size_t>(juce::jlimit(0, kNumKeys - 1, keyIndex))];
    slot.regionStart = juce::jlimit(0.0f, 0.95f, startNorm);
    slot.regionEnd = juce::jlimit(slot.regionStart + 0.03f, 1.0f, endNorm);
}

void ScratchAudioProcessor::setKeyWavePoint(int keyIndex, int pointIdx, float val)
{
    const juce::SpinLock::ScopedLockType lock(slotLock);
    auto& slot = keySlots[static_cast<size_t>(juce::jlimit(0, kNumKeys - 1, keyIndex))];
    slot.waveCurve[static_cast<size_t>(juce::jlimit(0, 16, pointIdx))] = juce::jlimit(0.0f, 1.0f, val);
}

void ScratchAudioProcessor::setKeyVolPoint(int keyIndex, int pointIdx, float val)
{
    const juce::SpinLock::ScopedLockType lock(slotLock);
    auto& slot = keySlots[static_cast<size_t>(juce::jlimit(0, kNumKeys - 1, keyIndex))];
    slot.volCurve[static_cast<size_t>(juce::jlimit(0, 16, pointIdx))] = juce::jlimit(0.0f, 1.0f, val);
}

void ScratchAudioProcessor::setKeyMuteStep(int keyIndex, int stepIdx, bool muted)
{
    const juce::SpinLock::ScopedLockType lock(slotLock);
    auto& slot = keySlots[static_cast<size_t>(juce::jlimit(0, kNumKeys - 1, keyIndex))];
    slot.muteSteps[static_cast<size_t>(juce::jlimit(0, 15, stepIdx))] = muted;
}

void ScratchAudioProcessor::clearKeyMutes(int keyIndex)
{
    const juce::SpinLock::ScopedLockType lock(slotLock);
    keySlots[static_cast<size_t>(juce::jlimit(0, kNumKeys - 1, keyIndex))].muteSteps.fill(false);
}

void ScratchAudioProcessor::applyScratchPattern(int keyIndex, int patternId)
{
    const juce::SpinLock::ScopedLockType lock(slotLock);
    auto& slot = keySlots[static_cast<size_t>(juce::jlimit(0, kNumKeys - 1, keyIndex))];
    slot.muteSteps.fill(false);
    slot.volCurve.fill(1.0f);

    if (patternId == 0) // Direct
    {
        for (int i = 0; i <= 16; ++i)
            slot.waveCurve[static_cast<size_t>(i)] = static_cast<float>(i) / 16.0f;
    }
    else if (patternId == 1) // Baby Scratch
    {
        for (int i = 0; i <= 16; ++i)
        {
            const float t = static_cast<float>(i) / 16.0f;
            slot.waveCurve[static_cast<size_t>(i)] = 0.5f + 0.45f * std::sin(t * juce::MathConstants<float>::twoPi * 2.0f - juce::MathConstants<float>::halfPi);
        }
    }
    else if (patternId == 2) // Chirp
    {
        for (int i = 0; i <= 16; ++i)
        {
            const float t = static_cast<float>(i) / 16.0f;
            slot.waveCurve[static_cast<size_t>(i)] = 0.5f - 0.45f * std::cos(t * juce::MathConstants<float>::twoPi * 2.0f);
        }
        for (int s = 0; s < 16; ++s)
            slot.muteSteps[static_cast<size_t>(s)] = (s % 4 == 1 || s % 4 == 3);
    }
    else if (patternId == 3) // Transform
    {
        for (int i = 0; i <= 16; ++i)
            slot.waveCurve[static_cast<size_t>(i)] = static_cast<float>(i) / 16.0f;
        for (int s = 0; s < 16; ++s)
            slot.muteSteps[static_cast<size_t>(s)] = (s % 2 == 1);
    }
}

float ScratchAudioProcessor::evaluateCurve(const std::array<float, 17>& pts, float t) const noexcept
{
    const float scaled = juce::jlimit(0.0f, 15.9999f, t * 16.0f);
    const int idx = static_cast<int>(scaled);
    const float frac = scaled - static_cast<float>(idx);
    const float a = pts[static_cast<size_t>(idx)];
    const float b = pts[static_cast<size_t>(idx + 1)];
    return a + (b - a) * frac;
}

float ScratchAudioProcessor::readSampleHermite(const juce::AudioBuffer<float>& buf, int ch, double samplePos) const noexcept
{
    const int total = buf.getNumSamples();
    if (total < 4)
        return 0.0f;

    const double clamped = juce::jlimit(1.0, static_cast<double>(total - 3), samplePos);
    const int idx1 = static_cast<int>(clamped);
    const float frac = static_cast<float>(clamped - std::floor(clamped));

    const float* data = buf.getReadPointer(ch);
    const float y0 = data[idx1 - 1];
    const float y1 = data[idx1];
    const float y2 = data[idx1 + 1];
    const float y3 = data[idx1 + 2];

    const float c0 = y1;
    const float c1 = 0.5f * (y2 - y0);
    const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
    const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);

    return ((c3 * frac + c2) * frac + c1) * frac + c0;
}

void ScratchAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    const int numChannels = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();
    if (numChannels <= 0 || numSamples <= 0)
        return;

    float inPeak = 0.0f;
    for (int ch = 0; ch < juce::jmin(getTotalNumInputChannels(), numChannels); ++ch)
        inPeak = juce::jmax(inPeak, buffer.getMagnitude(ch, 0, numSamples));
    inputLevel.store(juce::jlimit(0.0f, 1.0f, inPeak), std::memory_order_relaxed);

    // Handle MIDI notes (C3..B3 -> 12 independent slots)
    for (const auto metadata : midiMessages)
    {
        const auto msg = metadata.getMessage();
        if (msg.isNoteOn())
        {
            const int idx = msg.getNoteNumber() - kFirstMidiNote;
            if (idx >= 0 && idx < kNumKeys)
            {
                activeKeyIndex = idx;
                selectedKey.store(idx, std::memory_order_relaxed);
                gateHeld = true;
                scratchPhase = 0.0;
            }
        }
        else if (msg.isNoteOff())
        {
            const int idx = msg.getNoteNumber() - kFirstMidiNote;
            if (idx == activeKeyIndex)
                gateHeld = false;
        }
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
        {
            gateHeld = false;
        }
    }

    // Handle UI keyboard trigger
    const int uiNote = pendingUiNote.exchange(-1, std::memory_order_relaxed);
    if (uiNote >= 0)
    {
        activeKeyIndex = juce::jlimit(0, kNumKeys - 1, uiNote);
        uiTriggerHeld = true;
        scratchPhase = 0.0;
    }
    else if (uiNote == -2)
    {
        uiTriggerHeld = false;
    }

    const bool isBypassed = apvts.getRawParameterValue("bypass")->load() > 0.5f;
    if (isBypassed)
    {
        outputLevel.store(juce::jlimit(0.0f, 1.0f, inPeak), std::memory_order_relaxed);
        voiceActive.store(false, std::memory_order_relaxed);
        return;
    }

    // Host BPM
    double bpm = 120.0;
    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            if (auto hostBpmVal = pos->getBpm())
                if (*hostBpmVal > 20.0 && *hostBpmVal < 300.0)
                    bpm = *hostBpmVal;
        }
    }
    hostBpm.store(bpm, std::memory_order_relaxed);

    const bool tempoSync = apvts.getRawParameterValue("tempoSync")->load() > 0.5f;
    const int syncLenIdx = static_cast<int>(apvts.getRawParameterValue("syncLength")->load());
    const float speedParam = apvts.getRawParameterValue("speed")->load();
    const float tonePct = apvts.getRawParameterValue("tone")->load();
    const float attackSec = apvts.getRawParameterValue("attack")->load();
    const float releaseSec = apvts.getRawParameterValue("release")->load();
    const float mixPct = apvts.getRawParameterValue("mix")->load();
    const float outputDb = apvts.getRawParameterValue("output")->load();

    // 1/16, 1/8, 1/4, 1/2, 1 Bar, 2 Bars, 4 Bars (in 4/4 beats)
    static constexpr double beatsPerCycle[7] = { 0.25, 0.5, 1.0, 2.0, 4.0, 8.0, 16.0 };
    const double cycleBeats = beatsPerCycle[juce::jlimit(0, 6, syncLenIdx)];
    const double cycleSec = tempoSync ? (60.0 / bpm) * cycleBeats : (1.0 / static_cast<double>(speedParam));
    const double phaseInc = 1.0 / juce::jmax(1.0, cycleSec * currentSampleRate);

    const float attackStep = 1.0f / juce::jmax(1.0f, attackSec * static_cast<float>(currentSampleRate));
    const float releaseStep = 1.0f / juce::jmax(1.0f, releaseSec * static_cast<float>(currentSampleRate));
    const float wetMix = mixPct / 100.0f;
    const float outGain = juce::Decibels::decibelsToGain(outputDb);

    const float toneCutoff = 800.0f + std::pow(tonePct / 100.0f, 1.8f) * 17200.0f;
    auto toneCoeffs = juce::dsp::IIR::Coefficients<float>::makeLowPass(currentSampleRate, toneCutoff);
    for (auto& f : toneFilters)
        f.coefficients = toneCoeffs;

    const bool activeGate = gateHeld || uiTriggerHeld;

    const juce::SpinLock::ScopedLockType lock(slotLock);
    const auto& slot = keySlots[static_cast<size_t>(juce::jlimit(0, kNumKeys - 1, activeKeyIndex))];
    const bool hasAudio = slot.loaded && slot.buffer.getNumSamples() > 8;
    const double regionStartSample = static_cast<double>(slot.regionStart) * static_cast<double>(slot.buffer.getNumSamples() - 4);
    const double regionEndSample = static_cast<double>(slot.regionEnd) * static_cast<double>(slot.buffer.getNumSamples() - 4);

    float outPeak = 0.0f;

    for (int n = 0; n < numSamples; ++n)
    {
        if (activeGate)
            envGain = juce::jmin(1.0f, envGain + attackStep);
        else
            envGain = juce::jmax(0.0f, envGain - releaseStep);

        const float t = static_cast<float>(scratchPhase);
        const float wavePos = evaluateCurve(slot.waveCurve, t);
        const float volEnv = evaluateCurve(slot.volCurve, t);
        const int muteIdx = juce::jlimit(0, 15, static_cast<int>(t * 16.0f));
        const float targetMute = slot.muteSteps[static_cast<size_t>(muteIdx)] ? 0.0f : 1.0f;
        muteGainSmoothed += (targetMute - muteGainSmoothed) * 0.04f;

        const double sampleReadPos = regionStartSample + static_cast<double>(wavePos) * (regionEndSample - regionStartSample);

        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto* data = buffer.getWritePointer(ch);
            const float dry = (ch < getTotalNumInputChannels()) ? data[n] : 0.0f;

            float wet = 0.0f;
            if (hasAudio && envGain > 0.0001f)
            {
                const int srcCh = juce::jmin(ch, slot.buffer.getNumChannels() - 1);
                wet = readSampleHermite(slot.buffer, srcCh, sampleReadPos) * envGain * volEnv * muteGainSmoothed;
                wet = toneFilters[static_cast<size_t>(juce::jmin(ch, 1))].processSample(wet);
            }

            const float mixed = (dry * (1.0f - wetMix) + wet * wetMix) * outGain;
            data[n] = juce::jlimit(-1.0f, 1.0f, mixed);
            outPeak = juce::jmax(outPeak, std::abs(data[n]));
        }

        if (envGain > 0.0001f)
        {
            scratchPhase += phaseInc;
            if (scratchPhase >= 1.0)
                scratchPhase -= 1.0;
        }
    }

    playheadNorm.store(static_cast<float>(scratchPhase), std::memory_order_relaxed);
    voiceActive.store(envGain > 0.001f, std::memory_order_relaxed);
    outputLevel.store(juce::jlimit(0.0f, 1.0f, outPeak), std::memory_order_relaxed);
}

juce::AudioProcessorEditor* ScratchAudioProcessor::createEditor()
{
    return new ScratchAudioProcessorEditor(*this);
}

void ScratchAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    if (xml != nullptr)
        copyXmlToBinary(*xml, destData);
}

void ScratchAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ScratchAudioProcessor();
}
