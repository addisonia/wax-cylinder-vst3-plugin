#pragma once

#include <juce_dsp/juce_dsp.h>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace WaxDSP
{

    struct EraProfile
    {
        const char *shortName;
        const char *fullName;
        const char *yearLabel;
        const char *specsText;
        uint32_t cylinderBodyHex;
        uint32_t cylinderHighlightHex;

        float hpFreq;
        float lpFreq;
        float hornFreq1;
        float hornGain1Db;
        float hornQ1;
        float hornFreq2;
        float hornGain2Db;
        float hornQ2;

        float drive;
        float hissLevel;
        float crackleRate;
        float rumbleLevel;
        float baseWowDepthMs;
        float baseFlutterDepthMs;
        float wowRateHz; // Physical mandrel speed (120-160 RPM -> ~2.0-2.67 Hz)
    };

    inline const std::array<EraProfile, 4> &getEraProfiles() noexcept
    {
        static const std::array<EraProfile, 4> profiles{{{"1888 BROWN",
                                                          "1888 Brown Wax",
                                                          "1888",
                                                          "120 RPM  |  340 Hz - 2.2 kHz  |  Soft Metallic Soap",
                                                          0xff7b4b2a, 0xffb98055,
                                                          340.0f, 2250.0f,
                                                          920.0f, 7.5f, 2.5f,
                                                          1650.0f, 5.0f, 3.0f,
                                                          3.2f, 0.028f, 0.00055f, 0.042f,
                                                          2.6f, 0.45f, 1.95f},
                                                         {"1902 BLACK",
                                                          "1902 Gold Moulded",
                                                          "1902",
                                                          "160 RPM  |  250 Hz - 3.2 kHz  |  Hard Black Wax",
                                                          0xff232126, 0xff5a5562,
                                                          250.0f, 3200.0f,
                                                          1080.0f, 6.2f, 2.3f,
                                                          2150.0f, 4.4f, 2.7f,
                                                          2.45f, 0.019f, 0.00038f, 0.030f,
                                                          1.8f, 0.34f, 2.35f},
                                                         {"1912 BLUE",
                                                          "1912 Blue Amberol",
                                                          "1912",
                                                          "160 RPM  |  180 Hz - 4.6 kHz  |  Celluloid Cylinder",
                                                          0xff1b569e, 0xff5fa3eb,
                                                          180.0f, 4600.0f,
                                                          1220.0f, 4.6f, 2.0f,
                                                          2800.0f, 3.0f, 2.3f,
                                                          1.85f, 0.011f, 0.00022f, 0.018f,
                                                          1.15f, 0.24f, 2.55f},
                                                         {"1926 LATE",
                                                          "1926 Pre-Vinyl",
                                                          "1926",
                                                          "160 RPM  |  115 Hz - 6.4 kHz  |  Late Acoustic Era",
                                                          0xff6a232d, 0xffb35a68,
                                                          115.0f, 6400.0f,
                                                          1360.0f, 2.8f, 1.7f,
                                                          3400.0f, 1.8f, 1.9f,
                                                          1.40f, 0.0065f, 0.00013f, 0.011f,
                                                          0.65f, 0.16f, 2.67f}}};
        return profiles;
    }

    struct DCBlocker
    {
        float x1 = 0.0f;
        float y1 = 0.0f;

        void reset() noexcept
        {
            x1 = 0.0f;
            y1 = 0.0f;
        }

        float process(float x) noexcept
        {
            const float y = x - x1 + 0.995f * y1;
            x1 = x;
            y1 = y;
            return y;
        }
    };

    struct FractionalDelayLine
    {
        std::vector<float> buffer;
        int mask = 0;
        int writePos = 0;

        void prepare(double sampleRate, double maxDelaySeconds)
        {
            const int needed = static_cast<int>(std::ceil(sampleRate * maxDelaySeconds)) + 16;
            int size = 1024;
            while (size < needed)
                size <<= 1;

            buffer.assign(static_cast<size_t>(size), 0.0f);
            mask = size - 1;
            writePos = 0;
        }

        void reset() noexcept
        {
            std::fill(buffer.begin(), buffer.end(), 0.0f);
            writePos = 0;
        }

        float pushAndRead(float input, float delaySamples) noexcept
        {
            buffer[static_cast<size_t>(writePos)] = input;

            const float maxD = static_cast<float>(mask - 4);
            const float d = juce::jlimit(2.0f, maxD, delaySamples);
            const int intD = static_cast<int>(d);
            const float frac = d - static_cast<float>(intD);

            const float ym1 = buffer[static_cast<size_t>((writePos - (intD - 1)) & mask)];
            const float y0 = buffer[static_cast<size_t>((writePos - intD) & mask)];
            const float y1 = buffer[static_cast<size_t>((writePos - (intD + 1)) & mask)];
            const float y2 = buffer[static_cast<size_t>((writePos - (intD + 2)) & mask)];

            const float c0 = y0;
            const float c1 = 0.5f * (y1 - ym1);
            const float c2 = ym1 - 2.5f * y0 + 2.0f * y1 - 0.5f * y2;
            const float c3 = 0.5f * (y2 - ym1) + 1.5f * (y0 - y1);

            writePos = (writePos + 1) & mask;
            return ((c3 * frac + c2) * frac + c1) * frac + c0;
        }
    };

    struct WaxNoiseGenerator
    {
        uint32_t seed = 0x51A7C3E1u;
        float pink1 = 0.0f;
        float pink2 = 0.0f;
        float hissLP = 0.0f;
        float tickEnv = 0.0f;
        float popEnv = 0.0f;
        float popTone = 0.0f;
        float rumbleLP = 0.0f;

        void reset(uint32_t newSeed) noexcept
        {
            seed = newSeed;
            pink1 = pink2 = hissLP = tickEnv = popEnv = popTone = rumbleLP = 0.0f;
        }

        float nextWhite() noexcept
        {
            uint32_t x = seed;
            x ^= x << 13;
            x ^= x >> 17;
            x ^= x << 5;
            seed = x;
            return static_cast<float>(static_cast<int32_t>(x)) * (1.0f / 2147483648.0f);
        }

        float nextUniform01() noexcept
        {
            return (nextWhite() * 0.5f) + 0.5f;
        }

        float process(double sampleRate, const EraProfile &era, float waxNorm,
                      float wearNorm, float wobbleNorm, float revPhaseRad) noexcept
        {
            const float w = nextWhite();

            // Warm pink-tinted wax friction hiss
            pink1 = 0.88f * pink1 + 0.12f * w;
            pink2 = 0.65f * pink2 + 0.35f * pink1;
            const float rawHiss = (pink2 * 2.4f + w * 0.25f);
            hissLP += 0.22f * (rawHiss - hissLP);

            // Cyclic revolution swish (wax cylinder seam / eccentricity once per rotation)
            const float revMod = 0.78f + 0.22f * std::sin(revPhaseRad);
            const float seamPulse = std::pow(0.5f + 0.5f * std::cos(revPhaseRad), 20.0f);
            const float hiss = hissLP * era.hissLevel * (0.35f + 1.35f * wearNorm) * revMod;

            // Fine dust ticks + deeper wax gouge pops
            const float rateScale = static_cast<float>(44100.0 / juce::jmax(8000.0, sampleRate));
            const float crackleProb = era.crackleRate * (0.25f + 2.2f * wearNorm) * rateScale;

            const float u1 = nextUniform01();
            if (u1 < crackleProb)
                tickEnv += (nextWhite() > 0.0f ? 1.0f : -1.0f) * (0.12f + 0.28f * nextUniform01());

            const float u2 = nextUniform01();
            if (u2 < crackleProb * 0.14f)
                popEnv += (nextWhite() > 0.0f ? 1.0f : -1.0f) * (0.25f + 0.55f * nextUniform01());

            const float tickDecay = std::exp(-1.0f / (0.0009f * static_cast<float>(sampleRate)));
            const float popDecay = std::exp(-1.0f / (0.0045f * static_cast<float>(sampleRate)));
            tickEnv *= tickDecay;
            popEnv *= popDecay;
            popTone += 0.18f * (popEnv - popTone);

            // Low-frequency spring-motor rumble & seam thump
            const float motorNoise = pink1 * 0.35f + seamPulse * (0.45f + 0.6f * wobbleNorm);
            rumbleLP += 0.015f * (motorNoise - rumbleLP);
            const float rumble = rumbleLP * era.rumbleLevel * (0.4f + 0.9f * wearNorm);

            const float totalArtifact = hiss + tickEnv * 0.42f + popTone * 0.58f + rumble;
            return totalArtifact * waxNorm;
        }
    };

} // namespace WaxDSP