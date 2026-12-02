#pragma once

#include <cmath>
#include <array>
#include <vector>

namespace mhat
{

// Reverb tipo Freeverb (8 comb filters + 4 allpass por canal)
// Escalado por sample rate, preallocado, sin allocaciones en audio

struct RevParams;  // forward

class ReverbProcessor
{
public:
    ReverbProcessor() = default;

    void prepare(float sampleRate, int maxDelaySamples = 48000)  // 1s @ 48kHz
    {
        sr = sampleRate;
        // Escalar tamaños de comb por sample rate (Freeverb original @ 44.1k)
        const float scale = sampleRate / 44100.0f;

        // Tamaños de comb filters (en muestras) - Freeverb estéreo usa 8 por canal
        // L: 1116, 1188, 1277, 1356, 1422, 1491, 1557, 1617
        // R: +23 offset aprox
        static const int combSizesL[8] = { 1116, 1188, 1277, 1356, 1422, 1491, 1557, 1617 };
        static const int combSizesR[8] = { 1139, 1211, 1300, 1379, 1445, 1514, 1580, 1640 };

        for (int i = 0; i < 8; ++i)
        {
            combL[i].resize(int(combSizesL[i] * scale));
            combR[i].resize(int(combSizesR[i] * scale));
            combIdxL[i] = combIdxR[i] = 0;
            combFbL[i] = combFbR[i] = 0.0f;
        }

        // Allpass filters: 4 por canal
        // L: 556, 441, 341, 225
        // R: +10 offset
        static const int apSizesL[4] = { 556, 441, 341, 225 };
        static const int apSizesR[4] = { 566, 451, 351, 235 };

        for (int i = 0; i < 4; ++i)
        {
            apL[i].resize(int(apSizesL[i] * scale));
            apR[i].resize(int(apSizesR[i] * scale));
            apIdxL[i] = apIdxR[i] = 0;
        }

        reset();
    }

    void setParams(const RevParams& p)
    {
        params = p;
        // Feedback de combs basado en size y damp
        // Freeverb: fb = size; damp filtro lowpass en feedback
        for (int i = 0; i < 8; ++i)
        {
            combGainL[i] = params.size * 0.84f;  // 0.84 factor Freeverb
            combGainR[i] = params.size * 0.84f;
            combDampL[i] = combDampR[i] = 0.0f;
        }
    }

    void process(float* left, float* right, int numSamples)
    {
        if (!params.enabled || params.bypass) return;

        const float wet = params.mix;
        const float dry = 1.0f - wet;

        for (int s = 0; s < numSamples; ++s)
        {
            float inL = left[s];
            float inR = right[s];

            // Combs en paralelo
            float combOutL = 0.0f;
            float combOutR = 0.0f;

            for (int i = 0; i < 8; ++i)
            {
                // L
                float& bufL = combL[i][combIdxL[i]];
                float outL = bufL;
                bufL = inL + outL * combGainL[i];
                // Damp: lowpass simple en feedback
                combFbL[i] = combFbL[i] * (1.0f - params.damp) + outL * params.damp;
                bufL = inL + combFbL[i] * combGainL[i];
                combOutL += outL;
                combIdxL[i] = (combIdxL[i] + 1) % int(combL[i].size());

                // R
                float& bufR = combR[i][combIdxR[i]];
                float outR = bufR;
                bufR = inR + outR * combGainR[i];
                combFbR[i] = combFbR[i] * (1.0f - params.damp) + outR * params.damp;
                bufR = inR + combFbR[i] * combGainR[i];
                combOutR += outR;
                combIdxR[i] = (combIdxR[i] + 1) % int(combR[i].size());
            }

            // Allpass en serie
            float apInL = combOutL;
            float apInR = combOutR;

            for (int i = 0; i < 4; ++i)
            {
                // L
                float& apBufL = apL[i][apIdxL[i]];
                float apOutL = -apInL + apBufL;
                apBufL = apInL + apOutL * 0.5f;  // Freeverb allpass gain = 0.5
                apInL = apOutL;
                apIdxL[i] = (apIdxL[i] + 1) % int(apL[i].size());

                // R
                float& apBufR = apR[i][apIdxR[i]];
                float apOutR = -apInR + apBufR;
                apBufR = apInR + apOutR * 0.5f;
                apInR = apOutR;
                apIdxR[i] = (apIdxR[i] + 1) % int(apR[i].size());
            }

            // Dry/wet mix
            left[s] = inL * dry + apInL * wet;
            right[s] = inR * dry + apInR * wet;
        }
    }

    void processMono(float* buffer, int numSamples)
    {
        if (!params.enabled || params.bypass) return;

        const float wet = params.mix;
        const float dry = 1.0f - wet;

        for (int s = 0; s < numSamples; ++s)
        {
            float in = buffer[s];

            float combOut = 0.0f;
            for (int i = 0; i < 8; ++i)
            {
                float& buf = combL[i][combIdxL[i]];  // Reutilizar L para mono
                float out = buf;
                buf = in + out * combGainL[i];
                combFbL[i] = combFbL[i] * (1.0f - params.damp) + out * params.damp;
                buf = in + combFbL[i] * combGainL[i];
                combOut += out;
                combIdxL[i] = (combIdxL[i] + 1) % int(combL[i].size());
            }

            float apIn = combOut;
            for (int i = 0; i < 4; ++i)
            {
                float& apBuf = apL[i][apIdxL[i]];
                float apOut = -apIn + apBuf;
                apBuf = apIn + apOut * 0.5f;
                apIn = apOut;
                apIdxL[i] = (apIdxL[i] + 1) % int(apL[i].size());
            }

            buffer[s] = in * dry + apIn * wet;
        }
    }

    void reset()
    {
        for (int i = 0; i < 8; ++i)
        {
            std::fill(combL[i].begin(), combL[i].end(), 0.0f);
            std::fill(combR[i].begin(), combR[i].end(), 0.0f);
            combIdxL[i] = combIdxR[i] = 0;
            combFbL[i] = combFbR[i] = 0.0f;
        }
        for (int i = 0; i < 4; ++i)
        {
            std::fill(apL[i].begin(), apL[i].end(), 0.0f);
            std::fill(apR[i].begin(), apR[i].end(), 0.0f);
            apIdxL[i] = apIdxR[i] = 0;
        }
    }

    // Estimar cola de reverb (tiempo RT60 aproximado) para saber cuándo callar voz
    float getTailTimeMs() const
    {
        // Aproximación: RT60 ~ -60dB / (ln(combGain) * sr / delaySamples)
        // Freeverb típico ~ 1-3s dependiendo de size
        return 500.0f + params.size * 3000.0f;  // 0.5..3.5s
    }

private:
    float sr = 44100.0f;
    RevParams params;

    // Comb filters (8 per channel)
    std::vector<float> combL[8], combR[8];
    int combIdxL[8] = {}, combIdxR[8] = {};
    float combGainL[8] = {}, combGainR[8] = {};
    float combFbL[8] = {}, combFbR[8] = {};
    float combDampL[8] = {}, combDampR[8] = {};

    // Allpass filters (4 per channel)
    std::vector<float> apL[4], apR[4];
    int apIdxL[4] = {}, apIdxR[4] = {};
};

} // namespace mhat