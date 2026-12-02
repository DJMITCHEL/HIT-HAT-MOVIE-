#pragma once

#include <cmath>

namespace mhat
{

// Saturación tipo tanh con compensación de ganancia
// driveDb: 0..48 dB, mix: 0..1

struct SatParams
{
    bool enabled = false;
    bool bypass = false;  // <-- AÑADE ESTA LÍNEA
    float driveDb = 0.0f;   // 0..48 dB
    float mix = 0.5f;       // 0..1
    ...
};

class SaturationProcessor
{
public:
    void prepare(float sampleRate) { sr = sampleRate; }

    void setParams(const SatParams& p)
    {
        params = p;
        // Pre-calcular ganancia de compensación para mantener nivel perceptual
        // tanh(x) ~ x para x pequeño, se satura en +/-1
        // gain = 10^(drive/20), luego compensamos con 1/gain aprox
        driveGain = std::pow(10.0f, params.driveDb / 20.0f);
    }

    void process(float* left, float* right, int numSamples)
    {
        if (!params.enabled || params.bypass) return;

        const float mix = params.mix;
        const float invMix = 1.0f - mix;

        for (int i = 0; i < numSamples; ++i)
        {
            float inL = left[i] * driveGain;
            float inR = right[i] * driveGain;

            // tanh saturation
            float outL = std::tanh(inL);
            float outR = std::tanh(inR);

            // Compensar ganancia aproximada (1/driveGain para señales pequeñas)
            // Para señales grandes, tanh limita a 1, así que la ganancia efectiva es menor
            outL *= (1.0f / driveGain);
            outR *= (1.0f / driveGain);

            // Dry/wet mix
            left[i] = left[i] * invMix + outL * mix;
            right[i] = right[i] * invMix + outR * mix;
        }
    }

    void processMono(float* buffer, int numSamples)
    {
        if (!params.enabled || params.bypass) return;

        const float mix = params.mix;
        const float invMix = 1.0f - mix;

        for (int i = 0; i < numSamples; ++i)
        {
            float in = buffer[i] * driveGain;
            float out = std::tanh(in) * (1.0f / driveGain);
            buffer[i] = buffer[i] * invMix + out * mix;
        }
    }

    void reset() {}

private:
    float sr = 44100.0f;
    SatParams params;
    float driveGain = 1.0f;
};

} // namespace mhat
