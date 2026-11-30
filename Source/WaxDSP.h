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

        // Realistic baseline knob defaults for this specific cylinder era
        float defaultWax;
        float defaultWobble;
        float defaultHorn;
        float defaultWear;
        float defaultMold;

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
                                                          "120 RPM  |  345 Hz - 2.25 kHz  |  Soft Metallic Soap",
                                                          0xff7b4b2a, 0xffb98055,
                                                          72.0f, 30.0f, 52.0f, 52.0f, 22.0f,
                                                          345.0f, 2250.0f,
                                                          940.0f, 7.5f, 2.4f,
                                                          1650.0f, 5.0f, 2.8f,
                                                          3.2f, 0.028f, 0.00055f, 0.030f,
                                                          2.6f, 0.45f, 1.95f},
                                                         {"1902 BLACK",
                                                          "1902 Gold Moulded",
                                                          "1902",
                                                          "160 RPM  |  305 Hz - 2.75 kHz  |  Hard Black Wax",
                                                          0xff232126, 0xff5a5562,
                                                          58.0f, 22.0f, 48.0f, 40.0f, 14.0f,
                                                          305.0f, 2750.0f,
                                                          1080.0f, 6.8f, 2.3f,
                                                          2050.0f, 4.8f, 2.6f,
                                                          2.65f, 0.021f, 0.00042f, 0.022f,
                                                          1.9f, 0.36f, 2.35f},
                                                         {"1912 BLUE",
                                                          "1912 Blue Amberol",
                                                          "1912",
                                                          "160 RPM  |  260 Hz - 3.40 kHz  |  Celluloid Cylinder",
                                                          0xff1b569e, 0xff5fa3eb,
                                                          42.0f, 14.0f, 42.0f, 28.0f, 6.0f,
                                                          260.0f, 3400.0f,
                                                          1220.0f, 5.6f, 2.1f,
                                                          2500.0f, 3.8f, 2.3f,
                                                          2.10f, 0.013f, 0.00026f, 0.014f,
                                                          1.25f, 0.26f, 2.55f},
                                                         {"1926 LATE",
                                                          "1926 Pre-Vinyl",
                                                          "1926",
                                                          "160 RPM  |  220 Hz - 4.10 kHz  |  Late Electric-Dub Cylinder",
                                                          0xff6a232d, 0xffb35a68,
                                                          32.0f, 10.0f, 36.0f, 20.0f, 4.0f,
                                                          220.0f, 4100.0f,
                                                          1340.0f, 4.6f, 1.9f,
                                                          2800.0f, 3.2f, 2.1f,
                                                          1.75f, 0.0095f, 0.00018f, 0.010f,
                                                          0.85f, 0.20f, 2.67f}}};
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

    struct NoiseOutput
    {
        float audio = 0.0f;
        float moldGrit = 0.0f;
        float moldVeil = 0.0f;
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

        float eccDrift = 0.5f;
        float scratchLife = 0.0f;
        float scratchAngle = 0.0f;
        float scratchAmp = 0.0f;
        float lastRevPhase = 0.0f;

        int moldClusterSamples = 0;
        bool moldInColony = false;
        float moldColonyEnv = 0.0f;
        float moldBandLP = 0.0f;
        float moldBandHP = 0.0f;
        float moldMicroTick = 0.0f;
        float moldCrunch = 0.0f;

        void reset(uint32_t newSeed) noexcept
        {
            seed = newSeed;
            pink1 = pink2 = hissLP = tickEnv = popEnv = popTone = rumbleLP = 0.0f;
            eccDrift = 0.5f;
            scratchLife = scratchAngle = scratchAmp = lastRevPhase = 0.0f;
            moldClusterSamples = 0;
            moldInColony = false;
            moldColonyEnv = moldBandLP = moldBandHP = moldMicroTick = moldCrunch = 0.0f;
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

        NoiseOutput process(double sampleRate, const EraProfile &era, float waxNorm,
                            float wearNorm, float moldNorm, float wobbleNorm, float revPhaseRad) noexcept
        {
            const float w = nextWhite();
            const float srF = static_cast<float>(juce::jmax(8000.0, sampleRate));
            const float rateScale = 44100.0f / srF;

            pink1 = 0.88f * pink1 + 0.12f * w;
            pink2 = 0.65f * pink2 + 0.35f * pink1;
            const float rawHiss = (pink2 * 2.4f + w * 0.25f);
            hissLP += 0.22f * (rawHiss - hissLP);

            eccDrift = juce::jlimit(0.15f, 1.0f, eccDrift + nextWhite() * 0.00018f);
            const float revMod = 0.88f + (0.12f * eccDrift) * std::sin(revPhaseRad);

            // +32% extended top-end wax friction grain when Wax Meter approaches CHUNKY
            const float waxExp = waxNorm + 0.32f * waxNorm * waxNorm;
            const float waxHiss = hissLP * era.hissLevel * (0.18f + 1.50f * waxExp) * revMod;

            const float crackleProb = era.crackleRate * (0.12f + 2.35f * wearNorm) * rateScale;

            if (nextUniform01() < crackleProb)
                tickEnv += (nextWhite() > 0.0f ? 1.0f : -1.0f) * (0.10f + 0.28f * nextUniform01());

            if (nextUniform01() < crackleProb * 0.14f)
                popEnv += (nextWhite() > 0.0f ? 1.0f : -1.0f) * (0.20f + 0.48f * nextUniform01());

            if (scratchLife <= 0.0f)
            {
                const float spawnProb = 0.0000035f * (0.15f + wearNorm * 2.5f) * rateScale;
                if (wearNorm > 0.05f && nextUniform01() < spawnProb)
                {
                    scratchLife = 1.0f;
                    scratchAngle = nextUniform01() * juce::MathConstants<float>::twoPi;
                    scratchAmp = (0.14f + 0.26f * nextUniform01()) * wearNorm;
                }
            }
            else
            {
                const float prevDiff = lastRevPhase - scratchAngle;
                const float currDiff = revPhaseRad - scratchAngle;
                const bool crossed = (prevDiff < 0.0f && currDiff >= 0.0f) || (lastRevPhase > revPhaseRad && (scratchAngle > lastRevPhase || scratchAngle <= revPhaseRad));
                if (crossed)
                {
                    const float fade = std::sin(scratchLife * juce::MathConstants<float>::pi);
                    tickEnv += (nextWhite() > 0.0f ? 1.0f : -1.0f) * scratchAmp * fade;
                    scratchLife -= (0.10f + 0.16f * nextUniform01());
                }
            }
            lastRevPhase = revPhaseRad;

            const float tickDecay = std::exp(-1.0f / (0.00085f * srF));
            const float popDecay = std::exp(-1.0f / (0.0042f * srF));
            tickEnv *= tickDecay;
            popEnv *= popDecay;
            popTone += 0.18f * (popEnv - popTone);

            const float motorNoise = pink1 * 0.48f + (std::sin(revPhaseRad) * eccDrift) * (0.12f + 0.28f * wobbleNorm);
            rumbleLP += 0.015f * (motorNoise - rumbleLP);
            const float rumble = rumbleLP * era.rumbleLevel * (0.25f + 0.95f * wearNorm);

            const float wearArtifacts = (tickEnv * 0.42f + popTone * 0.56f) * (0.15f + 0.85f * wearNorm) + rumble;

            float moldAudio = 0.0f;
            float moldGrit = 0.0f;
            float moldVeil = 0.0f;

            if (moldNorm > 0.005f)
            {
                if (--moldClusterSamples <= 0)
                {
                    moldInColony = !moldInColony;
                    if (moldInColony)
                    {
                        const float durSec = 0.012f + nextUniform01() * (0.045f + 0.075f * moldNorm);
                        moldClusterSamples = juce::jmax(64, static_cast<int>(durSec * srF));
                    }
                    else
                    {
                        const float gapSec = 0.018f + nextUniform01() * (0.220f - 0.140f * moldNorm);
                        moldClusterSamples = juce::jmax(64, static_cast<int>(gapSec * srF));
                    }
                }

                const float targetEnv = moldInColony ? (0.45f + 0.55f * moldNorm) : (0.15f * moldNorm);
                const float envRate = (targetEnv > moldColonyEnv) ? (0.006f * rateScale) : (0.0018f * rateScale);
                moldColonyEnv += envRate * (targetEnv - moldColonyEnv);

                moldBandLP += 0.44f * (w - moldBandLP);
                moldBandHP += 0.14f * (moldBandLP - moldBandHP);
                const float sandyBand = moldBandLP - moldBandHP;

                const float microProb = (0.0009f + 0.016f * moldNorm * (0.30f + 1.45f * moldColonyEnv)) * rateScale;
                if (nextUniform01() < microProb)
                    moldMicroTick += (nextWhite() > 0.0f ? 1.0f : -1.0f) * (0.06f + 0.22f * nextUniform01());

                const float crunchProb = (0.00018f + 0.0024f * moldNorm * moldColonyEnv) * rateScale;
                if (nextUniform01() < crunchProb)
                    moldCrunch += (nextWhite() > 0.0f ? 1.0f : -1.0f) * (0.14f + 0.30f * nextUniform01());

                moldMicroTick *= std::exp(-1.0f / (0.00045f * srF));
                moldCrunch *= std::exp(-1.0f / (0.0016f * srF));

                const float scrapeBed = sandyBand * (0.042f + 0.065f * moldColonyEnv) * moldNorm;
                const float pitNoise = (moldMicroTick * 0.34f + moldCrunch * 0.30f) * moldNorm;

                moldAudio = scrapeBed + pitNoise;
                moldGrit = sandyBand * (0.35f + 0.65f * moldColonyEnv);
                moldVeil = moldNorm * (0.28f + 0.18f * moldColonyEnv);
            }
            else
            {
                moldColonyEnv *= 0.99f;
                moldMicroTick *= 0.92f;
                moldCrunch *= 0.95f;
            }

            return {waxHiss + wearArtifacts + moldAudio, moldGrit, moldVeil};
        }
    };

} // namespace WaxDSP