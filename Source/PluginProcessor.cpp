#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>
#include <algorithm>

static float noteToFreq(int midiNote) noexcept
{
    return 440.0f * std::pow(2.0f, (midiNote - 69) / 12.0f);
}

GoatedV2AudioProcessor::GoatedV2AudioProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMS", createParameterLayout())
{
    loadPreset(0);
}

juce::AudioProcessorValueTreeState::ParameterLayout GoatedV2AudioProcessor::createParameterLayout()
{
    using P = juce::AudioProcessorValueTreeState::ParameterLayout;
    P layout;

    auto addF = [&](const char* id, const char* name, float mn, float mx, float def, float skew = 1.0f)
    {
        juce::NormalisableRange<float> r(mn, mx, 0.0001f, skew);
        layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{ id, 1 }, name, r, def));
    };
    auto addI = [&](const char* id, const char* name, int mn, int mx, int def)
    {
        layout.add(std::make_unique<juce::AudioParameterInt>(juce::ParameterID{ id, 1 }, name, mn, mx, def));
    };
    auto addB = [&](const char* id, const char* name, bool def)
    {
        layout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{ id, 1 }, name, def));
    };

    // Osc / Morph
    addI("waveA", "Wave A", 0, 7, 0);
    addI("waveB", "Wave B", 0, 7, 6);
    addF("morph", "Morph", 0.0f, 1.0f, 0.35f);
    addI("oct", "Octave", -2, 2, 0);
    addI("unison", "Unison", 1, 5, 5);
    addF("spread", "Spread", 0.0f, 100.0f, 40.0f);
    addI("modMode", "Mod Mode", 0, 2, 0);
    addI("modSemi", "Mod Semi", -24, 24, -12);
    addF("fmAmt", "FM Amount", 0.0f, 1.0f, 0.22f);
    addF("modMix", "Mod Mix", 0.0f, 1.0f, 0.45f);
    addF("subLvl", "Sub Level", 0.0f, 1.0f, 0.42f);
    addF("noiseLvl", "Noise Level", 0.0f, 1.0f, 0.08f);

    // Filter
    addI("filterType", "Filter Type", 0, 3, 0);
    addF("cutoff", "Cutoff", 80.0f, 18000.0f, 1850.0f, 0.35f);
    addF("reso", "Resonance", 0.3f, 12.0f, 3.2f);
    addF("envAmt", "Filter Env", -1.0f, 1.0f, 0.52f);

    // ADSR
    addF("ampA", "Amp Attack", 0.002f, 4.0f, 0.015f, 0.4f);
    addF("ampD", "Amp Decay", 0.02f, 4.0f, 0.42f, 0.4f);
    addF("ampS", "Amp Sustain", 0.0f, 1.0f, 0.82f);
    addF("ampR", "Amp Release", 0.03f, 6.0f, 0.68f, 0.4f);
    addF("fltA", "Flt Attack", 0.002f, 4.0f, 0.02f, 0.4f);
    addF("fltD", "Flt Decay", 0.02f, 4.0f, 0.45f, 0.4f);
    addF("fltS", "Flt Sustain", 0.0f, 1.0f, 0.35f);
    addF("fltR", "Flt Release", 0.03f, 6.0f, 0.55f, 0.4f);

    // LFO 1-3
    addI("lfoWave", "LFO1 Wave", 0, 3, 0);
    addI("lfoTarget", "LFO1 Target", 0, 4, 0);
    addF("lfoRate", "LFO1 Rate", 0.05f, 20.0f, 1.6f, 0.4f);
    addF("lfoDepth", "LFO1 Depth", 0.0f, 1.0f, 0.14f);
    addB("lfo2On", "LFO2 On", false);
    addI("lfo2Wave", "LFO2 Wave", 0, 3, 1);
    addI("lfo2Tgt", "LFO2 Target", 0, 5, 1);
    addF("lfo2Rate", "LFO2 Rate", 0.05f, 20.0f, 0.8f, 0.4f);
    addF("lfo2Depth", "LFO2 Depth", 0.0f, 1.0f, 0.32f);
    addB("lfo3On", "LFO3 On", false);
    addI("lfo3Wave", "LFO3 Wave", 0, 3, 2);
    addI("lfo3Tgt", "LFO3 Target", 0, 5, 2);
    addF("lfo3Rate", "LFO3 Rate", 0.05f, 20.0f, 2.4f, 0.4f);
    addF("lfo3Depth", "LFO3 Depth", 0.0f, 1.0f, 0.28f);

    // FX Rack
    addB("driveOn", "Drive On", true);
    addI("shaperMode", "Shaper Mode", 0, 3, 0);
    addF("drive", "Drive", 0.0f, 1.0f, 0.32f);
    addF("driveTone", "Drive Tone", 0.0f, 1.0f, 0.75f);
    addF("driveMix", "Drive Mix", 0.0f, 1.0f, 0.85f);

    addB("combOn", "Comb On", false);
    addF("combMix", "Comb Mix", 0.0f, 1.0f, 0.1f);
    addF("combFreq", "Comb Freq", 55.0f, 1200.0f, 180.0f, 0.4f);
    addF("combFb", "Comb Feedback", 0.0f, 0.62f, 0.48f);

    addB("chorusOn", "Chorus On", true);
    addF("chorusRate", "Chorus Rate", 0.05f, 5.0f, 0.75f);
    addF("chorusDepth", "Chorus Depth", 0.0f, 1.0f, 0.45f);
    addF("chorusMix", "Chorus Mix", 0.0f, 1.0f, 0.28f);

    addB("flangerOn", "Flanger On", false);
    addF("flangerRate", "Flanger Rate", 0.05f, 4.0f, 0.35f);
    addF("flangerDepth", "Flanger Depth", 0.0f, 1.0f, 0.55f);
    addF("flangerFb", "Flanger Feedback", 0.0f, 0.78f, 0.52f);
    addF("flangerMix", "Flanger Mix", 0.0f, 1.0f, 0.26f);

    addB("delayOn", "Delay On", true);
    addI("delayType", "Delay Type", 0, 3, 0);
    addF("delayTime", "Delay Time", 0.04f, 1.2f, 0.4f);
    addF("delayFb", "Delay Feedback", 0.0f, 0.85f, 0.46f);
    addF("delayMix", "Delay Mix", 0.0f, 1.0f, 0.3f);
    addF("delayTone", "Delay Tone", 0.0f, 1.0f, 0.48f);
    addF("delaySpread", "Delay Spread", 0.0f, 1.0f, 0.75f);

    addB("verbOn", "Reverb On", true);
    addI("verbType", "Reverb Type", 0, 3, 0);
    addF("verbMix", "Reverb Mix", 0.0f, 1.0f, 0.55f);
    addF("verbTone", "Reverb Tone", 0.0f, 1.0f, 0.65f);
    addF("verbPreDelay", "Reverb PreDelay", 0.0f, 0.15f, 0.025f);

    addB("compOn", "Comp On", true);
    addF("compThresh", "Comp Thresh", -40.0f, 0.0f, -18.0f);
    addF("compRatio", "Comp Ratio", 1.0f, 16.0f, 4.0f);
    addF("compAttack", "Comp Attack", 0.001f, 0.08f, 0.008f);
    addF("compMakeup", "Comp Makeup", 0.5f, 2.5f, 1.35f);

    // Gate, Glide, Arp, Master
    addB("gateOn", "Gate On", false);
    addF("gateRate", "Gate Rate", 1.0f, 24.0f, 8.0f);
    addB("monoMode", "Mono Mode", false);
    addF("glideMs", "Glide ms", 0.0f, 600.0f, 0.0f, 0.5f);

    addB("arpOn", "Arp On", false);
    addI("arpMode", "Arp Mode", 0, 4, 0);
    addF("arpDiv", "Arp Div", 0.25f, 1.0f, 0.5f);
    addI("arpOct", "Arp Octaves", 1, 3, 2);
    addF("arpBpm", "Arp BPM", 65.0f, 195.0f, 128.0f);
    addF("arpGate", "Arp Gate", 15.0f, 95.0f, 55.0f);

    addF("master", "Master", 0.0f, 1.2f, 0.72f);

    return layout;
}

float GoatedV2AudioProcessor::getParam(const char* id) const noexcept
{
    if (auto* v = apvts.getRawParameterValue(id)) return v->load();
    return 0.0f;
}

void GoatedV2AudioProcessor::setParam(const char* id, float rawValue) noexcept
{
    if (auto* p = apvts.getParameter(id))
        p->setValueNotifyingHost(p->convertTo0to1(rawValue));
}

bool GoatedV2AudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void GoatedV2AudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    fxRack.prepare(sampleRate, samplesPerBlock);
    juce::dsp::ProcessSpec spec{ sampleRate, static_cast<juce::uint32>(samplesPerBlock), 1 };
    for (auto& v : voices)
    {
        v.ampEnv.setSampleRate(sampleRate);
        v.fltEnv.setSampleRate(sampleRate);
        v.svfL.prepare(spec);
        v.svfR.prepare(spec);
    }
}

void GoatedV2AudioProcessor::setCurrentProgram(int index)
{
    loadPreset(index);
}

const juce::String GoatedV2AudioProcessor::getProgramName(int index)
{
    const auto& list = goated::getFactoryPresets();
    if (index >= 0 && index < static_cast<int>(list.size()))
        return list[index].name;
    return "Init";
}

void GoatedV2AudioProcessor::loadPreset(int index)
{
    const auto& list = goated::getFactoryPresets();
    if (list.empty()) return;
    currentPresetIndex = std::clamp(index, 0, static_cast<int>(list.size()) - 1);
    const auto& pr = list[currentPresetIndex];
    applyParams(pr.p);

    // Deterministic musical arp pattern per preset index
    static const std::array<int, 8> kPatterns[6] = {
        { 0, 3, 7, 12, 7, 3, 0, 7 },
        { 0, 12, 3, 10, 7, 12, 5, 3 },
        { 0, 0, 7, 0, 10, 7, 3, 12 },
        { 0, 2, 3, 7, 8, 7, 3, 2 },
        { 0, 7, 12, 15, 12, 7, 3, 0 },
        { 0, -5, 0, 3, 7, 3, 0, 12 }
    };
    arpSteps = kPatterns[currentPresetIndex % 6];

    mutateHistory.clear();
    mutateHistory.push_back({ juce::String("Original: ") + pr.name, pr.p });
    mutateCursor = 0;
}

void GoatedV2AudioProcessor::toggleFavorite(int index)
{
    if (favorites.count(index)) favorites.erase(index);
    else favorites.insert(index);
}

void GoatedV2AudioProcessor::panicAllNotes()
{
    heldNotes.clear();
    activeArpNote = -1;
    for (auto& v : voices)
    {
        v.active = false;
        v.ampEnv.reset();
        v.fltEnv.reset();
    }
    fxRack.reset();
}

goated::PresetParams GoatedV2AudioProcessor::captureCurrentParams() const
{
    goated::PresetParams p{};
    p.waveA = static_cast<int>(getParam("waveA"));
    p.waveB = static_cast<int>(getParam("waveB"));
    p.morph = getParam("morph");
    p.oct = static_cast<int>(getParam("oct"));
    p.unison = static_cast<int>(getParam("unison"));
    p.spread = getParam("spread");
    p.modMode = static_cast<int>(getParam("modMode"));
    p.modSemi = static_cast<int>(getParam("modSemi"));
    p.fmAmt = getParam("fmAmt");
    p.modMix = getParam("modMix");
    p.subLvl = getParam("subLvl");
    p.noiseLvl = getParam("noiseLvl");
    p.filterType = static_cast<int>(getParam("filterType"));
    p.cutoff = getParam("cutoff");
    p.reso = getParam("reso");
    p.envAmt = getParam("envAmt");
    p.ampA = getParam("ampA"); p.ampD = getParam("ampD"); p.ampS = getParam("ampS"); p.ampR = getParam("ampR");
    p.fltA = getParam("fltA"); p.fltD = getParam("fltD"); p.fltS = getParam("fltS"); p.fltR = getParam("fltR");
    p.lfoWave = static_cast<int>(getParam("lfoWave"));
    p.lfoTarget = static_cast<int>(getParam("lfoTarget"));
    p.lfoRate = getParam("lfoRate"); p.lfoDepth = getParam("lfoDepth");
    p.lfo2On = getParam("lfo2On") > 0.5f;
    p.lfo2Wave = static_cast<int>(getParam("lfo2Wave"));
    p.lfo2Tgt = static_cast<int>(getParam("lfo2Tgt"));
    p.lfo2Rate = getParam("lfo2Rate"); p.lfo2Depth = getParam("lfo2Depth");
    p.lfo3On = getParam("lfo3On") > 0.5f;
    p.lfo3Wave = static_cast<int>(getParam("lfo3Wave"));
    p.lfo3Tgt = static_cast<int>(getParam("lfo3Tgt"));
    p.lfo3Rate = getParam("lfo3Rate"); p.lfo3Depth = getParam("lfo3Depth");
    p.driveOn = getParam("driveOn") > 0.5f;
    p.shaperMode = static_cast<int>(getParam("shaperMode"));
    p.drive = getParam("drive"); p.driveTone = getParam("driveTone"); p.driveMix = getParam("driveMix");
    p.combOn = getParam("combOn") > 0.5f;
    p.combMix = getParam("combMix"); p.combFreq = getParam("combFreq"); p.combFb = getParam("combFb");
    p.chorusOn = getParam("chorusOn") > 0.5f;
    p.chorusRate = getParam("chorusRate"); p.chorusDepth = getParam("chorusDepth"); p.chorusMix = getParam("chorusMix");
    p.flangerOn = getParam("flangerOn") > 0.5f;
    p.flangerRate = getParam("flangerRate"); p.flangerDepth = getParam("flangerDepth");
    p.flangerFb = getParam("flangerFb"); p.flangerMix = getParam("flangerMix");
    p.delayOn = getParam("delayOn") > 0.5f;
    p.delayType = static_cast<int>(getParam("delayType"));
    p.delayTime = getParam("delayTime"); p.delayFb = getParam("delayFb"); p.delayMix = getParam("delayMix");
    p.delayTone = getParam("delayTone"); p.delaySpread = getParam("delaySpread");
    p.verbOn = getParam("verbOn") > 0.5f;
    p.verbType = static_cast<int>(getParam("verbType"));
    p.verbMix = getParam("verbMix"); p.verbTone = getParam("verbTone"); p.verbPreDelay = getParam("verbPreDelay");
    p.compOn = getParam("compOn") > 0.5f;
    p.compThresh = getParam("compThresh"); p.compRatio = getParam("compRatio");
    p.compAttack = getParam("compAttack"); p.compMakeup = getParam("compMakeup");
    p.gateOn = getParam("gateOn") > 0.5f; p.gateRate = getParam("gateRate");
    p.monoMode = getParam("monoMode") > 0.5f; p.glideMs = getParam("glideMs");
    p.arpOnPreset = getParam("arpOn") > 0.5f;
    p.arpMode = static_cast<int>(getParam("arpMode"));
    p.arpDiv = getParam("arpDiv"); p.arpOct = static_cast<int>(getParam("arpOct"));
    p.arpBpm = getParam("arpBpm"); p.arpGate = getParam("arpGate");
    p.master = getParam("master");
    p.gateSteps = gateSteps;
    return p;
}

void GoatedV2AudioProcessor::applyParams(const goated::PresetParams& p)
{
    setParam("waveA", (float)p.waveA); setParam("waveB", (float)p.waveB);
    setParam("morph", p.morph); setParam("oct", (float)p.oct);
    setParam("unison", (float)p.unison); setParam("spread", p.spread);
    setParam("modMode", (float)p.modMode); setParam("modSemi", (float)p.modSemi);
    setParam("fmAmt", p.fmAmt); setParam("modMix", p.modMix);
    setParam("subLvl", p.subLvl); setParam("noiseLvl", p.noiseLvl);
    setParam("filterType", (float)p.filterType); setParam("cutoff", p.cutoff);
    setParam("reso", p.reso); setParam("envAmt", p.envAmt);
    setParam("ampA", p.ampA); setParam("ampD", p.ampD); setParam("ampS", p.ampS); setParam("ampR", p.ampR);
    setParam("fltA", p.fltA); setParam("fltD", p.fltD); setParam("fltS", p.fltS); setParam("fltR", p.fltR);
    setParam("lfoWave", (float)p.lfoWave); setParam("lfoTarget", (float)p.lfoTarget);
    setParam("lfoRate", p.lfoRate); setParam("lfoDepth", p.lfoDepth);
    setParam("lfo2On", p.lfo2On ? 1.f : 0.f); setParam("lfo2Wave", (float)p.lfo2Wave);
    setParam("lfo2Tgt", (float)p.lfo2Tgt); setParam("lfo2Rate", p.lfo2Rate); setParam("lfo2Depth", p.lfo2Depth);
    setParam("lfo3On", p.lfo3On ? 1.f : 0.f); setParam("lfo3Wave", (float)p.lfo3Wave);
    setParam("lfo3Tgt", (float)p.lfo3Tgt); setParam("lfo3Rate", p.lfo3Rate); setParam("lfo3Depth", p.lfo3Depth);
    setParam("driveOn", p.driveOn ? 1.f : 0.f); setParam("shaperMode", (float)p.shaperMode);
    setParam("drive", p.drive); setParam("driveTone", p.driveTone); setParam("driveMix", p.driveMix);
    setParam("combOn", p.combOn ? 1.f : 0.f); setParam("combMix", p.combMix);
    setParam("combFreq", p.combFreq); setParam("combFb", p.combFb);
    setParam("chorusOn", p.chorusOn ? 1.f : 0.f); setParam("chorusRate", p.chorusRate);
    setParam("chorusDepth", p.chorusDepth); setParam("chorusMix", p.chorusMix);
    setParam("flangerOn", p.flangerOn ? 1.f : 0.f); setParam("flangerRate", p.flangerRate);
    setParam("flangerDepth", p.flangerDepth); setParam("flangerFb", p.flangerFb); setParam("flangerMix", p.flangerMix);
    setParam("delayOn", p.delayOn ? 1.f : 0.f); setParam("delayType", (float)p.delayType);
    setParam("delayTime", p.delayTime); setParam("delayFb", p.delayFb);
    setParam("delayMix", p.delayMix); setParam("delayTone", p.delayTone); setParam("delaySpread", p.delaySpread);
    setParam("verbOn", p.verbOn ? 1.f : 0.f); setParam("verbType", (float)p.verbType);
    setParam("verbMix", p.verbMix); setParam("verbTone", p.verbTone); setParam("verbPreDelay", p.verbPreDelay);
    setParam("compOn", p.compOn ? 1.f : 0.f); setParam("compThresh", p.compThresh);
    setParam("compRatio", p.compRatio); setParam("compAttack", p.compAttack); setParam("compMakeup", p.compMakeup);
    setParam("gateOn", p.gateOn ? 1.f : 0.f); setParam("gateRate", p.gateRate);
    setParam("monoMode", p.monoMode ? 1.f : 0.f); setParam("glideMs", p.glideMs);
    setParam("arpOn", p.arpOnPreset ? 1.f : 0.f); setParam("arpMode", (float)p.arpMode);
    setParam("arpDiv", p.arpDiv); setParam("arpOct", (float)p.arpOct);
    setParam("arpBpm", p.arpBpm); setParam("arpGate", p.arpGate);
    setParam("master", p.master);
    gateSteps = p.gateSteps;
}

void GoatedV2AudioProcessor::applyXYRemix(float x01, float y01)
{
    x01 = std::clamp(x01, 0.0f, 1.0f);
    y01 = std::clamp(y01, 0.0f, 1.0f);
    setParam("morph", x01);
    setParam("cutoff", 220.0f + std::pow(x01, 2.2f) * 14000.0f);
    setParam("spread", 10.0f + x01 * 80.0f);
    setParam("verbTone", 0.2f + x01 * 0.78f);

    setParam("fmAmt", 0.04f + y01 * 0.72f);
    setParam("drive", 0.1f + y01 * 0.78f);
    setParam("reso", 1.2f + y01 * 7.0f);
    setParam("delayMix", 0.12f + y01 * 0.55f);
    setParam("verbMix", 0.22f + y01 * 0.65f);
}

void GoatedV2AudioProcessor::runMutate(float amount01, int maskFlags)
{
    auto p = captureCurrentParams();
    float amt = std::clamp(amount01, 0.05f, 1.0f);
    auto rf = [&](float lo, float hi) { return lo + rng.nextFloat() * (hi - lo); };
    auto jitter = [&](float val, float span, float lo, float hi)
    {
        return std::clamp(val + (rng.nextFloat() * 2.0f - 1.0f) * span * amt, lo, hi);
    };

    juce::StringArray tags;
    if (maskFlags & 1) // Osc/Morph
    {
        if (rng.nextFloat() < amt * 0.75f) p.waveA = rng.nextInt(8);
        if (rng.nextFloat() < amt * 0.75f) p.waveB = rng.nextInt(8);
        p.morph = jitter(p.morph, 0.8f, 0.0f, 1.0f);
        p.spread = jitter(p.spread, 65.0f, 8.0f, 95.0f);
        p.unison = 2 + rng.nextInt(4);
        p.fmAmt = jitter(p.fmAmt, 0.45f, 0.0f, 0.65f);
        p.subLvl = jitter(p.subLvl, 0.4f, 0.22f, 0.85f);
        p.modMix = std::max(0.32f, jitter(p.modMix, 0.4f, 0.32f, 0.9f));
        static const int kMusSemi[] = { -24, -12, -5, 0, 7, 12 };
        if (rng.nextFloat() < amt * 0.6f) p.modSemi = kMusSemi[rng.nextInt(6)];
        tags.add("Osc");
    }
    if (maskFlags & 2) // Filter/Comb
    {
        p.filterType = (rng.nextFloat() < 0.82f) ? 0 : 1; // keep musical (LP dominant)
        p.cutoff = std::max(420.0f, jitter(p.cutoff, 5500.0f, 420.0f, 14000.0f));
        p.reso = jitter(p.reso, 4.0f, 0.8f, 7.5f);
        p.envAmt = jitter(p.envAmt, 0.65f, 0.12f, 0.92f);
        p.combOn = rng.nextFloat() < 0.28f;
        p.combMix = rf(0.08f, 0.28f);
        p.combFreq = rf(95.0f, 520.0f);
        tags.add("Filter");
    }
    if (maskFlags & 4) // LFOs
    {
        p.lfoRate = jitter(p.lfoRate, 4.0f, 0.15f, 9.0f);
        p.lfoDepth = jitter(p.lfoDepth, 0.3f, 0.04f, 0.55f);
        p.lfoWave = rng.nextInt(2); // keep musical sine/tri
        p.lfo2On = rng.nextFloat() < 0.65f;
        p.lfo2Rate = rf(0.15f, 4.5f); p.lfo2Depth = rf(0.08f, 0.45f);
        p.lfo3On = rng.nextFloat() < 0.45f;
        p.lfo3Rate = rf(0.25f, 6.0f); p.lfo3Depth = rf(0.08f, 0.4f);
        tags.add("LFOs");
    }
    if (maskFlags & 8) // FX
    {
        p.shaperMode = rng.nextInt(4);
        p.drive = jitter(p.drive, 0.45f, 0.08f, 0.72f);
        p.chorusOn = rng.nextFloat() < 0.75f;
        p.chorusMix = rf(0.16f, 0.45f);
        p.flangerOn = rng.nextFloat() < 0.38f;
        p.flangerMix = rf(0.14f, 0.38f);
        p.delayType = rng.nextInt(4);
        p.delayMix = jitter(p.delayMix, 0.35f, 0.15f, 0.58f);
        p.verbType = rng.nextInt(4);
        p.verbMix = jitter(p.verbMix, 0.35f, 0.25f, 0.75f);
        p.compOn = true;
        p.compMakeup = 1.45f; // prevent volume drop across repeated mutations
        tags.add("FX");
    }
    if (maskFlags & 16) // Envelopes
    {
        p.ampA = jitter(p.ampA, 0.35f, 0.005f, 0.9f);
        p.ampD = std::max(0.22f, jitter(p.ampD, 0.5f, 0.22f, 1.5f));
        p.ampS = std::max(0.55f, jitter(p.ampS, 0.35f, 0.55f, 0.95f));
        p.ampR = jitter(p.ampR, 0.55f, 0.18f, 2.2f);
        tags.add("Env");
    }
    if (maskFlags & 32) // Gate & Glide
    {
        p.gateOn = rng.nextFloat() < 0.3f;
        p.gateRate = (float)(4 + rng.nextInt(12));
        for (int i = 0; i < 8; ++i)
            p.gateSteps[i] = (i % 2 == 0) ? rf(0.6f, 1.0f) : rf(0.0f, 0.85f);
        p.monoMode = rng.nextFloat() < 0.35f;
        p.glideMs = p.monoMode ? rf(35.0f, 220.0f) : 0.0f;
        tags.add("Gate");
    }

    applyParams(p);
    if (mutateCursor < static_cast<int>(mutateHistory.size()) - 1)
        mutateHistory.resize(mutateCursor + 1);
    juce::String lbl = "M" + juce::String(mutateHistory.size()) + " (" + juce::String(int(amt * 100)) + "%: " + tags.joinIntoString(",") + ")";
    mutateHistory.push_back({ lbl, p });
    if (mutateHistory.size() > 30) mutateHistory.erase(mutateHistory.begin());
    mutateCursor = static_cast<int>(mutateHistory.size()) - 1;
}

void GoatedV2AudioProcessor::undoMutate()
{
    if (mutateCursor > 0) jumpToHistory(mutateCursor - 1);
}
void GoatedV2AudioProcessor::redoMutate()
{
    if (mutateCursor < static_cast<int>(mutateHistory.size()) - 1) jumpToHistory(mutateCursor + 1);
}
void GoatedV2AudioProcessor::revertOriginal()
{
    if (!mutateHistory.empty()) jumpToHistory(0);
}
void GoatedV2AudioProcessor::jumpToHistory(int idx)
{
    if (idx >= 0 && idx < static_cast<int>(mutateHistory.size()))
    {
        mutateCursor = idx;
        applyParams(mutateHistory[idx].params);
    }
}

void GoatedV2AudioProcessor::noteOnInternal(int midiNote, float vel)
{
    const bool mono = getParam("monoMode") > 0.5f;
    const float glideMs = getParam("glideMs");
    const float target = noteToFreq(midiNote);

    Voice* v = nullptr;
    if (mono)
    {
        v = &voices[0];
        if (!v->active || glideMs < 1.0f) v->freq = target;
        else v->freq = lastMonoFreq;
        lastMonoFreq = target;
    }
    else
    {
        for (auto& cand : voices) if (!cand.active) { v = &cand; break; }
        if (!v) v = &voices[0];
        v->freq = target;
    }

    v->active = true;
    v->note = midiNote;
    v->velocity = vel;
    v->targetFreq = target;

    juce::ADSR::Parameters ap{ getParam("ampA"), getParam("ampD"), getParam("ampS"), getParam("ampR") };
    juce::ADSR::Parameters fp{ getParam("fltA"), getParam("fltD"), getParam("fltS"), getParam("fltR") };
    v->ampEnv.setParameters(ap);
    v->fltEnv.setParameters(fp);
    v->ampEnv.noteOn();
    v->fltEnv.noteOn();
}

void GoatedV2AudioProcessor::noteOffInternal(int midiNote)
{
    for (auto& v : voices)
        if (v.active && v.note == midiNote)
        {
            v.ampEnv.noteOff();
            v.fltEnv.noteOff();
        }
}

float GoatedV2AudioProcessor::evalLfo(int wave, float p) const noexcept
{
    p -= std::floor(p);
    switch (wave)
    {
        case 0: return std::sin(6.2831853f * p);
        case 1: return 1.0f - 4.0f * std::abs(p - 0.5f);
        case 2: return 2.0f * p - 1.0f;
        default: return p < 0.5f ? 1.0f : -1.0f;
    }
}

void GoatedV2AudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    const bool arpOn = getParam("arpOn") > 0.5f;
    const int numSamples = buffer.getNumSamples();

    for (const auto meta : midiMessages)
    {
        const auto m = meta.getMessage();
        if (m.isNoteOn())
        {
            heldNotes.push_back(m.getNoteNumber());
            if (!arpOn) noteOnInternal(m.getNoteNumber(), m.getFloatVelocity());
        }
        else if (m.isNoteOff())
        {
            heldNotes.erase(std::remove(heldNotes.begin(), heldNotes.end(), m.getNoteNumber()), heldNotes.end());
            if (!arpOn) noteOffInternal(m.getNoteNumber());
        }
        else if (m.isAllNotesOff() || m.isAllSoundOff())
        {
            panicAllNotes();
        }
    }

    // Step Arpeggiator
    if (arpOn)
    {
        double bpm = getParam("arpBpm");
        if (auto* ph = getPlayHead())
            if (auto pos = ph->getPosition())
                if (pos->getBpm().hasValue()) bpm = *pos->getBpm();

        double div = std::clamp<double>(getParam("arpDiv"), 0.25, 1.0);
        double stepSec = (60.0 / std::max(40.0, bpm)) * div;
        double gateFrac = std::clamp<double>(getParam("arpGate") / 100.0, 0.15, 0.95);

        if (heldNotes.empty())
        {
            if (activeArpNote >= 0) { noteOffInternal(activeArpNote); activeArpNote = -1; }
            arpTimerSec = 0.0;
        }
        else
        {
            arpTimerSec += numSamples / currentSampleRate;
            if (activeArpNote >= 0 && arpTimerSec >= stepSec * gateFrac)
            {
                noteOffInternal(activeArpNote);
                activeArpNote = -1;
            }
            if (arpTimerSec >= stepSec)
            {
                arpTimerSec -= stepSec;
                int mode = static_cast<int>(getParam("arpMode"));
                int octs = std::clamp(static_cast<int>(getParam("arpOct")), 1, 3);
                int n = static_cast<int>(heldNotes.size());
                int note = heldNotes[0];
                if (mode == 4) // step seq
                    note = heldNotes[0] + arpSteps[arpStepIdx % 8];
                else if (mode == 3) // random
                    note = heldNotes[rng.nextInt(n)] + 12 * rng.nextInt(octs);
                else if (mode == 1) // down
                {
                    int rev = (n * octs - 1) - (arpStepIdx % (n * octs));
                    note = heldNotes[rev % n] + 12 * (rev / n);
                }
                else if (mode == 2) // updown
                {
                    int span = std::max(1, n * octs * 2 - 2);
                    int idx = arpStepIdx % span;
                    if (idx >= n * octs) idx = span - idx;
                    note = heldNotes[idx % n] + 12 * (idx / n);
                }
                else // up
                {
                    int idx = arpStepIdx % (n * octs);
                    note = heldNotes[idx % n] + 12 * (idx / n);
                }
                noteOnInternal(std::clamp(note, 12, 108), 0.85f);
                activeArpNote = note;
                arpStepIdx = (arpStepIdx + 1) % 64;
            }
        }
    }

    const int waveA = static_cast<int>(getParam("waveA"));
    const int waveB = static_cast<int>(getParam("waveB"));
    const float baseMorph = getParam("morph");
    const int oct = static_cast<int>(getParam("oct"));
    const int unison = std::clamp(static_cast<int>(getParam("unison")), 1, 5);
    const float spreadCents = getParam("spread");
    const int modMode = static_cast<int>(getParam("modMode"));
    const int modSemi = static_cast<int>(getParam("modSemi"));
    const float baseFm = getParam("fmAmt");
    const float modMix = getParam("modMix");
    const float subLvl = getParam("subLvl");
    const float noiseLvl = getParam("noiseLvl");

    const int fltType = static_cast<int>(getParam("filterType"));
    const float baseCut = getParam("cutoff");
    const float reso = getParam("reso");
    const float envAmt = getParam("envAmt");

    const int lfo1W = static_cast<int>(getParam("lfoWave")), lfo1T = static_cast<int>(getParam("lfoTarget"));
    const float lfo1R = getParam("lfoRate"), lfo1D = getParam("lfoDepth");
    const bool lfo2On = getParam("lfo2On") > 0.5f;
    const int lfo2W = static_cast<int>(getParam("lfo2Wave")), lfo2T = static_cast<int>(getParam("lfo2Tgt"));
    const float lfo2R = getParam("lfo2Rate"), lfo2D = getParam("lfo2Depth");
    const bool lfo3On = getParam("lfo3On") > 0.5f;
    const int lfo3W = static_cast<int>(getParam("lfo3Wave")), lfo3T = static_cast<int>(getParam("lfo3Tgt"));
    const float lfo3R = getParam("lfo3Rate"), lfo3D = getParam("lfo3Depth");

    const bool gateOn = getParam("gateOn") > 0.5f;
    const float gateRate = getParam("gateRate");
    const float glideMs = getParam("glideMs");
    const float glideCoeff = (glideMs > 1.0f) ? (1.0f - std::exp(-1.0f / (static_cast<float>(currentSampleRate) * glideMs * 0.001f))) : 1.0f;
    const float master = getParam("master");

    const float octMul = std::pow(2.0f, static_cast<float>(oct));
    const float modRatio = std::pow(2.0f, static_cast<float>(modSemi) / 12.0f);

    float* outL = buffer.getWritePointer(0);
    float* outR = buffer.getWritePointer(1);

    // Filter mode setup once per block
    auto svfType = juce::dsp::StateVariableTPTFilterType::lowpass;
    if (fltType == 1) svfType = juce::dsp::StateVariableTPTFilterType::highpass;
    else if (fltType == 2 || fltType == 3) svfType = juce::dsp::StateVariableTPTFilterType::bandpass;

    for (auto& v : voices)
    {
        v.svfL.setType(svfType);
        v.svfR.setType(svfType);
        v.svfL.setResonance(std::clamp(reso * 0.25f + 0.5f, 0.5f, 5.0f));
        v.svfR.setResonance(std::clamp(reso * 0.25f + 0.5f, 0.5f, 5.0f));
    }

    for (int i = 0; i < numSamples; ++i)
    {
        lfo1Phase += static_cast<float>(lfo1R / currentSampleRate);
        lfo2Phase += static_cast<float>(lfo2R / currentSampleRate);
        lfo3Phase += static_cast<float>(lfo3R / currentSampleRate);
        if (lfo1Phase >= 1.0f) lfo1Phase -= 1.0f;
        if (lfo2Phase >= 1.0f) lfo2Phase -= 1.0f;
        if (lfo3Phase >= 1.0f) lfo3Phase -= 1.0f;

        float l1 = evalLfo(lfo1W, lfo1Phase) * lfo1D;
        float l2 = lfo2On ? (evalLfo(lfo2W, lfo2Phase) * lfo2D) : 0.0f;
        float l3 = lfo3On ? (evalLfo(lfo3W, lfo3Phase) * lfo3D) : 0.0f;

        float pitchMod = 1.0f;
        if (lfo1T == 0) pitchMod = std::pow(2.0f, l1 * 0.08f);

        float morph = baseMorph + (lfo1T == 2 ? l1 * 0.5f : 0.0f) + (lfo2T == 2 ? l2 * 0.5f : 0.0f) + (lfo3T == 2 ? l3 * 0.5f : 0.0f);
        float fmAmt = std::clamp(baseFm + (lfo1T == 3 ? l1 * 0.5f : 0.0f), 0.0f, 1.0f);
        float ampMod = (lfo1T == 4) ? std::clamp(1.0f + l1 * 0.5f, 0.2f, 1.4f) : 1.0f;

        float gateMul = 1.0f;
        if (gateOn)
        {
            gatePhase += static_cast<float>(gateRate / currentSampleRate);
            if (gatePhase >= 8.0f) gatePhase -= 8.0f;
            gateMul = gateSteps[static_cast<int>(gatePhase) & 7];
        }

        float sumL = 0.0f, sumR = 0.0f;
        for (auto& v : voices)
        {
            if (!v.active) continue;
            v.freq += (v.targetFreq - v.freq) * glideCoeff;

            float ae = v.ampEnv.getNextSample();
            float fe = v.fltEnv.getNextSample();
            if (!v.ampEnv.isActive()) { v.active = false; continue; }

            float f0 = v.freq * octMul * pitchMod;
            v.modPhase += (f0 * modRatio) / currentSampleRate;
            if (v.modPhase >= 1.0) v.modPhase -= 1.0;
            float modSin = std::sin(6.2831853f * static_cast<float>(v.modPhase));

            float vL = 0.0f, vR = 0.0f;
            int uni = std::clamp(unison, 1, 4);
            for (int u = 0; u < uni; ++u)
            {
                float det = (uni == 1) ? 0.0f : ((float)u / (float)(uni - 1) - 0.5f) * 2.0f * (spreadCents / 1200.0f);
                float uf = f0 * std::pow(2.0f, det);
                v.uniPhase[u] += uf / currentSampleRate;
                if (v.uniPhase[u] >= 1.0) v.uniPhase[u] -= 1.0;

                float ph = static_cast<float>(v.uniPhase[u]);
                if (modMode == 0) ph += modSin * fmAmt * 0.14f; // pure-sine FM (no aliasing explosion)
                float s = wavetables.sampleMorphed(waveA, waveB, morph, ph);
                if (modMode == 1) s = s * (0.35f + 0.65f * (1.0f - fmAmt + fmAmt * modSin)); // musical Ring blend
                else if (modMode == 2) s = s * 0.72f + modSin * fmAmt * 0.45f; // additive harmonic

                float pan = (uni == 1) ? 0.5f : (float)u / (float)(uni - 1);
                vL += s * (1.0f - pan * 0.5f);
                vR += s * (0.5f + pan * 0.5f);
            }
            vL /= static_cast<float>(uni);
            vR /= static_cast<float>(uni);

            // Sub + Noise
            v.subPhase += (f0 * 0.5f) / currentSampleRate;
            if (v.subPhase >= 1.0) v.subPhase -= 1.0;
            float sub = std::sin(6.2831853f * static_cast<float>(v.subPhase)) * subLvl * 0.55f;
            float nz = (rng.nextFloat() * 2.0f - 1.0f) * noiseLvl * 0.25f;

            float sigL = (vL * modMix + vL * (1.0f - modMix) * 0.55f + sub + nz) * ae * v.velocity * 0.30f;
            float sigR = (vR * modMix + vR * (1.0f - modMix) * 0.55f + sub + nz) * ae * v.velocity * 0.30f;

            float cut = baseCut * std::pow(2.0f, envAmt * fe * 3.2f + (lfo1T == 1 ? l1 * 2.0f : 0.0f) + (lfo2T == 1 ? l2 * 2.0f : 0.0f) + (lfo3T == 1 ? l3 * 2.0f : 0.0f));
            cut = std::clamp(cut, 80.0f, 18000.0f);
            v.svfL.setCutoffFrequency(cut);
            v.svfR.setCutoffFrequency(cut);
            float fL = v.svfL.processSample(0, sigL);
            float fR = v.svfR.processSample(0, sigR);
            if (fltType == 3) { fL = sigL - fL; fR = sigR - fR; } // notch

            sumL += fL;
            sumR += fR;
        }

        outL[i] = sumL * gateMul * ampMod;
        outR[i] = sumR * gateMul * ampMod;
    }

    // FX Rack
    goated::dsp::FxParams fx;
    fx.driveOn = getParam("driveOn") > 0.5f;
    fx.shaperMode = static_cast<int>(getParam("shaperMode"));
    fx.drive = getParam("drive"); fx.driveTone = getParam("driveTone"); fx.driveMix = getParam("driveMix");
    fx.combOn = getParam("combOn") > 0.5f;
    fx.combMix = getParam("combMix"); fx.combFreq = getParam("combFreq"); fx.combFb = getParam("combFb");
    fx.chorusOn = getParam("chorusOn") > 0.5f;
    fx.chorusRate = getParam("chorusRate"); fx.chorusDepth = getParam("chorusDepth"); fx.chorusMix = getParam("chorusMix");
    fx.flangerOn = getParam("flangerOn") > 0.5f;
    fx.flangerRate = getParam("flangerRate"); fx.flangerDepth = getParam("flangerDepth");
    fx.flangerFb = getParam("flangerFb"); fx.flangerMix = getParam("flangerMix");
    fx.delayOn = getParam("delayOn") > 0.5f;
    fx.delayType = static_cast<int>(getParam("delayType"));
    fx.delayTime = getParam("delayTime"); fx.delayFb = getParam("delayFb");
    fx.delayMix = getParam("delayMix"); fx.delayTone = getParam("delayTone"); fx.delaySpread = getParam("delaySpread");
    fx.verbOn = getParam("verbOn") > 0.5f;
    fx.verbType = static_cast<int>(getParam("verbType"));
    fx.verbMix = getParam("verbMix"); fx.verbTone = getParam("verbTone"); fx.verbPreDelay = getParam("verbPreDelay");
    fx.compOn = getParam("compOn") > 0.5f;
    fx.compThresh = getParam("compThresh"); fx.compRatio = getParam("compRatio");
    fx.compAttack = getParam("compAttack"); fx.compMakeup = getParam("compMakeup");
    fxRack.process(buffer, fx);

    buffer.applyGain(master);

    // Push oscilloscope samples
    int wp = scopeWritePos.load();
    for (int i = 0; i < numSamples; i += 2)
    {
        scopeData[wp] = 0.5f * (outL[i] + outR[i]);
        wp = (wp + 1) % kScopeSize;
    }
    scopeWritePos.store(wp);
}

void GoatedV2AudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty("presetIdx", currentPresetIndex, nullptr);
    juce::StringArray favs;
    for (int f : favorites) favs.add(juce::String(f));
    state.setProperty("favorites", favs.joinIntoString(","), nullptr);
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void GoatedV2AudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml && xml->hasTagName(apvts.state.getType()))
    {
        auto vt = juce::ValueTree::fromXml(*xml);
        apvts.replaceState(vt);
        currentPresetIndex = static_cast<int>(vt.getProperty("presetIdx", 0));
        favorites.clear();
        auto favStr = vt.getProperty("favorites", "").toString();
        for (auto& tok : juce::StringArray::fromTokens(favStr, ",", ""))
            if (tok.isNotEmpty()) favorites.insert(tok.getIntValue());
    }
}

juce::AudioProcessorEditor* GoatedV2AudioProcessor::createEditor()
{
    return new GoatedV2AudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new GoatedV2AudioProcessor();
}
