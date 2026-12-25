#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "WaveTables.h"
#include "Effects.h"
#include "Presets.h"
#include <set>
#include <vector>
#include <atomic>

class GoatedV2AudioProcessor : public juce::AudioProcessor
{
public:
    GoatedV2AudioProcessor();
    ~GoatedV2AudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "goatedv2"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.5; }

    int getNumPrograms() override { return static_cast<int>(goated::getFactoryPresets().size()); }
    int getCurrentProgram() override { return currentPresetIndex; }
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    void loadPreset(int index);
    void toggleFavorite(int index);
    bool isFavorite(int index) const { return favorites.count(index) > 0; }
    const std::set<int>& getFavorites() const { return favorites; }

    void panicAllNotes();
    void applyXYRemix(float x01, float y01);

    // Absynth-style constrained mutator with history
    struct MutateSnapshot { juce::String label; goated::PresetParams params; };
    void runMutate(float amount01, int maskFlags);
    void undoMutate();
    void redoMutate();
    void revertOriginal();
    void jumpToHistory(int idx);
    const std::vector<MutateSnapshot>& getMutateHistory() const { return mutateHistory; }
    int getMutateCursor() const { return mutateCursor; }

    // Arp 8-step semitone offsets
    std::array<int, 8> arpSteps{ 0, 3, 7, 10, 12, 7, 3, 0 };
    std::array<float, 8> gateSteps{ 1.0f, 0.0f, 0.85f, 0.2f, 1.0f, 0.1f, 0.9f, 0.15f };

    // Oscilloscope buffer for UI
    static constexpr int kScopeSize = 256;
    std::array<float, kScopeSize> scopeData{};
    std::atomic<int> scopeWritePos{ 0 };

    goated::PresetParams captureCurrentParams() const;
    void applyParams(const goated::PresetParams& p);

private:
    struct Voice
    {
        bool active = false;
        int note = 60;
        float velocity = 1.0f;
        double phase = 0.0, subPhase = 0.0, modPhase = 0.0;
        double uniPhase[4]{ 0, 0, 0, 0 };
        float freq = 440.0f, targetFreq = 440.0f;
        juce::ADSR ampEnv, fltEnv;
        juce::dsp::StateVariableTPTFilter<float> svfL, svfR;
    };

    static constexpr int kMaxVoices = 12;
    std::array<Voice, kMaxVoices> voices;
    goated::dsp::WaveTableBank wavetables;
    goated::dsp::StereoFxRack fxRack;

    double currentSampleRate = 44100.0;
    float lfo1Phase = 0.0f, lfo2Phase = 0.0f, lfo3Phase = 0.0f;
    float gatePhase = 0.0f;
    double arpTimerSec = 0.0;
    int arpStepIdx = 0;
    int activeArpNote = -1;
    std::vector<int> heldNotes;
    float lastMonoFreq = 220.0f;
    juce::Random rng;

    int currentPresetIndex = 0;
    std::set<int> favorites;
    std::vector<MutateSnapshot> mutateHistory;
    int mutateCursor = -1;

    float getParam(const char* id) const noexcept;
    void setParam(const char* id, float rawValue) noexcept;
    void noteOnInternal(int midiNote, float vel);
    void noteOffInternal(int midiNote);
    float evalLfo(int wave, float phase01) const noexcept;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GoatedV2AudioProcessor)
};
