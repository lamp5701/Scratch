#include "PluginEditor.h"
#include "BinaryData.h"
#include <cmath>

namespace
{
const juce::Rectangle<int> kWaveformRect { 54, 124, 652, 92 };
const juce::Rectangle<int> kRulerRect    { 54, 272, 652, 16 };
const juce::Rectangle<int> kCurveRect    { 54, 288, 652, 140 };
const juce::Rectangle<int> kMuteRect     { 54, 436, 566, 20 };
const juce::Rectangle<int> kKeyboardRect { 44, 495, 846, 58 };

constexpr const char* kSyncLabels[7] = { "1/16", "1/8", "1/4", "1/2", "1 Bar", "2 Bars", "4 Bars" };

const std::array<juce::Rectangle<int>, 7> kSyncPillRects = {{
    { 754, 122,  68, 26 }, // 1/16
    { 830, 122,  68, 26 }, // 1/8
    { 906, 122,  68, 26 }, // 1/4
    { 754, 154,  50, 26 }, // 1/2
    { 810, 154,  50, 26 }, // 1 Bar
    { 866, 154,  50, 26 }, // 2 Bars
    { 922, 154,  50, 26 }  // 4 Bars
}};

bool isBlackKey(int noteInOctave)
{
    return noteInOctave == 1 || noteInOctave == 3 || noteInOctave == 6 || noteInOctave == 8 || noteInOctave == 10;
}

juce::String noteNameForIndex(int idx)
{
    static constexpr const char* names[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    const int midi = ScratchAudioProcessor::kFirstMidiNote + idx;
    const int oct = (midi / 12) - 1;
    return juce::String(names[midi % 12]) + juce::String(oct);
}
} // namespace

void ScratchLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                          float sliderPos, float rotaryStartAngle,
                                          float rotaryEndAngle, juce::Slider&)
{
    const float radius = static_cast<float>(juce::jmin(width, height)) * 0.42f;
    const float cx = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
    const float cy = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    // Electric-blue LED value arc
    const float arcR = radius + 3.2f;
    juce::Path trackArc;
    trackArc.addCentredArc(cx, cy, arcR, arcR, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(juce::Colour(0xFF1E293B).withAlpha(0.28f));
    g.strokePath(trackArc, juce::PathStrokeType(2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path valArc;
    valArc.addCentredArc(cx, cy, arcR, arcR, 0.0f, rotaryStartAngle, angle, true);
    g.setColour(juce::Colour(0xFF38BDF8));
    g.strokePath(valArc, juce::PathStrokeType(2.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Drop shadow
    g.setColour(juce::Colour(0xFF0F172A).withAlpha(0.32f));
    g.fillEllipse(cx - radius + 1.0f, cy - radius + 2.0f, radius * 2.0f, radius * 2.0f);

    // Charcoal outer skirt
    juce::ColourGradient skirtGrad(juce::Colour(0xFF334155), cx - radius, cy - radius,
                                   juce::Colour(0xFF0F172A), cx + radius, cy + radius, false);
    g.setGradientFill(skirtGrad);
    g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);
    g.setColour(juce::Colour(0xFF475569));
    g.drawEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f, 1.0f);

    // Brushed silver cap
    const float capR = radius * 0.66f;
    juce::ColourGradient capGrad(juce::Colour(0xFFF8FAFC), cx - capR, cy - capR,
                                 juce::Colour(0xFFCBD5E1), cx + capR, cy + capR, false);
    g.setGradientFill(capGrad);
    g.fillEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);
    g.setColour(juce::Colour(0xFF94A3B8));
    g.drawEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f, 0.9f);

    // Pointer
    const float pLen = capR * 0.86f;
    g.setColour(juce::Colour(0xFF0F172A));
    g.drawLine(cx + std::sin(angle) * (capR * 0.14f), cy - std::cos(angle) * (capR * 0.14f),
               cx + std::sin(angle) * pLen, cy - std::cos(angle) * pLen, 2.2f);
}

void ScratchLookAndFeel::drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                                          bool isHover, bool)
{
    const auto bounds = button.getLocalBounds().toFloat();
    const bool on = button.getToggleState();
    const auto id = button.getComponentID();

    if (id == "tempoSync")
    {
        const float cx = bounds.getCentreX();
        const float cy = bounds.getCentreY();
        if (on)
        {
            g.setColour(juce::Colour(0xFF38BDF8).withAlpha(0.35f));
            g.fillEllipse(cx - 7.0f, cy - 7.0f, 14.0f, 14.0f);
        }
        g.setColour(on ? juce::Colour(0xFF38BDF8) : juce::Colour(0xFF94A3B8));
        g.fillEllipse(cx - 4.0f, cy - 4.0f, 8.0f, 8.0f);
        g.setColour(juce::Colour(0xFF0284C7));
        g.drawEllipse(cx - 4.0f, cy - 4.0f, 8.0f, 8.0f, 1.0f);
    }
    else if (id == "bypass")
    {
        if (on)
        {
            g.setColour(juce::Colour(0xFFEF4444).withAlpha(0.85f));
            g.fillRoundedRectangle(bounds, 5.0f);
            g.setColour(juce::Colours::white);
            g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
            g.drawText("BYPASSED", bounds, juce::Justification::centred);
        }
        else if (isHover)
        {
            g.setColour(juce::Colour(0xFF38BDF8).withAlpha(0.14f));
            g.fillRoundedRectangle(bounds, 5.0f);
        }
    }
}

ScratchAudioProcessorEditor::ScratchAudioProcessorEditor(ScratchAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    bgPlate = juce::ImageCache::getFromMemory(BinaryData::bg_plate_png, BinaryData::bg_plate_pngSize);

    presetsFolder = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                        .getChildFile("M32 Producciones")
                        .getChildFile("M32 Scratch")
                        .getChildFile("Presets");
    presetsFolder.createDirectory();

    for (auto* s : { &speedSlider, &toneSlider, &attackSlider, &releaseSlider, &mixSlider, &outputSlider })
    {
        s->setSliderStyle(juce::Slider::RotaryVerticalDrag);
        s->setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        s->setLookAndFeel(&scratchLnf);
        addAndMakeVisible(s);
    }

    tempoSyncButton.setComponentID("tempoSync");
    bypassButton.setComponentID("bypass");

    for (auto* b : { &tempoSyncButton, &bypassButton })
    {
        b->setLookAndFeel(&scratchLnf);
        addAndMakeVisible(b);
    }

    auto makeTransparentBtn = [this](juce::TextButton& btn)
    {
        btn.setColour(juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
        btn.setColour(juce::TextButton::buttonOnColourId, juce::Colours::transparentBlack);
        btn.setColour(juce::TextButton::textColourOffId, juce::Colours::transparentBlack);
        btn.setColour(juce::TextButton::textColourOnId, juce::Colours::transparentBlack);
        addAndMakeVisible(btn);
    };

    for (auto* tb : { &initButton, &saveButton, &fullRegionButton, &loadSampleButton,
                      &waveTabButton, &volTabButton, &directBtn, &babyBtn, &chirpBtn, &transformBtn, &clearMutesBtn })
        makeTransparentBtn(*tb);

    for (size_t i = 0; i < syncPillButtons.size(); ++i)
    {
        makeTransparentBtn(syncPillButtons[i]);
        syncPillButtons[i].onClick = [this, i] { setSyncLengthIndex(static_cast<int>(i)); };
    }

    initButton.onClick = [this] { applyPreset(1); presetBox.setSelectedId(1, juce::dontSendNotification); };
    saveButton.onClick = [this] { saveUserPresetToDisk(); };
    fullRegionButton.onClick = [this] { audioProcessor.setKeyRegion(audioProcessor.getSelectedKey(), 0.0f, 1.0f); repaint(); };
    loadSampleButton.onClick = [this] { openSampleChooser(); };
    waveTabButton.onClick = [this] { editingVolTab = false; repaint(); };
    volTabButton.onClick = [this] { editingVolTab = true; repaint(); };

    directBtn.onClick = [this] { audioProcessor.applyScratchPattern(audioProcessor.getSelectedKey(), 0); repaint(); };
    babyBtn.onClick = [this] { audioProcessor.applyScratchPattern(audioProcessor.getSelectedKey(), 1); repaint(); };
    chirpBtn.onClick = [this] { audioProcessor.applyScratchPattern(audioProcessor.getSelectedKey(), 2); repaint(); };
    transformBtn.onClick = [this] { audioProcessor.applyScratchPattern(audioProcessor.getSelectedKey(), 3); repaint(); };
    clearMutesBtn.onClick = [this] { audioProcessor.clearKeyMutes(audioProcessor.getSelectedKey()); repaint(); };

    presetBox.setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xFF1E293B));
    presetBox.setColour(juce::ComboBox::textColourId, juce::Colour(0xFFE2E8F0));
    presetBox.setColour(juce::ComboBox::outlineColourId, juce::Colour(0xFF475569));
    presetBox.setColour(juce::ComboBox::arrowColourId, juce::Colour(0xFF38BDF8));
    presetBox.onChange = [this] { applyPreset(presetBox.getSelectedId()); };
    addAndMakeVisible(presetBox);
    refreshPresetList();

    speedAtt = std::make_unique<SliderAttachment>(audioProcessor.apvts, "speed", speedSlider);
    toneAtt = std::make_unique<SliderAttachment>(audioProcessor.apvts, "tone", toneSlider);
    attackAtt = std::make_unique<SliderAttachment>(audioProcessor.apvts, "attack", attackSlider);
    releaseAtt = std::make_unique<SliderAttachment>(audioProcessor.apvts, "release", releaseSlider);
    mixAtt = std::make_unique<SliderAttachment>(audioProcessor.apvts, "mix", mixSlider);
    outputAtt = std::make_unique<SliderAttachment>(audioProcessor.apvts, "output", outputSlider);

    tempoSyncAtt = std::make_unique<ButtonAttachment>(audioProcessor.apvts, "tempoSync", tempoSyncButton);
    bypassAtt = std::make_unique<ButtonAttachment>(audioProcessor.apvts, "bypass", bypassButton);

    setSize(1024, 576);
    startTimerHz(30);
}

ScratchAudioProcessorEditor::~ScratchAudioProcessorEditor()
{
    for (auto* s : { &speedSlider, &toneSlider, &attackSlider, &releaseSlider, &mixSlider, &outputSlider })
        s->setLookAndFeel(nullptr);
    for (auto* b : { &tempoSyncButton, &bypassButton })
        b->setLookAndFeel(nullptr);
}

void ScratchAudioProcessorEditor::setSyncLengthIndex(int idx)
{
    if (auto* p = audioProcessor.apvts.getParameter("syncLength"))
        p->setValueNotifyingHost(p->convertTo0to1(static_cast<float>(juce::jlimit(0, 6, idx))));
    repaint();
}

void ScratchAudioProcessorEditor::openSampleChooser()
{
    const int keyIdx = audioProcessor.getSelectedKey();
    fileChooser = std::make_unique<juce::FileChooser>(
        "Load sample for " + noteNameForIndex(keyIdx),
        juce::File(),
        "*.wav;*.aif;*.aiff;*.mp3;*.flac;*.ogg");

    fileChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [this, keyIdx](const juce::FileChooser& fc)
        {
            const auto file = fc.getResult();
            if (file.existsAsFile())
            {
                audioProcessor.loadSampleForKey(keyIdx, file);
                repaint();
            }
        });
}

void ScratchAudioProcessorEditor::refreshPresetList()
{
    const int prevId = presetBox.getSelectedId();
    presetBox.clear(juce::dontSendNotification);
    presetBox.addItem("Default - Vinyl Scratch", 1);
    presetBox.addItem("Fast Chirp Cut", 2);
    presetBox.addItem("Slow Tape Transform", 3);

    userPresetFiles.clear();
    if (presetsFolder.isDirectory())
    {
        presetsFolder.findChildFiles(userPresetFiles, juce::File::findFiles, false, "*.xml");
        userPresetFiles.sort();
        for (int i = 0; i < userPresetFiles.size(); ++i)
            presetBox.addItem(userPresetFiles[i].getFileNameWithoutExtension(), 100 + i);
    }

    presetBox.setSelectedId(prevId > 0 ? prevId : 1, juce::dontSendNotification);
}

void ScratchAudioProcessorEditor::saveUserPresetToDisk()
{
    const auto now = juce::Time::getCurrentTime();
    const juce::String defaultName = "Scratch_" + now.formatted("%Y%m%d_%H%M%S");
    fileChooser = std::make_unique<juce::FileChooser>(
        "Save M32 Scratch Preset",
        presetsFolder.getChildFile(defaultName + ".xml"),
        "*.xml");

    fileChooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
        [this](const juce::FileChooser& fc)
        {
            auto file = fc.getResult();
            if (file != juce::File())
            {
                if (!file.hasFileExtension(".xml"))
                    file = file.withFileExtension(".xml");

                auto state = audioProcessor.apvts.copyState();
                if (auto xml = state.createXml())
                {
                    xml->writeTo(file);
                    refreshPresetList();
                    for (int i = 0; i < userPresetFiles.size(); ++i)
                    {
                        if (userPresetFiles[i] == file)
                        {
                            presetBox.setSelectedId(100 + i, juce::dontSendNotification);
                            break;
                        }
                    }
                }
            }
        });
}

void ScratchAudioProcessorEditor::applyPreset(int presetId)
{
    if (presetId >= 100)
    {
        const int idx = presetId - 100;
        if (idx >= 0 && idx < userPresetFiles.size())
        {
            if (auto xml = juce::XmlDocument::parse(userPresetFiles[idx]))
            {
                if (xml->hasTagName(audioProcessor.apvts.state.getType()))
                    audioProcessor.apvts.replaceState(juce::ValueTree::fromXml(*xml));
            }
        }
        repaint();
        return;
    }

    auto setParam = [this](const char* id, float value)
    {
        if (auto* p = audioProcessor.apvts.getParameter(id))
            p->setValueNotifyingHost(p->convertTo0to1(value));
    };

    const int key = audioProcessor.getSelectedKey();
    if (presetId == 1)
    {
        setParam("tempoSync", 1.0f); setParam("syncLength", 4.0f); // 1 Bar
        setParam("speed", 1.0f); setParam("tone", 85.0f);
        setParam("attack", 0.01f); setParam("release", 0.18f);
        setParam("mix", 100.0f); setParam("output", 0.0f);
        audioProcessor.applyScratchPattern(key, 1);
    }
    else if (presetId == 2)
    {
        setParam("tempoSync", 1.0f); setParam("syncLength", 2.0f); // 1/4
        setParam("speed", 1.5f); setParam("tone", 95.0f);
        setParam("attack", 0.005f); setParam("release", 0.08f);
        setParam("mix", 100.0f); setParam("output", 0.0f);
        audioProcessor.applyScratchPattern(key, 2);
    }
    else if (presetId == 3)
    {
        setParam("tempoSync", 1.0f); setParam("syncLength", 5.0f); // 2 Bars
        setParam("speed", 0.75f); setParam("tone", 60.0f);
        setParam("attack", 0.03f); setParam("release", 0.35f);
        setParam("mix", 90.0f); setParam("output", -1.5f);
        audioProcessor.applyScratchPattern(key, 3);
    }
    repaint();
}

void ScratchAudioProcessorEditor::timerCallback()
{
    smoothedIn += (audioProcessor.getInputLevel() - smoothedIn) * 0.35f;
    smoothedOut += (audioProcessor.getOutputLevel() - smoothedOut) * 0.35f;
    repaint();
}

void ScratchAudioProcessorEditor::drawTempoGrid(juce::Graphics& g, juce::Rectangle<float> area, int syncIdx) const
{
    // Squared tempo-synchronized grid (16 columns aligned with beat subdivisions + horizontal grid lines)
    static constexpr int majorEvery[7] = { 4, 4, 4, 4, 4, 2, 4 };
    const int majorStep = majorEvery[juce::jlimit(0, 6, syncIdx)];

    const float colW = area.getWidth() / 16.0f;
    for (int i = 0; i <= 16; ++i)
    {
        const float x = area.getX() + static_cast<float>(i) * colW;
        const bool isMajor = (i % majorStep == 0);
        g.setColour(juce::Colour(0xFF38BDF8).withAlpha(isMajor ? 0.24f : 0.09f));
        g.drawLine(x, area.getY(), x, area.getBottom(), isMajor ? 1.1f : 0.8f);
    }

    for (int r = 1; r <= 3; ++r)
    {
        const float y = area.getY() + area.getHeight() * (static_cast<float>(r) / 4.0f);
        const bool isCenter = (r == 2);
        g.setColour(juce::Colour(0xFF38BDF8).withAlpha(isCenter ? 0.20f : 0.08f));
        g.drawLine(area.getX(), y, area.getRight(), y, 1.0f);
    }

    g.setColour(juce::Colour(0xFF1E3A5F).withAlpha(0.55f));
    g.drawRect(area, 1.0f);
}

void ScratchAudioProcessorEditor::drawWaveformAndRegion(juce::Graphics& g, const ScratchKeySlot& slot) const
{
    const int selKey = audioProcessor.getSelectedKey();
    const int syncIdx = static_cast<int>(audioProcessor.apvts.getRawParameterValue("syncLength")->load());
    const juce::String label = noteNameForIndex(selKey) + ": " + (slot.loaded ? slot.name : "Empty (click LOAD SAMPLE)");

    g.setColour(juce::Colour(0xFFE2E8F0));
    g.setFont(juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));
    g.drawText(label, 54, 102, 470, 18, juce::Justification::left, true);

    // Host BPM badge inside upper OLED
    g.setColour(juce::Colour(0xFF172536));
    g.fillRoundedRectangle(556.0f, 102.0f, 88.0f, 18.0f, 4.0f);
    g.setColour(juce::Colour(0xFF38BDF8));
    g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
    g.drawText(juce::String(audioProcessor.getHostBpm(), 1) + " BPM", 556, 102, 88, 18, juce::Justification::centred);

    // FULL button inside upper OLED top-right
    g.setColour(juce::Colour(0xFF1E293B));
    g.fillRoundedRectangle(652.0f, 102.0f, 54.0f, 18.0f, 4.0f);
    g.setColour(juce::Colour(0xFF38BDF8).withAlpha(0.75f));
    g.drawRoundedRectangle(652.0f, 102.0f, 54.0f, 18.0f, 4.0f, 1.0f);
    g.setColour(juce::Colour(0xFFE2E8F0));
    g.setFont(juce::Font(juce::FontOptions(9.5f).withStyle("Bold")));
    g.drawText("FULL", 652, 102, 54, 18, juce::Justification::centred);

    const auto area = kWaveformRect.toFloat();
    drawTempoGrid(g, area, syncIdx);

    if (slot.loaded && slot.buffer.getNumSamples() > 0)
    {
        const int total = slot.buffer.getNumSamples();
        const float* data = slot.buffer.getReadPointer(0);
        const float midY = area.getCentreY();
        const float halfH = area.getHeight() * 0.44f;

        const float sx = area.getX() + slot.regionStart * area.getWidth();
        const float ex = area.getX() + slot.regionEnd * area.getWidth();

        g.setColour(juce::Colour(0xFF38BDF8).withAlpha(0.10f));
        g.fillRect(sx, area.getY(), ex - sx, area.getHeight());

        for (int px = 0; px < static_cast<int>(area.getWidth()); ++px)
        {
            const float normX = static_cast<float>(px) / area.getWidth();
            const int sIdx = juce::jlimit(0, total - 1, static_cast<int>(normX * static_cast<float>(total)));
            const float amp = std::abs(data[sIdx]);
            const bool inside = (normX >= slot.regionStart && normX <= slot.regionEnd);

            g.setColour(inside ? juce::Colour(0xFF38BDF8) : juce::Colour(0xFF38BDF8).withAlpha(0.28f));
            const float h = juce::jmax(1.0f, amp * halfH);
            g.drawVerticalLine(static_cast<int>(area.getX()) + px, midY - h, midY + h);
        }

        // START and END markers
        g.setColour(juce::Colour(0xFF7DD3FC));
        g.drawLine(sx, area.getY(), sx, area.getBottom(), 2.0f);
        g.drawLine(ex, area.getY(), ex, area.getBottom(), 2.0f);

        g.setColour(juce::Colour(0xFF0284C7));
        g.fillRoundedRectangle(sx + 2.0f, area.getY() + 2.0f, 38.0f, 13.0f, 2.0f);
        g.fillRoundedRectangle(ex - 34.0f, area.getY() + 2.0f, 32.0f, 13.0f, 2.0f);

        g.setColour(juce::Colours::white);
        g.setFont(juce::Font(juce::FontOptions(8.5f).withStyle("Bold")));
        g.drawText("START", static_cast<int>(sx) + 2, static_cast<int>(area.getY()) + 2, 38, 13, juce::Justification::centred);
        g.drawText("END", static_cast<int>(ex) - 34, static_cast<int>(area.getY()) + 2, 32, 13, juce::Justification::centred);
    }
}

void ScratchAudioProcessorEditor::drawTempoCurveAndMutes(juce::Graphics& g, const ScratchKeySlot& slot) const
{
    auto drawOledTab = [&g](juce::Rectangle<float> r, const juce::String& text, bool active)
    {
        g.setColour(active ? juce::Colour(0xFF0284C7) : juce::Colour(0xFF172536));
        g.fillRoundedRectangle(r, 4.0f);
        g.setColour(active ? juce::Colour(0xFF38BDF8) : juce::Colour(0xFF334155));
        g.drawRoundedRectangle(r, 4.0f, 1.0f);
        g.setColour(active ? juce::Colours::white : juce::Colour(0xFF94A3B8));
        g.setFont(juce::Font(juce::FontOptions(9.5f).withStyle("Bold")));
        g.drawText(text, r, juce::Justification::centred);
    };

    drawOledTab({ 54.0f, 250.0f, 56.0f, 18.0f }, "WAVE", !editingVolTab);
    drawOledTab({ 114.0f, 250.0f, 56.0f, 18.0f }, "VOL", editingVolTab);

    drawOledTab({ 386.0f, 250.0f, 60.0f, 18.0f }, "DIRECT", false);
    drawOledTab({ 450.0f, 250.0f, 60.0f, 18.0f }, "BABY", false);
    drawOledTab({ 514.0f, 250.0f, 60.0f, 18.0f }, "CHIRP", false);
    drawOledTab({ 578.0f, 250.0f, 74.0f, 18.0f }, "TRANSFORM", false);

    // Tempo Ruler
    const int syncIdx = static_cast<int>(audioProcessor.apvts.getRawParameterValue("syncLength")->load());
    g.setColour(juce::Colour(0xFF0B121D));
    g.fillRect(kRulerRect);

    const float colW = static_cast<float>(kCurveRect.getWidth()) / 16.0f;
    for (int i = 0; i < 16; i += 2)
    {
        const float x = static_cast<float>(kRulerRect.getX()) + static_cast<float>(i) * colW;
        g.setColour(juce::Colour(0xFF7DD3FC).withAlpha(0.8f));
        g.setFont(juce::Font(juce::FontOptions(9.0f).withStyle("Bold")));
        g.drawText(juce::String(i / 4 + 1) + "." + juce::String((i % 4) + 1),
                   static_cast<int>(x) + 2, kRulerRect.getY(), 30, 16, juce::Justification::left);
    }

    drawTempoGrid(g, kCurveRect.toFloat(), syncIdx);

    // Mute bands + 16-step mute lane
    const float muteStepW = static_cast<float>(kMuteRect.getWidth()) / 16.0f;
    for (int s = 0; s < 16; ++s)
    {
        const bool muted = slot.muteSteps[static_cast<size_t>(s)];
        if (muted)
        {
            g.setColour(juce::Colour(0xFF38BDF8).withAlpha(0.14f));
            g.fillRect(static_cast<float>(kCurveRect.getX()) + static_cast<float>(s) * colW,
                       static_cast<float>(kCurveRect.getY()), colW, static_cast<float>(kCurveRect.getHeight()));
        }

        const auto stepRect = juce::Rectangle<float>(
            static_cast<float>(kMuteRect.getX()) + static_cast<float>(s) * muteStepW + 1.5f,
            static_cast<float>(kMuteRect.getY()) + 2.0f,
            muteStepW - 3.0f,
            static_cast<float>(kMuteRect.getHeight()) - 4.0f);

        g.setColour(muted ? juce::Colour(0xFF38BDF8) : juce::Colour(0xFF172536));
        g.fillRoundedRectangle(stepRect, 3.0f);
        g.setColour(muted ? juce::Colour(0xFFBAE6FD) : juce::Colour(0xFF334155));
        g.drawRoundedRectangle(stepRect, 3.0f, 1.0f);
    }

    // CLEAR MUTES button
    drawOledTab({ 628.0f, 436.0f, 78.0f, 20.0f }, "CLEAR MUTES", false);

    // Active Curve (WAVE or VOL)
    const auto& pts = editingVolTab ? slot.volCurve : slot.waveCurve;
    juce::Path path;
    const float padY = 10.0f;
    const float usableH = static_cast<float>(kCurveRect.getHeight()) - padY * 2.0f;

    for (int i = 0; i <= 16; ++i)
    {
        const float px = static_cast<float>(kCurveRect.getX()) + static_cast<float>(i) * colW;
        const float py = static_cast<float>(kCurveRect.getBottom()) - padY - pts[static_cast<size_t>(i)] * usableH;
        if (i == 0) path.startNewSubPath(px, py);
        else path.lineTo(px, py);
    }

    g.setColour(editingVolTab ? juce::Colour(0xFF22D3EE) : juce::Colour(0xFF38BDF8));
    g.strokePath(path, juce::PathStrokeType(2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    for (int i = 0; i <= 16; ++i)
    {
        const float px = static_cast<float>(kCurveRect.getX()) + static_cast<float>(i) * colW;
        const float py = static_cast<float>(kCurveRect.getBottom()) - padY - pts[static_cast<size_t>(i)] * usableH;
        g.setColour(editingVolTab ? juce::Colour(0xFFA5F3FC) : juce::Colour(0xFFBAE6FD));
        g.fillEllipse(px - 3.5f, py - 3.5f, 7.0f, 7.0f);
    }

    // Live playhead line
    if (audioProcessor.isPlaying())
    {
        const float phX = static_cast<float>(kCurveRect.getX()) + audioProcessor.getPlayheadNormalized() * static_cast<float>(kCurveRect.getWidth());
        g.setColour(juce::Colours::white.withAlpha(0.85f));
        g.drawLine(phX, static_cast<float>(kCurveRect.getY()), phX, static_cast<float>(kCurveRect.getBottom()), 1.5f);
    }
}

void ScratchAudioProcessorEditor::drawSyncPills(juce::Graphics& g) const
{
    const int activeIdx = juce::jlimit(0, 6, static_cast<int>(audioProcessor.apvts.getRawParameterValue("syncLength")->load()));
    for (int i = 0; i < 7; ++i)
    {
        const auto r = kSyncPillRects[static_cast<size_t>(i)].toFloat();
        const bool active = (i == activeIdx);

        if (active)
        {
            g.setColour(juce::Colour(0xFF38BDF8).withAlpha(0.28f));
            g.fillRoundedRectangle(r.expanded(2.0f), 7.0f);
        }

        g.setColour(active ? juce::Colour(0xFF0284C7) : juce::Colour(0xFF1E293B));
        g.fillRoundedRectangle(r, 6.0f);
        g.setColour(active ? juce::Colour(0xFF7DD3FC) : juce::Colour(0xFF475569));
        g.drawRoundedRectangle(r, 6.0f, 1.2f);

        g.setColour(active ? juce::Colours::white : juce::Colour(0xFFCBD5E1));
        g.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
        g.drawText(kSyncLabels[i], r, juce::Justification::centred);
    }
}

void ScratchAudioProcessorEditor::drawSampleKeyboard(juce::Graphics& g) const
{
    // 1 Octave = 12 keys (7 white keys, 5 black keys)
    const float whiteW = static_cast<float>(kKeyboardRect.getWidth()) / 7.0f;
    const float whiteH = static_cast<float>(kKeyboardRect.getHeight());
    const int selKey = audioProcessor.getSelectedKey();

    int whiteIdx = 0;
    for (int k = 0; k < ScratchAudioProcessor::kNumKeys; ++k)
    {
        if (isBlackKey(k % 12)) continue;
        const auto slot = const_cast<ScratchAudioProcessor&>(audioProcessor).getKeySlotCopy(k);
        const bool selected = (k == selKey);
        const float x = static_cast<float>(kKeyboardRect.getX()) + static_cast<float>(whiteIdx) * whiteW;

        g.setColour(selected ? juce::Colour(0xFFBAE6FD) : juce::Colour(0xFFF8FAFC));
        g.fillRoundedRectangle(x + 1.0f, static_cast<float>(kKeyboardRect.getY()), whiteW - 2.0f, whiteH, 3.0f);
        g.setColour(selected ? juce::Colour(0xFF0284C7) : juce::Colour(0xFF94A3B8));
        g.drawRoundedRectangle(x + 1.0f, static_cast<float>(kKeyboardRect.getY()), whiteW - 2.0f, whiteH, 3.0f, 1.0f);

        g.setColour(juce::Colour(0xFF334155));
        g.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
        g.drawText(noteNameForIndex(k), static_cast<int>(x), static_cast<int>(kKeyboardRect.getBottom()) - 18, static_cast<int>(whiteW), 16, juce::Justification::centred);

        if (slot.loaded)
        {
            g.setColour(juce::Colour(0xFF0284C7));
            g.fillRoundedRectangle(x + whiteW * 0.5f - 8.0f, static_cast<float>(kKeyboardRect.getBottom()) - 23.0f, 16.0f, 3.5f, 1.5f);
        }
        ++whiteIdx;
    }

    // Black keys
    whiteIdx = 0;
    for (int k = 0; k < ScratchAudioProcessor::kNumKeys; ++k)
    {
        if (!isBlackKey(k % 12))
        {
            ++whiteIdx;
            continue;
        }
        const auto slot = const_cast<ScratchAudioProcessor&>(audioProcessor).getKeySlotCopy(k);
        const bool selected = (k == selKey);
        const float bw = whiteW * 0.56f;
        const float bh = whiteH * 0.58f;
        const float bx = static_cast<float>(kKeyboardRect.getX()) + static_cast<float>(whiteIdx) * whiteW - bw * 0.5f;

        g.setColour(selected ? juce::Colour(0xFF0284C7) : juce::Colour(0xFF1E293B));
        g.fillRoundedRectangle(bx, static_cast<float>(kKeyboardRect.getY()), bw, bh, 3.0f);
        g.setColour(selected ? juce::Colour(0xFF7DD3FC) : juce::Colour(0xFF475569));
        g.drawRoundedRectangle(bx, static_cast<float>(kKeyboardRect.getY()), bw, bh, 3.0f, 1.0f);

        if (slot.loaded)
        {
            g.setColour(juce::Colour(0xFF38BDF8));
            g.fillRoundedRectangle(bx + bw * 0.5f - 7.0f, static_cast<float>(kKeyboardRect.getY()) + bh - 8.0f, 14.0f, 3.0f, 1.5f);
        }
    }
}

void ScratchAudioProcessorEditor::drawLedBarVertical(juce::Graphics& g, juce::Rectangle<float> bounds, float level) const
{
    constexpr int numSegments = 14;
    const float segH = bounds.getHeight() / static_cast<float>(numSegments);
    const int lit = static_cast<int>(std::round(juce::jlimit(0.0f, 1.0f, level * 1.25f) * numSegments));

    for (int i = 0; i < numSegments; ++i)
    {
        const int fromBottom = i;
        const float y = bounds.getBottom() - static_cast<float>(fromBottom + 1) * segH + 1.0f;
        auto r = juce::Rectangle<float>(bounds.getX(), y, bounds.getWidth(), segH - 2.0f);
        if (fromBottom < lit)
            g.setColour(fromBottom >= 12 ? juce::Colour(0xFFEF4444) : juce::Colour(0xFF38BDF8));
        else
            g.setColour(juce::Colour(0xFF1E293B));
        g.fillRoundedRectangle(r, 1.0f);
    }
}

void ScratchAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xFF161B22));

    if (bgPlate.isValid())
        g.drawImage(bgPlate, getLocalBounds().toFloat());

    const auto slot = audioProcessor.getKeySlotCopy(audioProcessor.getSelectedKey());
    drawWaveformAndRegion(g, slot);
    drawTempoCurveAndMutes(g, slot);
    drawSyncPills(g);
    drawSampleKeyboard(g);

    drawLedBarVertical(g, { 918.0f, 506.0f, 14.0f, 44.0f }, smoothedIn);
    drawLedBarVertical(g, { 962.0f, 506.0f, 14.0f, 44.0f }, smoothedOut);
}

int ScratchAudioProcessorEditor::hitTestKeyboard(juce::Point<int> pos) const
{
    if (!kKeyboardRect.contains(pos))
        return -1;

    const float whiteW = static_cast<float>(kKeyboardRect.getWidth()) / 7.0f;
    const float whiteH = static_cast<float>(kKeyboardRect.getHeight());

    // Black keys first
    int whiteIdx = 0;
    for (int k = 0; k < ScratchAudioProcessor::kNumKeys; ++k)
    {
        if (!isBlackKey(k % 12)) { ++whiteIdx; continue; }
        const float bw = whiteW * 0.56f;
        const float bh = whiteH * 0.58f;
        const float bx = static_cast<float>(kKeyboardRect.getX()) + static_cast<float>(whiteIdx) * whiteW - bw * 0.5f;
        const juce::Rectangle<float> r(bx, static_cast<float>(kKeyboardRect.getY()), bw, bh);
        if (r.contains(pos.toFloat()))
            return k;
    }

    const int wHit = juce::jlimit(0, 6, static_cast<int>((static_cast<float>(pos.x - kKeyboardRect.getX())) / whiteW));
    whiteIdx = 0;
    for (int k = 0; k < ScratchAudioProcessor::kNumKeys; ++k)
    {
        if (isBlackKey(k % 12)) continue;
        if (whiteIdx == wHit) return k;
        ++whiteIdx;
    }
    return -1;
}

void ScratchAudioProcessorEditor::mouseDown(const juce::MouseEvent& e)
{
    const auto pos = e.getPosition();

    if (kWaveformRect.contains(pos))
    {
        const auto slot = audioProcessor.getKeySlotCopy(audioProcessor.getSelectedKey());
        const float sx = static_cast<float>(kWaveformRect.getX()) + slot.regionStart * static_cast<float>(kWaveformRect.getWidth());
        const float ex = static_cast<float>(kWaveformRect.getX()) + slot.regionEnd * static_cast<float>(kWaveformRect.getWidth());
        dragTarget = (std::abs(static_cast<float>(pos.x) - sx) <= std::abs(static_cast<float>(pos.x) - ex))
                         ? DragTarget::StartMarker
                         : DragTarget::EndMarker;
        mouseDrag(e);
        return;
    }

    if (kCurveRect.contains(pos))
    {
        dragTarget = DragTarget::CurvePoint;
        const float normX = static_cast<float>(pos.x - kCurveRect.getX()) / static_cast<float>(kCurveRect.getWidth());
        draggedPointIndex = juce::jlimit(0, 16, static_cast<int>(std::round(normX * 16.0f)));
        mouseDrag(e);
        return;
    }

    if (kMuteRect.contains(pos))
    {
        dragTarget = DragTarget::MuteStep;
        const float normX = static_cast<float>(pos.x - kMuteRect.getX()) / static_cast<float>(kMuteRect.getWidth());
        const int step = juce::jlimit(0, 15, static_cast<int>(normX * 16.0f));
        const auto slot = audioProcessor.getKeySlotCopy(audioProcessor.getSelectedKey());
        mutePaintState = !slot.muteSteps[static_cast<size_t>(step)];
        audioProcessor.setKeyMuteStep(audioProcessor.getSelectedKey(), step, mutePaintState);
        repaint();
        return;
    }

    const int keyHit = hitTestKeyboard(pos);
    if (keyHit >= 0)
    {
        activeMouseKey = keyHit;
        audioProcessor.triggerNoteFromUI(keyHit, true);
        repaint();
    }
}

void ScratchAudioProcessorEditor::mouseDrag(const juce::MouseEvent& e)
{
    const auto pos = e.getPosition();
    const int selKey = audioProcessor.getSelectedKey();

    if (dragTarget == DragTarget::StartMarker || dragTarget == DragTarget::EndMarker)
    {
        const float norm = juce::jlimit(0.0f, 1.0f, static_cast<float>(pos.x - kWaveformRect.getX()) / static_cast<float>(kWaveformRect.getWidth()));
        const auto slot = audioProcessor.getKeySlotCopy(selKey);
        if (dragTarget == DragTarget::StartMarker)
            audioProcessor.setKeyRegion(selKey, juce::jmin(norm, slot.regionEnd - 0.03f), slot.regionEnd);
        else
            audioProcessor.setKeyRegion(selKey, slot.regionStart, juce::jmax(norm, slot.regionStart + 0.03f));
        repaint();
    }
    else if (dragTarget == DragTarget::CurvePoint && draggedPointIndex >= 0)
    {
        const float normY = juce::jlimit(0.0f, 1.0f, 1.0f - static_cast<float>(pos.y - kCurveRect.getY() - 10) / static_cast<float>(kCurveRect.getHeight() - 20));
        if (editingVolTab)
            audioProcessor.setKeyVolPoint(selKey, draggedPointIndex, normY);
        else
            audioProcessor.setKeyWavePoint(selKey, draggedPointIndex, normY);
        repaint();
    }
    else if (dragTarget == DragTarget::MuteStep)
    {
        const float normX = juce::jlimit(0.0f, 0.999f, static_cast<float>(pos.x - kMuteRect.getX()) / static_cast<float>(kMuteRect.getWidth()));
        const int step = juce::jlimit(0, 15, static_cast<int>(normX * 16.0f));
        audioProcessor.setKeyMuteStep(selKey, step, mutePaintState);
        repaint();
    }
}

void ScratchAudioProcessorEditor::mouseUp(const juce::MouseEvent&)
{
    dragTarget = DragTarget::None;
    draggedPointIndex = -1;
    if (activeMouseKey >= 0)
    {
        audioProcessor.triggerNoteFromUI(activeMouseKey, false);
        activeMouseKey = -1;
    }
}

void ScratchAudioProcessorEditor::resized()
{
    presetBox.setBounds(538, 31, 196, 30);
    initButton.setBounds(744, 31, 68, 30);
    saveButton.setBounds(820, 31, 68, 30);
    bypassButton.setBounds(896, 31, 86, 30);

    fullRegionButton.setBounds(652, 102, 54, 18);

    waveTabButton.setBounds(54, 250, 56, 18);
    volTabButton.setBounds(114, 250, 56, 18);
    directBtn.setBounds(386, 250, 60, 18);
    babyBtn.setBounds(450, 250, 60, 18);
    chirpBtn.setBounds(514, 250, 60, 18);
    transformBtn.setBounds(578, 250, 74, 18);
    clearMutesBtn.setBounds(628, 436, 78, 20);

    tempoSyncButton.setBounds(812, 95, 22, 18);
    for (size_t i = 0; i < syncPillButtons.size(); ++i)
        syncPillButtons[i].setBounds(kSyncPillRects[i]);

    loadSampleButton.setBounds(754, 198, 220, 34);

    // 6 compact 50x50 rotary knobs aligned to exact grid rings on 1024x576 bg_plate.png
    speedSlider.setBounds(780 - 25, 296 - 25, 50, 50);
    toneSlider.setBounds(864 - 25, 296 - 25, 50, 50);
    attackSlider.setBounds(948 - 25, 296 - 25, 50, 50);

    releaseSlider.setBounds(780 - 25, 392 - 25, 50, 50);
    mixSlider.setBounds(864 - 25, 392 - 25, 50, 50);
    outputSlider.setBounds(948 - 25, 392 - 25, 50, 50);
}
