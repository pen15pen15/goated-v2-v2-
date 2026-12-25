#include "PluginEditor.h"

static const juce::Colour kBgDark    (0xff131b24);
static const juce::Colour kPanel     (0xff1f2c3a);
static const juce::Colour kPanelHi   (0xff2c3d4f);
static const juce::Colour kCyan      (0xff4cd6ff);
static const juce::Colour kText      (0xffe6eef6);
static const juce::Colour kMuted     (0xff94a9be);
static const juce::Colour kAmber     (0xffffc857);

AlchemyLookAndFeel::AlchemyLookAndFeel()
{
    setColour(juce::ResizableWindow::backgroundColourId, kBgDark);
    setColour(juce::TextButton::buttonColourId, kPanelHi);
    setColour(juce::TextButton::textColourOffId, kText);
    setColour(juce::ComboBox::backgroundColourId, kPanel);
    setColour(juce::ComboBox::textColourId, kText);
    setColour(juce::ComboBox::outlineColourId, kPanelHi.brighter(0.25f));
    setColour(juce::ListBox::backgroundColourId, kBgDark.brighter(0.05f));
    setColour(juce::TextEditor::backgroundColourId, kPanel);
    setColour(juce::TextEditor::textColourId, kText);
    setColour(juce::Slider::textBoxTextColourId, kText);
    setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
}

void AlchemyLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h,
                                          float sliderPos, float startAngle, float endAngle, juce::Slider&)
{
    auto bounds = juce::Rectangle<float>((float)x, (float)y, (float)w, (float)h).reduced(6.0f);
    auto r = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    auto cx = bounds.getCentreX(), cy = bounds.getCentreY();
    auto angle = startAngle + sliderPos * (endAngle - startAngle);

    g.setColour(juce::Colour(0xff0c1218));
    g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);

    juce::Path bgArc;
    bgArc.addCentredArc(cx, cy, r - 2.0f, r - 2.0f, 0.0f, startAngle, endAngle, true);
    g.setColour(kPanelHi);
    g.strokePath(bgArc, juce::PathStrokeType(3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path valArc;
    valArc.addCentredArc(cx, cy, r - 2.0f, r - 2.0f, 0.0f, startAngle, angle, true);
    g.setColour(kCyan);
    g.strokePath(valArc, juce::PathStrokeType(3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    g.setGradientFill(juce::ColourGradient(kPanelHi.brighter(0.3f), cx, cy - r * 0.7f, kPanel.darker(0.3f), cx, cy + r * 0.7f, false));
    g.fillEllipse(cx - r * 0.72f, cy - r * 0.72f, r * 1.44f, r * 1.44f);

    juce::Path ptr;
    ptr.addRectangle(-1.5f, -r * 0.68f, 3.0f, r * 0.42f);
    g.setColour(kText);
    g.fillPath(ptr, juce::AffineTransform::rotation(angle).translated(cx, cy));
}

void XYRemixPad::paint(juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff101924), 0, 0, juce::Colour(0xff1a2c40), b.getWidth(), b.getHeight(), false));
    g.fillRoundedRectangle(b, 10.0f);
    g.setColour(kPanelHi.brighter(0.25f));
    g.drawRoundedRectangle(b.reduced(0.5f), 10.0f, 1.5f);

    g.setColour(kPanelHi.withAlpha(0.5f));
    for (int i = 1; i < 4; ++i)
    {
        g.drawVerticalLine((int)(b.getWidth() * i * 0.25f), 8.0f, b.getHeight() - 8.0f);
        g.drawHorizontalLine((int)(b.getHeight() * i * 0.25f), 8.0f, b.getWidth() - 8.0f);
    }

    float cx = px * b.getWidth();
    float cy = (1.0f - py) * b.getHeight();
    g.setColour(kCyan.withAlpha(0.25f));
    g.fillEllipse(cx - 28.0f, cy - 28.0f, 56.0f, 56.0f);
    g.setColour(kCyan);
    g.fillEllipse(cx - 9.0f, cy - 9.0f, 18.0f, 18.0f);

    g.setColour(kMuted);
    g.setFont(12.0f);
    g.drawText("X: Morph / Cutoff / Spread / Verb Tone", 12, (int)b.getHeight() - 24, 320, 18, juce::Justification::left);
    g.drawText("Y: FM / Drive / Reso / Delay / Reverb", 12, 8, 320, 18, juce::Justification::left);
}

void XYRemixPad::updateFrom(const juce::MouseEvent& e)
{
    px = std::clamp(e.position.x / std::max(1.0f, (float)getWidth()), 0.0f, 1.0f);
    py = 1.0f - std::clamp(e.position.y / std::max(1.0f, (float)getHeight()), 0.0f, 1.0f);
    proc.applyXYRemix(px, py);
    repaint();
}

void GoatedV2AudioProcessorEditor::BrowseModel::paintListBoxItem(int row, juce::Graphics& g, int w, int h, bool selected)
{
    if (row < 0 || row >= static_cast<int>(ed.filteredIndices.size())) return;
    int idx = ed.filteredIndices[row];
    const auto& pr = goated::getFactoryPresets()[idx];
    if (selected) g.fillAll(kCyan.withAlpha(0.22f));
    else if (row % 2 == 1) g.fillAll(kPanel.withAlpha(0.35f));

    g.setColour(ed.proc.isFavorite(idx) ? kAmber : kMuted);
    g.setFont(13.0f);
    g.drawText(ed.proc.isFavorite(idx) ? "*" : "", 6, 0, 18, h, juce::Justification::centred);
    g.setColour(kText);
    g.drawText(pr.name, 26, 0, 240, h, juce::Justification::left);
    g.setColour(kCyan.withAlpha(0.8f));
    g.drawText(pr.category, 270, 0, 130, h, juce::Justification::left);
    g.setColour(kMuted);
    g.drawText(pr.desc, 410, 0, w - 420, h, juce::Justification::left);
}

void GoatedV2AudioProcessorEditor::BrowseModel::listBoxItemDoubleClicked(int row, const juce::MouseEvent&)
{
    if (row >= 0 && row < static_cast<int>(ed.filteredIndices.size()))
    {
        int idx = ed.filteredIndices[row];
        ed.proc.loadPreset(idx);
        ed.presetBox.setSelectedId(idx + 1, juce::dontSendNotification);
        ed.updateFavButton();
        ed.refreshMutateHistory();
    }
}

void GoatedV2AudioProcessorEditor::HistoryModel::paintListBoxItem(int row, juce::Graphics& g, int w, int h, bool selected)
{
    const auto& hist = ed.proc.getMutateHistory();
    if (row < 0 || row >= static_cast<int>(hist.size())) return;
    if (row == ed.proc.getMutateCursor() || selected) g.fillAll(kCyan.withAlpha(0.25f));
    g.setColour(kText);
    g.setFont(12.5f);
    g.drawText(hist[row].label, 8, 0, w - 16, h, juce::Justification::left);
}

void GoatedV2AudioProcessorEditor::HistoryModel::listBoxItemClicked(int row, const juce::MouseEvent&)
{
    ed.proc.jumpToHistory(row);
    ed.historyBox.repaint();
}

void GoatedV2AudioProcessorEditor::addKnob(juce::Component& page, std::vector<KnobItem>& list, const char* id, const char* label)
{
    KnobItem item;
    item.slider = std::make_unique<juce::Slider>(juce::Slider::RotaryVerticalDrag, juce::Slider::TextBoxBelow);
    item.slider->setTextBoxStyle(juce::Slider::TextBoxBelow, false, 64, 15);
    item.label = std::make_unique<juce::Label>("", label);
    item.label->setJustificationType(juce::Justification::centred);
    item.label->setFont(juce::FontOptions(11.0f, juce::Font::bold));
    item.label->setColour(juce::Label::textColourId, kMuted);
    item.att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, id, *item.slider);
    page.addAndMakeVisible(*item.slider);
    page.addAndMakeVisible(*item.label);
    list.push_back(std::move(item));
}

void GoatedV2AudioProcessorEditor::addToggle(juce::Component& page, std::vector<ToggleItem>& list, const char* id, const char* label)
{
    ToggleItem item;
    item.btn = std::make_unique<juce::ToggleButton>(label);
    item.btn->setColour(juce::ToggleButton::textColourId, kText);
    item.att = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(proc.apvts, id, *item.btn);
    page.addAndMakeVisible(*item.btn);
    list.push_back(std::move(item));
}

void GoatedV2AudioProcessorEditor::addCombo(juce::Component& page, std::vector<ComboItem>& list, const char* id, const char* label, const juce::StringArray& items)
{
    ComboItem item;
    item.box = std::make_unique<juce::ComboBox>();
    for (int i = 0; i < items.size(); ++i) item.box->addItem(items[i], i + 1);
    item.label = std::make_unique<juce::Label>("", label);
    item.label->setFont(juce::FontOptions(11.0f, juce::Font::bold));
    item.label->setColour(juce::Label::textColourId, kMuted);
    item.att = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(proc.apvts, id, *item.box);
    page.addAndMakeVisible(*item.box);
    page.addAndMakeVisible(*item.label);
    list.push_back(std::move(item));
}

GoatedV2AudioProcessorEditor::GoatedV2AudioProcessorEditor(GoatedV2AudioProcessor& p)
    : AudioProcessorEditor(&p), proc(p), xyPad(p)
{
    setLookAndFeel(&lnf);
    setSize(960, 620);

    titleLbl.setText("goatedv2", juce::dontSendNotification);
    titleLbl.setFont(juce::FontOptions(22.0f, juce::Font::bold));
    titleLbl.setColour(juce::Label::textColourId, kText);
    addAndMakeVisible(titleLbl);

    subLbl.setText("Spectral Morph Synth", juce::dontSendNotification);
    subLbl.setFont(juce::FontOptions(11.0f));
    subLbl.setColour(juce::Label::textColourId, kCyan);
    addAndMakeVisible(subLbl);

    const auto& presets = goated::getFactoryPresets();
    for (int i = 0; i < static_cast<int>(presets.size()); ++i)
        presetBox.addItem(juce::String(presets[i].category) + "  |  " + presets[i].name, i + 1);
    presetBox.setSelectedId(proc.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.onChange = [this] {
        int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0) { proc.loadPreset(idx); updateFavButton(); refreshMutateHistory(); }
    };
    addAndMakeVisible(presetBox);

    prevBtn.onClick = [this] {
        int idx = (proc.getCurrentProgram() - 1 + proc.getNumPrograms()) % proc.getNumPrograms();
        proc.loadPreset(idx); presetBox.setSelectedId(idx + 1, juce::dontSendNotification); updateFavButton(); refreshMutateHistory();
    };
    nextBtn.onClick = [this] {
        int idx = (proc.getCurrentProgram() + 1) % proc.getNumPrograms();
        proc.loadPreset(idx); presetBox.setSelectedId(idx + 1, juce::dontSendNotification); updateFavButton(); refreshMutateHistory();
    };
    favBtn.onClick = [this] { proc.toggleFavorite(proc.getCurrentProgram()); updateFavButton(); refreshBrowseList(); };
    panicBtn.onClick = [this] { proc.panicAllNotes(); };
    addAndMakeVisible(prevBtn); addAndMakeVisible(nextBtn); addAndMakeVisible(favBtn); addAndMakeVisible(panicBtn);
    updateFavButton();

    masterSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    masterSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    masterSlider.setRange(0.0, 1.2, 0.01);
    masterSlider.setValue(0.72);
    masterSlider.onValueChange = [this] {
        if (auto* mp = proc.apvts.getParameter("master"))
            mp->setValueNotifyingHost(mp->convertTo0to1((float)masterSlider.getValue()));
    };
    addAndMakeVisible(masterSlider);

    const char* tabNames[6] = { "Main", "FX Rack", "Arp", "Mutate & LFO", "Browse (334)", "XY Remix Pad" };
    for (int i = 0; i < 6; ++i)
    {
        tabBtns[i].setButtonText(tabNames[i]);
        tabBtns[i].onClick = [this, i] { switchTab(i); };
        addAndMakeVisible(tabBtns[i]);
    }

    // Main Page
    juce::StringArray waveNames{ "Razor Saw", "Alien Choir", "Metal Bell", "Comb Teeth", "Pipe Organ", "Grit Pulse", "Acid Bite", "Pure Sine" };
    addCombo(pageMain, mainCombos, "waveA", "Wave A", waveNames);
    addCombo(pageMain, mainCombos, "waveB", "Wave B", waveNames);
    addCombo(pageMain, mainCombos, "modMode", "Mod Mode", { "FM (Sine)", "Ring", "Add" });
    addCombo(pageMain, mainCombos, "filterType", "Filter", { "Lowpass", "Highpass", "Bandpass", "Notch" });
    addKnob(pageMain, mainKnobs, "morph", "Morph");
    addKnob(pageMain, mainKnobs, "oct", "Octave");
    addKnob(pageMain, mainKnobs, "unison", "Unison");
    addKnob(pageMain, mainKnobs, "spread", "Spread");
    addKnob(pageMain, mainKnobs, "modSemi", "Mod Semi");
    addKnob(pageMain, mainKnobs, "fmAmt", "FM Amt");
    addKnob(pageMain, mainKnobs, "subLvl", "Sub");
    addKnob(pageMain, mainKnobs, "noiseLvl", "Noise");
    addKnob(pageMain, mainKnobs, "cutoff", "Cutoff");
    addKnob(pageMain, mainKnobs, "reso", "Reso");
    addKnob(pageMain, mainKnobs, "envAmt", "Flt Env");
    addKnob(pageMain, mainKnobs, "glideMs", "Glide ms");
    addKnob(pageMain, mainKnobs, "ampA", "Amp A");
    addKnob(pageMain, mainKnobs, "ampD", "Amp D");
    addKnob(pageMain, mainKnobs, "ampS", "Amp S");
    addKnob(pageMain, mainKnobs, "ampR", "Amp R");

    // FX Rack Page
    addToggle(pageFx, fxToggles, "driveOn", "Shaper On");
    addToggle(pageFx, fxToggles, "combOn", "Comb On");
    addToggle(pageFx, fxToggles, "chorusOn", "Chorus On");
    addToggle(pageFx, fxToggles, "flangerOn", "Flanger On");
    addToggle(pageFx, fxToggles, "delayOn", "Delay On");
    addToggle(pageFx, fxToggles, "verbOn", "Reverb On");
    addToggle(pageFx, fxToggles, "compOn", "Comp On");
    addCombo(pageFx, fxCombos, "shaperMode", "Shaper", { "Wavefold", "8-Bit Crush", "Rectify", "Warm Clip" });
    addCombo(pageFx, fxCombos, "delayType", "Delay Type", { "Ping-Pong", "Tape", "Slapback", "Triplet" });
    addCombo(pageFx, fxCombos, "verbType", "Reverb Type", { "Cathedral", "Plate", "Room", "Shimmer" });
    addKnob(pageFx, fxKnobs, "drive", "Drive");
    addKnob(pageFx, fxKnobs, "driveTone", "Drive Tone");
    addKnob(pageFx, fxKnobs, "driveMix", "Drive Mix");
    addKnob(pageFx, fxKnobs, "combFreq", "Comb Hz");
    addKnob(pageFx, fxKnobs, "combFb", "Comb FB");
    addKnob(pageFx, fxKnobs, "combMix", "Comb Mix");
    addKnob(pageFx, fxKnobs, "chorusRate", "Chr Rate");
    addKnob(pageFx, fxKnobs, "chorusDepth", "Chr Depth");
    addKnob(pageFx, fxKnobs, "chorusMix", "Chr Mix");
    addKnob(pageFx, fxKnobs, "flangerRate", "Flg Rate");
    addKnob(pageFx, fxKnobs, "flangerFb", "Flg FB");
    addKnob(pageFx, fxKnobs, "flangerMix", "Flg Mix");
    addKnob(pageFx, fxKnobs, "delayTime", "Dly Time");
    addKnob(pageFx, fxKnobs, "delayFb", "Dly FB");
    addKnob(pageFx, fxKnobs, "delayMix", "Dly Mix");
    addKnob(pageFx, fxKnobs, "verbPreDelay", "PreDelay");
    addKnob(pageFx, fxKnobs, "verbTone", "Verb Tone");
    addKnob(pageFx, fxKnobs, "verbMix", "Verb Mix");
    addKnob(pageFx, fxKnobs, "compThresh", "Thresh dB");
    addKnob(pageFx, fxKnobs, "compRatio", "Ratio");
    addKnob(pageFx, fxKnobs, "compMakeup", "Makeup");

    // Arp Page
    addToggle(pageArp, arpToggles, "arpOn", "Arpeggiator On");
    addToggle(pageArp, arpToggles, "gateOn", "Trance Gate On");
    addToggle(pageArp, arpToggles, "monoMode", "MONO / Legato");
    addCombo(pageArp, arpCombos, "arpMode", "Arp Mode", { "UP", "DOWN", "UP / DOWN", "RANDOM", "STEP SEQ" });
    addKnob(pageArp, arpKnobs, "arpBpm", "BPM");
    addKnob(pageArp, arpKnobs, "arpDiv", "Rate Div");
    addKnob(pageArp, arpKnobs, "arpOct", "Octaves");
    addKnob(pageArp, arpKnobs, "arpGate", "Gate %");
    addKnob(pageArp, arpKnobs, "gateRate", "Gate Rate");
    addKnob(pageArp, arpKnobs, "glideMs", "Glide ms");

    // Mutate & LFO Page
    addCombo(pageMutate, mutateCombos, "lfoWave", "LFO1 Wave", { "Sine", "Tri", "Saw", "Square" });
    addCombo(pageMutate, mutateCombos, "lfoTarget", "LFO1 Target", { "Pitch", "Cutoff", "Morph", "FM", "Amp" });
    addToggle(pageMutate, mutateToggles, "lfo2On", "LFO2 On");
    addToggle(pageMutate, mutateToggles, "lfo3On", "LFO3 On");
    addKnob(pageMutate, mutateKnobs, "lfoRate", "LFO1 Rate");
    addKnob(pageMutate, mutateKnobs, "lfoDepth", "LFO1 Depth");
    addKnob(pageMutate, mutateKnobs, "lfo2Rate", "LFO2 Rate");
    addKnob(pageMutate, mutateKnobs, "lfo2Depth", "LFO2 Depth");
    addKnob(pageMutate, mutateKnobs, "lfo3Rate", "LFO3 Rate");
    addKnob(pageMutate, mutateKnobs, "lfo3Depth", "LFO3 Depth");

    mutateAmtSlider.setRange(0.1, 1.0, 0.01);
    mutateAmtSlider.setValue(0.55);
    mutateAmtSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 48, 22);
    for (auto* t : { &maskOsc, &maskFlt, &maskLfo, &maskFx, &maskEnv, &maskGate })
    {
        t->setToggleState(true, juce::dontSendNotification);
        pageMutate.addAndMakeVisible(*t);
    }
    mutateBtn.onClick = [this] {
        int mask = (maskOsc.getToggleState() ? 1 : 0) | (maskFlt.getToggleState() ? 2 : 0) |
                   (maskLfo.getToggleState() ? 4 : 0) | (maskFx.getToggleState() ? 8 : 0) |
                   (maskEnv.getToggleState() ? 16 : 0) | (maskGate.getToggleState() ? 32 : 0);
        if (mask == 0) mask = 63;
        proc.runMutate((float)mutateAmtSlider.getValue(), mask);
        refreshMutateHistory();
    };
    undoBtn.onClick = [this] { proc.undoMutate(); refreshMutateHistory(); };
    redoBtn.onClick = [this] { proc.redoMutate(); refreshMutateHistory(); };
    revertBtn.onClick = [this] { proc.revertOriginal(); refreshMutateHistory(); };
    pageMutate.addAndMakeVisible(mutateAmtSlider);
    pageMutate.addAndMakeVisible(mutateBtn);
    pageMutate.addAndMakeVisible(undoBtn);
    pageMutate.addAndMakeVisible(redoBtn);
    pageMutate.addAndMakeVisible(revertBtn);
    historyBox.setModel(&historyModel);
    historyBox.setRowHeight(22);
    pageMutate.addAndMakeVisible(historyBox);

    // Browse Page
    searchEdit.setTextToShowWhenEmpty("Search 334 presets...", kMuted);
    searchEdit.onTextChange = [this] { refreshBrowseList(); };
    const auto& cats = goated::getCategories();
    for (int i = 0; i < static_cast<int>(cats.size()); ++i) catFilter.addItem(cats[i], i + 1);
    catFilter.setSelectedId(1, juce::dontSendNotification);
    catFilter.onChange = [this] { refreshBrowseList(); };
    loadPresetBtn.onClick = [this] {
        int row = browseList.getSelectedRow();
        if (row >= 0 && row < static_cast<int>(filteredIndices.size()))
        {
            int idx = filteredIndices[row];
            proc.loadPreset(idx);
            presetBox.setSelectedId(idx + 1, juce::dontSendNotification);
            updateFavButton();
            refreshMutateHistory();
        }
    };
    browseList.setModel(&browseModel);
    browseList.setRowHeight(24);
    pageBrowse.addAndMakeVisible(searchEdit);
    pageBrowse.addAndMakeVisible(catFilter);
    pageBrowse.addAndMakeVisible(loadPresetBtn);
    pageBrowse.addAndMakeVisible(browseList);

    // XY Remix Page
    pageXY.addAndMakeVisible(xyPad);

    addAndMakeVisible(pageMain);
    addChildComponent(pageFx);
    addChildComponent(pageArp);
    addChildComponent(pageMutate);
    addChildComponent(pageBrowse);
    addChildComponent(pageXY);

    refreshBrowseList();
    refreshMutateHistory();
    switchTab(0);
    resized();
    startTimerHz(25);
}

GoatedV2AudioProcessorEditor::~GoatedV2AudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void GoatedV2AudioProcessorEditor::switchTab(int tab)
{
    activeTab = tab;
    juce::Component* pages[6] = { &pageMain, &pageFx, &pageArp, &pageMutate, &pageBrowse, &pageXY };
    for (int i = 0; i < 6; ++i)
    {
        pages[i]->setVisible(i == tab);
        tabBtns[i].setColour(juce::TextButton::buttonColourId, i == tab ? kCyan.darker(0.45f) : kPanelHi);
    }
    repaint();
}

void GoatedV2AudioProcessorEditor::updateFavButton()
{
    bool isFav = proc.isFavorite(proc.getCurrentProgram());
    favBtn.setButtonText(isFav ? "FAV *" : "Fav");
    favBtn.setColour(juce::TextButton::textColourOffId, isFav ? kAmber : kText);
}

void GoatedV2AudioProcessorEditor::refreshBrowseList()
{
    filteredIndices.clear();
    juce::String q = searchEdit.getText().trim().toLowerCase();
    juce::String cat = catFilter.getText();
    const auto& all = goated::getFactoryPresets();
    for (int i = 0; i < static_cast<int>(all.size()); ++i)
    {
        const auto& pr = all[i];
        if (cat == "Favorites" && !proc.isFavorite(i)) continue;
        if (cat != "All" && cat != "Favorites" && cat != pr.category) continue;
        if (q.isNotEmpty() && !juce::String(pr.name).toLowerCase().contains(q) && !juce::String(pr.category).toLowerCase().contains(q)) continue;
        filteredIndices.push_back(i);
    }
    browseList.updateContent();
    browseList.repaint();
}

void GoatedV2AudioProcessorEditor::refreshMutateHistory()
{
    historyBox.updateContent();
    historyBox.repaint();
}

void GoatedV2AudioProcessorEditor::timerCallback()
{
    repaint(720, 10, 224, 48); // scope area
}

void GoatedV2AudioProcessorEditor::paint(juce::Graphics& g)
{
    g.setGradientFill(juce::ColourGradient(kBgDark.brighter(0.08f), 0, 0, kBgDark, 0, (float)getHeight(), false));
    g.fillAll();

    // Top aluminum bar
    g.setColour(kPanel);
    g.fillRoundedRectangle(12.0f, 8.0f, (float)getWidth() - 24.0f, 52.0f, 8.0f);
    g.setColour(kPanelHi.brighter(0.2f));
    g.drawRoundedRectangle(12.0f, 8.0f, (float)getWidth() - 24.0f, 52.0f, 8.0f, 1.0f);

    // Live oscilloscope
    juce::Rectangle<float> sc(722.0f, 14.0f, 214.0f, 40.0f);
    g.setColour(juce::Colour(0xff0b1118));
    g.fillRoundedRectangle(sc, 6.0f);
    juce::Path path;
    int wp = proc.scopeWritePos.load();
    for (int i = 0; i < 128; ++i)
    {
        float s = proc.scopeData[(wp + i * 2) % GoatedV2AudioProcessor::kScopeSize];
        float px = sc.getX() + (i / 127.0f) * sc.getWidth();
        float py = sc.getCentreY() - std::clamp(s, -1.0f, 1.0f) * (sc.getHeight() * 0.42f);
        if (i == 0) path.startNewSubPath(px, py);
        else path.lineTo(px, py);
    }
    g.setColour(kCyan);
    g.strokePath(path, juce::PathStrokeType(1.6f));
}

void GoatedV2AudioProcessorEditor::resized()
{
    titleLbl.setBounds(24, 10, 128, 28);
    subLbl.setBounds(25, 34, 140, 18);

    prevBtn.setBounds(172, 19, 28, 28);
    presetBox.setBounds(204, 19, 280, 28);
    nextBtn.setBounds(488, 19, 28, 28);
    favBtn.setBounds(522, 19, 52, 28);
    panicBtn.setBounds(580, 19, 56, 28);
    masterSlider.setBounds(642, 21, 74, 24);

    int tx = 16;
    for (int i = 0; i < 6; ++i)
    {
        tabBtns[i].setBounds(tx, 70, 148, 30);
        tx += 156;
    }

    auto body = getLocalBounds().withTrimmedTop(110).reduced(14, 6);
    for (auto* p : { &pageMain, &pageFx, &pageArp, &pageMutate, &pageBrowse, &pageXY })
        p->setBounds(body);

    auto layoutKnobs = [](std::vector<KnobItem>& knobs, int startY, int cols, int cw = 112, int ch = 104)
    {
        for (int i = 0; i < static_cast<int>(knobs.size()); ++i)
        {
            int r = i / cols, c = i % cols;
            knobs[i].label->setBounds(c * cw + 12, startY + r * ch, cw - 8, 16);
            knobs[i].slider->setBounds(c * cw + 16, startY + r * ch + 16, cw - 16, ch - 20);
        }
    };

    // Main
    for (int i = 0; i < static_cast<int>(mainCombos.size()); ++i)
    {
        mainCombos[i].label->setBounds(16 + i * 226, 4, 210, 16);
        mainCombos[i].box->setBounds(16 + i * 226, 22, 210, 26);
    }
    layoutKnobs(mainKnobs, 66, 8, 112, 118);

    // FX
    for (int i = 0; i < static_cast<int>(fxToggles.size()); ++i)
        fxToggles[i].btn->setBounds(16 + i * 128, 4, 120, 24);
    for (int i = 0; i < static_cast<int>(fxCombos.size()); ++i)
    {
        fxCombos[i].label->setBounds(16 + i * 290, 34, 270, 16);
        fxCombos[i].box->setBounds(16 + i * 290, 52, 270, 26);
    }
    layoutKnobs(fxKnobs, 92, 7, 126, 122);

    // Arp
    for (int i = 0; i < static_cast<int>(arpToggles.size()); ++i)
        arpToggles[i].btn->setBounds(16 + i * 180, 12, 170, 26);
    for (int i = 0; i < static_cast<int>(arpCombos.size()); ++i)
    {
        arpCombos[i].label->setBounds(16, 56, 240, 16);
        arpCombos[i].box->setBounds(16, 76, 240, 28);
    }
    layoutKnobs(arpKnobs, 128, 6, 145, 138);

    // Mutate
    for (int i = 0; i < static_cast<int>(mutateCombos.size()); ++i)
    {
        mutateCombos[i].label->setBounds(16 + i * 180, 6, 166, 16);
        mutateCombos[i].box->setBounds(16 + i * 180, 24, 166, 26);
    }
    for (int i = 0; i < static_cast<int>(mutateToggles.size()); ++i)
        mutateToggles[i].btn->setBounds(390 + i * 110, 24, 100, 26);
    layoutKnobs(mutateKnobs, 62, 6, 148, 108);

    mutateAmtSlider.setBounds(16, 186, 260, 26);
    mutateBtn.setBounds(288, 184, 120, 30);
    undoBtn.setBounds(418, 184, 76, 30);
    redoBtn.setBounds(502, 184, 76, 30);
    revertBtn.setBounds(586, 184, 86, 30);

    juce::ToggleButton* masks[6] = { &maskOsc, &maskFlt, &maskLfo, &maskFx, &maskEnv, &maskGate };
    for (int i = 0; i < 6; ++i) masks[i]->setBounds(16 + i * 124, 224, 116, 24);
    historyBox.setBounds(16, 258, body.getWidth() - 32, body.getHeight() - 268);

    // Browse
    searchEdit.setBounds(16, 8, 420, 28);
    catFilter.setBounds(448, 8, 220, 28);
    loadPresetBtn.setBounds(680, 8, 140, 28);
    browseList.setBounds(16, 46, body.getWidth() - 32, body.getHeight() - 56);

    // XY
    xyPad.setBounds(20, 16, body.getWidth() - 40, body.getHeight() - 32);
}
