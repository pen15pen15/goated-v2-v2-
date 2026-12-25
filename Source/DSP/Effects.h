#pragma once
#include <juce_dsp/juce_dsp.h>
#include <vector>
#include <cmath>
#include <algorithm>

namespace goated::dsp
{
struct FxParams
{
    bool  driveOn = true;
    int   shaperMode = 0; // 0 fold, 1 crush, 2 rectify, 3 clip
    float drive = 0.32f, driveTone = 0.75f, driveMix = 0.85f;

    bool  combOn = false;
    float combMix = 0.1f, combFreq = 180.0f, combFb = 0.48f;

    bool  chorusOn = true;
    float chorusRate = 0.75f, chorusDepth = 0.45f, chorusMix = 0.28f;

    bool  flangerOn = false;
    float flangerRate = 0.35f, flangerDepth = 0.55f, flangerFb = 0.52f, flangerMix = 0.26f;

    bool  delayOn = true;
    int   delayType = 0; // 0 pingpong, 1 tape, 2 slapback, 3 triplet
    float delayTime = 0.4f, delayFb = 0.46f, delayMix = 0.3f, delayTone = 0.48f, delaySpread = 0.75f;

    bool  verbOn = true;
    int   verbType = 0; // 0 cathedral, 1 plate, 2 room, 3 shimmer
    float verbMix = 0.55f, verbTone = 0.65f, verbPreDelay = 0.025f;

    bool  compOn = true;
    float compThresh = -18.0f, compRatio = 4.0f, compAttack = 0.008f, compMakeup = 1.35f;
};

class StereoFxRack
{
public:
    void prepare(double sampleRate, int maxBlockSize)
    {
        sr = sampleRate;
        const int maxDly = static_cast<int>(sr * 2.5);
        combBufL.assign(static_cast<size_t>(sr * 0.2), 0.0f);
        combBufR.assign(static_cast<size_t>(sr * 0.2), 0.0f);
        chorusBufL.assign(static_cast<size_t>(sr * 0.08), 0.0f);
        chorusBufR.assign(static_cast<size_t>(sr * 0.08), 0.0f);
        flangBufL.assign(static_cast<size_t>(sr * 0.04), 0.0f);
        flangBufR.assign(static_cast<size_t>(sr * 0.04), 0.0f);
        dlyBufL.assign(static_cast<size_t>(maxDly), 0.0f);
        dlyBufR.assign(static_cast<size_t>(maxDly), 0.0f);
        preDlyBufL.assign(static_cast<size_t>(sr * 0.25), 0.0f);
        preDlyBufR.assign(static_cast<size_t>(sr * 0.25), 0.0f);

        juce::dsp::ProcessSpec spec{ sr, static_cast<juce::uint32>(maxBlockSize), 2 };
        reverb.prepare(spec);
        comp.prepare(spec);
        comp.setRelease(140.0f);

        reset();
    }

    void reset()
    {
        std::fill(combBufL.begin(), combBufL.end(), 0.0f);
        std::fill(combBufR.begin(), combBufR.end(), 0.0f);
        std::fill(chorusBufL.begin(), chorusBufL.end(), 0.0f);
        std::fill(chorusBufR.begin(), chorusBufR.end(), 0.0f);
        std::fill(flangBufL.begin(), flangBufL.end(), 0.0f);
        std::fill(flangBufR.begin(), flangBufR.end(), 0.0f);
        std::fill(dlyBufL.begin(), dlyBufL.end(), 0.0f);
        std::fill(dlyBufR.begin(), dlyBufR.end(), 0.0f);
        std::fill(preDlyBufL.begin(), preDlyBufL.end(), 0.0f);
        std::fill(preDlyBufR.begin(), preDlyBufR.end(), 0.0f);
        combIdx = chorusIdx = flangIdx = dlyIdx = preDlyIdx = 0;
        combLpL = combLpR = dlyLpL = dlyLpR = drvLpL = drvLpR = verbLpL = verbLpR = 0.0f;
        reverb.reset();
        comp.reset();
    }

    void process(juce::AudioBuffer<float>& buffer, const FxParams& fx)
    {
        const int numSamples = buffer.getNumSamples();
        float* L = buffer.getWritePointer(0);
        float* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : L;

        const float drvCoeff = onePoleCoeff(700.0f + fx.driveTone * 13000.0f);
        const float dlyToneCoeff = onePoleCoeff(600.0f + fx.delayTone * 11000.0f);
        const float verbToneCoeff = onePoleCoeff(900.0f + fx.verbTone * 12000.0f);
        const float combDampCoeff = onePoleCoeff(2800.0f);

        const float combSamples = std::clamp(static_cast<float>(sr) / std::max(40.0f, fx.combFreq), 4.0f, static_cast<float>(combBufL.size() - 2));
        const float combFbSafe = std::clamp(fx.combFb, 0.0f, 0.62f);

        float baseDlySec = fx.delayTime;
        if (fx.delayType == 2) baseDlySec = std::min(0.14f, fx.delayTime * 0.35f);
        else if (fx.delayType == 3) baseDlySec = fx.delayTime * 0.6667f;
        const float dlySampsL = std::clamp(baseDlySec * static_cast<float>(sr), 10.0f, static_cast<float>(dlyBufL.size() - 4));
        const float dlySampsR = std::clamp(baseDlySec * (1.0f + 0.25f * fx.delaySpread) * static_cast<float>(sr), 10.0f, static_cast<float>(dlyBufR.size() - 4));

        const int preDlySamps = std::clamp(static_cast<int>(fx.verbPreDelay * sr), 1, static_cast<int>(preDlyBufL.size() - 2));

        for (int i = 0; i < numSamples; ++i)
        {
            float inL = L[i];
            float inR = R[i];

            // 1. Waveshaper (soft-blended matching browser DSP)
            if (fx.driveOn && fx.drive > 0.001f)
            {
                float wL = shapeSample(inL, fx.shaperMode, fx.drive);
                float wR = shapeSample(inR, fx.shaperMode, fx.drive);
                drvLpL += drvCoeff * (wL - drvLpL);
                drvLpR += drvCoeff * (wR - drvLpR);
                inL = inL * (1.0f - fx.driveMix) + drvLpL * fx.driveMix;
                inR = inR * (1.0f - fx.driveMix) + drvLpR * fx.driveMix;
            }

            // 2. Damped Comb Resonator
            if (fx.combOn && fx.combMix > 0.001f)
            {
                float cL = readFrac(combBufL, combIdx, combSamples);
                float cR = readFrac(combBufR, combIdx, combSamples * 1.015f);
                combLpL += combDampCoeff * (cL - combLpL);
                combLpR += combDampCoeff * (cR - combLpR);
                combBufL[combIdx] = inL + combLpL * combFbSafe;
                combBufR[combIdx] = inR + combLpR * combFbSafe;
                combIdx = (combIdx + 1) % combBufL.size();
                float cm = std::clamp(fx.combMix * 0.38f, 0.0f, 0.55f);
                inL = inL * (1.0f - cm * 0.5f) + cL * cm;
                inR = inR * (1.0f - cm * 0.5f) + cR * cm;
            }

            // 3. Stereo Chorus
            if (fx.chorusOn && fx.chorusMix > 0.001f)
            {
                chorusPhase += static_cast<float>(fx.chorusRate / sr);
                if (chorusPhase >= 1.0f) chorusPhase -= 1.0f;
                float lfoL = std::sin(6.2831853f * chorusPhase);
                float lfoR = std::sin(6.2831853f * (chorusPhase + 0.25f));
                float dL = static_cast<float>(sr) * (0.016f + 0.008f * fx.chorusDepth * lfoL);
                float dR = static_cast<float>(sr) * (0.019f + 0.008f * fx.chorusDepth * lfoR);
                chorusBufL[chorusIdx] = inL;
                chorusBufR[chorusIdx] = inR;
                float wL = readFrac(chorusBufL, chorusIdx, dL);
                float wR = readFrac(chorusBufR, chorusIdx, dR);
                chorusIdx = (chorusIdx + 1) % chorusBufL.size();
                inL = inL * (1.0f - fx.chorusMix * 0.5f) + wL * fx.chorusMix;
                inR = inR * (1.0f - fx.chorusMix * 0.5f) + wR * fx.chorusMix;
            }

            // 4. Jet Flanger
            if (fx.flangerOn && fx.flangerMix > 0.001f)
            {
                flangPhase += static_cast<float>(fx.flangerRate / sr);
                if (flangPhase >= 1.0f) flangPhase -= 1.0f;
                float lfo = 0.5f + 0.5f * std::sin(6.2831853f * flangPhase);
                float dL = static_cast<float>(sr) * (0.0015f + 0.0065f * fx.flangerDepth * lfo);
                float dR = static_cast<float>(sr) * (0.0018f + 0.0065f * fx.flangerDepth * (1.0f - lfo));
                float fL = readFrac(flangBufL, flangIdx, dL);
                float fR = readFrac(flangBufR, flangIdx, dR);
                float fb = std::clamp(fx.flangerFb, 0.0f, 0.78f);
                flangBufL[flangIdx] = inL + fL * fb;
                flangBufR[flangIdx] = inR + fR * fb;
                flangIdx = (flangIdx + 1) % flangBufL.size();
                inL = inL * (1.0f - fx.flangerMix * 0.5f) + fL * fx.flangerMix;
                inR = inR * (1.0f - fx.flangerMix * 0.5f) + fR * fx.flangerMix;
            }

            // 5. 4-Type Stereo Delay
            if (fx.delayOn && fx.delayMix > 0.001f)
            {
                float mod = 0.0f;
                if (fx.delayType == 1) // tape wow/flutter
                {
                    tapePhase += static_cast<float>(0.85 / sr);
                    if (tapePhase >= 1.0f) tapePhase -= 1.0f;
                    mod = std::sin(6.2831853f * tapePhase) * 28.0f;
                }
                float dL = readFrac(dlyBufL, dlyIdx, dlySampsL + mod);
                float dR = readFrac(dlyBufR, dlyIdx, dlySampsR - mod);
                dlyLpL += dlyToneCoeff * (dL - dlyLpL);
                dlyLpR += dlyToneCoeff * (dR - dlyLpR);
                float fb = std::clamp(fx.delayFb, 0.0f, 0.85f);
                if (fx.delayType == 0) // ping-pong cross-feed
                {
                    dlyBufL[dlyIdx] = inL + dlyLpR * fb;
                    dlyBufR[dlyIdx] = inR + dlyLpL * fb;
                }
                else
                {
                    dlyBufL[dlyIdx] = inL + dlyLpL * fb;
                    dlyBufR[dlyIdx] = inR + dlyLpR * fb;
                }
                dlyIdx = (dlyIdx + 1) % dlyBufL.size();
                inL += dlyLpL * fx.delayMix * 0.72f;
                inR += dlyLpR * fx.delayMix * 0.72f;
            }

            L[i] = inL;
            R[i] = inR;
        }

        // 6. 4-Type Algorithmic Reverb with Pre-Delay & Tone Filter
        if (fx.verbOn && fx.verbMix > 0.001f)
        {
            juce::dsp::Reverb::Parameters rp;
            switch (fx.verbType)
            {
                case 0: rp.roomSize = 0.90f; rp.damping = 0.35f; rp.width = 1.0f; break; // cathedral
                case 1: rp.roomSize = 0.68f; rp.damping = 0.25f; rp.width = 0.92f; break; // plate
                case 2: rp.roomSize = 0.42f; rp.damping = 0.55f; rp.width = 0.75f; break; // room
                case 3: rp.roomSize = 0.95f; rp.damping = 0.14f; rp.width = 1.0f; break; // shimmer
                default: rp.roomSize = 0.82f; rp.damping = 0.35f; rp.width = 1.0f; break;
            }
            rp.wetLevel = 1.0f;
            rp.dryLevel = 0.0f;
            rp.freezeMode = 0.0f;
            reverb.setParameters(rp);

            verbTmp.setSize(2, numSamples, false, false, true);
            for (int i = 0; i < numSamples; ++i)
            {
                preDlyBufL[preDlyIdx] = L[i];
                preDlyBufR[preDlyIdx] = R[i];
                int rIdx = (preDlyIdx - preDlySamps + static_cast<int>(preDlyBufL.size())) % static_cast<int>(preDlyBufL.size());
                verbTmp.setSample(0, i, preDlyBufL[rIdx]);
                verbTmp.setSample(1, i, preDlyBufR[rIdx]);
                preDlyIdx = (preDlyIdx + 1) % preDlyBufL.size();
            }

            juce::dsp::AudioBlock<float> vBlock(verbTmp);
            juce::dsp::ProcessContextReplacing<float> vCtx(vBlock);
            reverb.process(vCtx);

            float* vL = verbTmp.getWritePointer(0);
            float* vR = verbTmp.getWritePointer(1);
            for (int i = 0; i < numSamples; ++i)
            {
                verbLpL += verbToneCoeff * (vL[i] - verbLpL);
                verbLpR += verbToneCoeff * (vR[i] - verbLpR);
                float wet = std::clamp(fx.verbMix * 0.52f, 0.0f, 0.65f);
                L[i] = L[i] * (1.0f - wet * 0.3f) + verbLpL * wet;
                R[i] = R[i] * (1.0f - wet * 0.3f) + verbLpR * wet;
            }
        }

        // 7. Bus Compressor + Makeup Gain + Safety Limiter
        if (fx.compOn)
        {
            comp.setThreshold(std::clamp(fx.compThresh, -40.0f, 0.0f));
            comp.setRatio(std::clamp(fx.compRatio, 1.0f, 16.0f));
            comp.setAttack(std::clamp(fx.compAttack * 1000.0f, 1.0f, 80.0f));
            juce::dsp::AudioBlock<float> block(buffer);
            juce::dsp::ProcessContextReplacing<float> ctx(block);
            comp.process(ctx);
            buffer.applyGain(std::clamp(fx.compMakeup, 0.5f, 3.0f));
        }

        for (int i = 0; i < numSamples; ++i)
        {
            L[i] = std::tanh(L[i]);
            R[i] = std::tanh(R[i]);
        }
    }

private:
    double sr = 44100.0;
    std::vector<float> combBufL, combBufR, chorusBufL, chorusBufR, flangBufL, flangBufR, dlyBufL, dlyBufR, preDlyBufL, preDlyBufR;
    size_t combIdx = 0, chorusIdx = 0, flangIdx = 0, dlyIdx = 0, preDlyIdx = 0;
    float combLpL = 0, combLpR = 0, dlyLpL = 0, dlyLpR = 0, drvLpL = 0, drvLpR = 0, verbLpL = 0, verbLpR = 0;
    float chorusPhase = 0, flangPhase = 0, tapePhase = 0;
    juce::dsp::Reverb reverb;
    juce::dsp::Compressor<float> comp;
    juce::AudioBuffer<float> verbTmp;

    float onePoleCoeff(float fc) const noexcept
    {
        return 1.0f - std::exp(-6.2831853f * std::clamp(fc, 60.0f, static_cast<float>(sr * 0.45)) / static_cast<float>(sr));
    }

    static float readFrac(const std::vector<float>& buf, size_t writeIdx, float delaySamps) noexcept
    {
        const float sz = static_cast<float>(buf.size());
        float r = static_cast<float>(writeIdx) - delaySamps;
        while (r < 0.0f) r += sz;
        size_t i0 = static_cast<size_t>(r) % buf.size();
        size_t i1 = (i0 + 1) % buf.size();
        float frac = r - std::floor(r);
        return buf[i0] + frac * (buf[i1] - buf[i0]);
    }

    static float shapeSample(float x, int mode, float drive) noexcept
    {
        float g = 1.0f + drive * 6.5f;
        float s = x * g;
        float wet = s;
        switch (mode)
        {
            case 0: // soft wavefold
                wet = std::sin(std::clamp(s, -3.5f, 3.5f));
                return std::tanh(x * 0.35f + wet * 0.65f);
            case 1: // 8-bit crush
            {
                float q = std::max(4.0f, 32.0f - drive * 26.0f);
                wet = std::round(s * q) / q;
                return std::tanh(x * 0.35f + wet * 0.65f);
            }
            case 2: // rectify
                wet = std::abs(s) * 0.85f - 0.15f;
                return std::tanh(x * 0.45f + wet * 0.55f);
            default: // warm clip
                return std::tanh(s * 0.85f);
        }
    }
};
} // namespace goated::dsp
