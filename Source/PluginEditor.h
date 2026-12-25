#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"

class AlchemyLookAndFeel : public juce::LookAndFeel_V4
{
public:
    AlchemyLookAndFeel();
    void drawRotarySlider(juce::Graphics&, int x, int y, int width, int height,
                          float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                          juce::Slider&) override;
};

class XYRemixPad : public juce::Component
{
public:
    explicit XYRemixPad(GoatedV2AudioProcessor& p) : proc(p) {}
    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override { updateFrom(e); }
    void mouseDrag(const juce::MouseEvent& e) override { updateFrom(e); }
private:
    void updateFrom(const juce::MouseEvent& e);
    GoatedV2AudioProcessor& proc;
    float px = 0.35f, py = 0.35f;
};

class GoatedV2AudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit GoatedV2AudioProcessorEditor(GoatedV2AudioProcessor&);
    ~GoatedV2AudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void switchTab(int tab);
    void refreshBrowseList();
    void refreshMutateHistory();
    void updateFavButton();

    GoatedV2AudioProcessor& proc;
    AlchemyLookAndFeel lnf;

    // Top bar
    juce::Label titleLbl, subLbl;
    juce::TextButton prevBtn{ "<" }, nextBtn{ ">" }, favBtn{ "Fav" }, panicBtn{ "PANIC" };
    juce::ComboBox presetBox;
    juce::Slider masterSlider;

    // Tab buttons
    juce::TextButton tabBtns[6];
    int activeTab = 0;

    // Page containers
    juce::Component pageMain, pageFx, pageArp, pageMutate, pageBrowse, pageXY;

    // Helper structs for rotary knobs bound to APVTS
    struct KnobItem { std::unique_ptr<juce::Slider> slider; std::unique_ptr<juce::Label> label; std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att; };
    struct ToggleItem { std::unique_ptr<juce::ToggleButton> btn; std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> att; };
    struct ComboItem { std::unique_ptr<juce::ComboBox> box; std::unique_ptr<juce::Label> label; std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> att; };

    std::vector<KnobItem> mainKnobs, fxKnobs, arpKnobs, mutateKnobs;
    std::vector<ToggleItem> fxToggles, arpToggles, mutateToggles;
    std::vector<ComboItem> mainCombos, fxCombos, arpCombos, mutateCombos;

    // Mutate controls
    juce::Slider mutateAmtSlider;
    juce::TextButton mutateBtn{ "MUTATE" }, undoBtn{ "Undo" }, redoBtn{ "Redo" }, revertBtn{ "Revert" };
    juce::ToggleButton maskOsc{ "Osc/Morph" }, maskFlt{ "Filter" }, maskLfo{ "LFOs" }, maskFx{ "FX" }, maskEnv{ "Envs" }, maskGate{ "Gate/Glide" };
    juce::ListBox historyBox;

    // Browse controls
    juce::TextEditor searchEdit;
    juce::ComboBox catFilter;
    juce::TextButton loadPresetBtn{ "Load Selected" };
    juce::ListBox browseList;
    std::vector<int> filteredIndices;

    // XY Pad
    XYRemixPad xyPad;

    // Simple listbox models
    struct BrowseModel : juce::ListBoxModel
    {
        GoatedV2AudioProcessorEditor& ed;
        explicit BrowseModel(GoatedV2AudioProcessorEditor& e) : ed(e) {}
        int getNumRows() override { return static_cast<int>(ed.filteredIndices.size()); }
        void paintListBoxItem(int row, juce::Graphics& g, int w, int h, bool selected) override;
        void listBoxItemDoubleClicked(int row, const juce::MouseEvent&) override;
    } browseModel{ *this };

    struct HistoryModel : juce::ListBoxModel
    {
        GoatedV2AudioProcessorEditor& ed;
        explicit HistoryModel(GoatedV2AudioProcessorEditor& e) : ed(e) {}
        int getNumRows() override { return static_cast<int>(ed.proc.getMutateHistory().size()); }
        void paintListBoxItem(int row, juce::Graphics& g, int w, int h, bool selected) override;
        void listBoxItemClicked(int row, const juce::MouseEvent&) override;
    } historyModel{ *this };

    void addKnob(juce::Component& page, std::vector<KnobItem>& list, const char* id, const char* label);
    void addToggle(juce::Component& page, std::vector<ToggleItem>& list, const char* id, const char* label);
    void addCombo(juce::Component& page, std::vector<ComboItem>& list, const char* id, const char* label, const juce::StringArray& items);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GoatedV2AudioProcessorEditor)
};
