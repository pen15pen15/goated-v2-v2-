#pragma once
#include <array>
#include <cmath>
#include <algorithm>

namespace goated::dsp
{
constexpr int kTableSize = 2048;
constexpr int kNumWaves  = 8;
constexpr double kTwoPi  = 6.28318530717958647692;

enum WaveType : int
{
    Razor = 0, Formant, Metal, Comb, Organ, Grit, Acid, Sub
};

inline const char* kWaveNames[kNumWaves] = {
    "Razor Saw", "Alien Choir", "Metal Bell", "Comb Teeth",
    "Pipe Organ", "Grit Pulse", "Acid Bite", "Pure Sine"
};

class WaveTableBank
{
public:
    WaveTableBank() { buildAll(); }

    inline float sample(int waveIdx, float phase01) const noexcept
    {
        const int idx = std::clamp(waveIdx, 0, kNumWaves - 1);
        float p = phase01 - std::floor(phase01);
        float f = p * static_cast<float>(kTableSize);
        int i0 = static_cast<int>(f) & (kTableSize - 1);
        int i1 = (i0 + 1) & (kTableSize - 1);
        float frac = f - std::floor(f);
        return tables[idx][i0] + frac * (tables[idx][i1] - tables[idx][i0]);
    }

    inline float sampleMorphed(int waveA, int waveB, float morph, float phase01) const noexcept
    {
        float m = std::clamp(morph, 0.0f, 1.0f);
        return sample(waveA, phase01) * (1.0f - m) + sample(waveB, phase01) * m;
    }

private:
    std::array<std::array<float, kTableSize>, kNumWaves> tables{};

    void normalise(std::array<float, kTableSize>& t)
    {
        float maxAbs = 0.0001f;
        for (float v : t) maxAbs = std::max(maxAbs, std::abs(v));
        for (float& v : t) v /= maxAbs;
    }

    void buildAll()
    {
        // 0: Razor Saw (band-limited saw with upper harmonic lift)
        for (int n = 0; n < kTableSize; ++n)
        {
            double ph = kTwoPi * n / kTableSize;
            double v = 0.0;
            for (int k = 1; k <= 40; ++k)
                v += ((k % 2 == 0) ? -1.0 : 1.0) * (1.0 / std::pow(k, 0.88)) * std::sin(k * ph);
            tables[Razor][n] = static_cast<float>(v);
        }
        // 1: Alien Choir (formant peaks)
        for (int n = 0; n < kTableSize; ++n)
        {
            double ph = kTwoPi * n / kTableSize;
            double v = 0.0;
            for (int k = 1; k <= 36; ++k)
            {
                double f1 = std::exp(-std::pow((k - 4.0) / 2.2, 2.0));
                double f2 = 0.75 * std::exp(-std::pow((k - 10.0) / 2.6, 2.0));
                double f3 = 0.45 * std::exp(-std::pow((k - 19.0) / 3.2, 2.0));
                v += (0.12 / k + f1 + f2 + f3) * std::sin(k * ph);
            }
            tables[Formant][n] = static_cast<float>(v);
        }
        // 2: Metal Bell (inharmonic-like sparse ratios)
        const double metalK[] = {1, 2, 3, 5, 7, 11, 13, 17, 23, 29};
        const double metalA[] = {1.0, 0.45, 0.62, 0.38, 0.32, 0.25, 0.22, 0.16, 0.12, 0.09};
        for (int n = 0; n < kTableSize; ++n)
        {
            double ph = kTwoPi * n / kTableSize;
            double v = 0.0;
            for (int i = 0; i < 10; ++i)
                v += metalA[i] * std::sin(metalK[i] * ph + i * 0.4);
            tables[Metal][n] = static_cast<float>(v);
        }
        // 3: Comb Teeth (notched spectral comb)
        for (int n = 0; n < kTableSize; ++n)
        {
            double ph = kTwoPi * n / kTableSize;
            double v = 0.0;
            for (int k = 1; k <= 36; ++k)
            {
                double notch = std::abs(std::cos(k * 0.52));
                v += (notch / std::pow(k, 0.75)) * std::sin(k * ph);
            }
            tables[Comb][n] = static_cast<float>(v);
        }
        // 4: Pipe Organ (drawbar series)
        const double orgK[] = {1, 2, 3, 4, 6, 8, 12, 16};
        const double orgA[] = {1.0, 0.78, 0.55, 0.62, 0.34, 0.42, 0.22, 0.18};
        for (int n = 0; n < kTableSize; ++n)
        {
            double ph = kTwoPi * n / kTableSize;
            double v = 0.0;
            for (int i = 0; i < 8; ++i)
                v += orgA[i] * std::sin(orgK[i] * ph);
            tables[Organ][n] = static_cast<float>(v);
        }
        // 5: Grit Pulse (odd-heavy hollow pulse)
        for (int n = 0; n < kTableSize; ++n)
        {
            double ph = kTwoPi * n / kTableSize;
            double v = 0.0;
            for (int k = 1; k <= 39; ++k)
            {
                double w = (k % 2 == 1) ? 1.0 : 0.24;
                v += (w / std::pow(k, 0.9)) * std::sin(k * ph);
            }
            tables[Grit][n] = static_cast<float>(v);
        }
        // 6: Acid Bite (303-ish resonant saw)
        for (int n = 0; n < kTableSize; ++n)
        {
            double ph = kTwoPi * n / kTableSize;
            double v = 0.0;
            for (int k = 1; k <= 36; ++k)
            {
                double bump = 1.0 + 0.85 * std::exp(-std::pow((k - 7.0) / 3.0, 2.0));
                v += (bump / k) * std::sin(k * ph + 0.15 * k);
            }
            tables[Acid][n] = static_cast<float>(v);
        }
        // 7: Pure Sine
        for (int n = 0; n < kTableSize; ++n)
            tables[Sub][n] = static_cast<float>(std::sin(kTwoPi * n / kTableSize));

        for (auto& t : tables) normalise(t);
    }
};
} // namespace goated::dsp
