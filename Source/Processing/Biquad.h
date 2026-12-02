#pragma once

#include <cmath>
#include <array>

namespace mhat
{

// Filtro Biquad tipo RBJ (Robert Bristow-Johnson)
// Tipos: peak, low shelf, high shelf, low pass, high pass
enum class BiquadType : uint8_t
{
    Peak,
    LowShelf,
    HighShelf,
    LowPass,
    HighPass
};

struct BiquadCoeffs
{
    float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f;
    float a1 = 0.0f, a2 = 0.0f;
};

// Calcula coeficientes RBJ para sample rate dado
inline BiquadCoeffs makeBiquad(BiquadType type, float freq, float sampleRate, float q = 0.7071f, float gainDb = 0.0f)
{
    BiquadCoeffs c;
    const float w0 = 2.0f * float(M_PI) * freq / sampleRate;
    const float cosw0 = std::cos(w0);
    const float sinw0 = std::sin(w0);
    const float A = std::pow(10.0f, gainDb / 40.0f);  // para shelf/peak
    const float alpha = sinw0 / (2.0f * q);

    switch (type)
    {
        case BiquadType::Peak:
        {
            const float beta = sinw0 * 0.5f * std::sqrt(1.0f / (q * q) + 1.0f); // RBJ peak usa alpha = sin/(2Q)
            c.b0 = 1.0f + alpha * A;
            c.b1 = -2.0f * cosw0;
            c.b2 = 1.0f - alpha * A;
            c.a1 = -2.0f * cosw0;
            c.a2 = 1.0f - alpha * A;
            const float norm = 1.0f / (1.0f + alpha / A);
            c.b0 *= norm; c.b1 *= norm; c.b2 *= norm;
            c.a1 *= norm; c.a2 *= norm;
            break;
        }
        case BiquadType::LowShelf:
        {
            const float beta = 2.0f * std::sqrt(A) * alpha; // RBJ shelf
            c.b0 = A * ((A + 1.0f) - (A - 1.0f) * cosw0 + beta);
            c.b1 = 2.0f * A * ((A - 1.0f) - (A + 1.0f) * cosw0);
            c.b2 = A * ((A + 1.0f) - (A - 1.0f) * cosw0 - beta);
            c.a1 = -2.0f * ((A - 1.0f) - (A + 1.0f) * cosw0);
            c.a2 = (A + 1.0f) - (A - 1.0f) * cosw0 - beta;
            const float norm = 1.0f / ((A + 1.0f) + (A - 1.0f) * cosw0 + beta);
            c.b0 *= norm; c.b1 *= norm; c.b2 *= norm;
            c.a1 *= norm; c.a2 *= norm;
            break;
        }
        case BiquadType::HighShelf:
        {
            const float beta = 2.0f * std::sqrt(A) * alpha;
            c.b0 = A * ((A + 1.0f) + (A - 1.0f) * cosw0 + beta);
            c.b1 = -2.0f * A * ((A - 1.0f) + (A + 1.0f) * cosw0);
            c.b2 = A * ((A + 1.0f) + (A - 1.0f) * cosw0 - beta);
            c.a1 = 2.0f * ((A - 1.0f) + (A + 1.0f) * cosw0);
            c.a2 = (A + 1.0f) + (A - 1.0f) * cosw0 - beta;
            const float norm = 1.0f / ((A + 1.0f) + (A - 1.0f) * cosw0 + beta);
            c.b0 *= norm; c.b1 *= norm; c.b2 *= norm;
            c.a1 *= norm; c.a2 *= norm;
            break;
        }
        case BiquadType::LowPass:
        {
            c.b0 = (1.0f - cosw0) * 0.5f;
            c.b1 = 1.0f - cosw0;
            c.b2 = (1.0f - cosw0) * 0.5f;
            c.a1 = -2.0f * cosw0;
            c.a2 = 1.0f - alpha;
            const float norm = 1.0f / (1.0f + alpha);
            c.b0 *= norm; c.b1 *= norm; c.b2 *= norm;
            c.a1 *= norm; c.a2 *= norm;
            break;
        }
        case BiquadType::HighPass:
        {
            c.b0 = (1.0f + cosw0) * 0.5f;
            c.b1 = -(1.0f + cosw0);
            c.b2 = (1.0f + cosw0) * 0.5f;
            c.a1 = -2.0f * cosw0;
            c.a2 = 1.0f - alpha;
            const float norm = 1.0f / (1.0f + alpha);
            c.b0 *= norm; c.b1 *= norm; c.b2 *= norm;
            c.a1 *= norm; c.a2 *= norm;
            break;
        }
    }
    return c;
}

// Procesador biquad estéreo (2 canales, mismo filtro)
class StereoBiquad
{
public:
    void prepare(float sampleRate) { sr = sampleRate; }
    void setCoeffs(const BiquadCoeffs& c) { coeffs = c; reset(); }

    // Procesa in-place (stereo interleaved o buffers separados)
    void process(float* left, float* right, int numSamples)
    {
        for (int i = 0; i < numSamples; ++i)
        {
            const float inL = left[i];
            const float inR = right[i];

            const float outL = coeffs.b0 * inL + coeffs.b1 * x1L + coeffs.b2 * x2L
                             - coeffs.a1 * y1L - coeffs.a2 * y2L;
            const float outR = coeffs.b0 * inR + coeffs.b1 * x1R + coeffs.b2 * x2R
                             - coeffs.a1 * y1R - coeffs.a2 * y2R;

            x2L = x1L; x1L = inL; y2L = y1L; y1L = outL;
            x2R = x1R; x1R = inR; y2R = y1R; y1R = outR;

            left[i] = outL;
            right[i] = outR;
        }
    }

    void processMono(float* buffer, int numSamples)
    {
        for (int i = 0; i < numSamples; ++i)
        {
            const float in = buffer[i];
            const float out = coeffs.b0 * in + coeffs.b1 * x1 + coeffs.b2 * x2
                            - coeffs.a1 * y1 - coeffs.a2 * y2;
            x2 = x1; x1 = in; y2 = y1; y1 = out;
            buffer[i] = out;
        }
    }

    void reset()
    {
        x1L = x2L = y1L = y2L = 0.0f;
        x1R = x2R = y1R = y2R = 0.0f;
        x1 = x2 = y1 = y2 = 0.0f;
    }

private:
    float sr = 44100.0f;
    BiquadCoeffs coeffs;

    // Stereo state
    float x1L = 0, x2L = 0, y1L = 0, y2L = 0;
    float x1R = 0, x2R = 0, y1R = 0, y2R = 0;
    // Mono state
    float x1 = 0, x2 = 0, y1 = 0, y2 = 0;
};

// EQ de 3 bandas (Low Shelf, Mid Peak, High Shelf)
class EqProcessor
{
public:
    void prepare(float sampleRate)
    {
        sr = sampleRate;
        low.prepare(sampleRate);
        mid.prepare(sampleRate);
        high.prepare(sampleRate);
    }

    void setParams(const EqParams& p)
    {
        params = p;
        if (p.enabled)
        {
            low.setCoeffs(makeBiquad(BiquadType::LowShelf, p.lowFreq, sr, 0.7071f, p.lowGainDb));
            mid.setCoeffs(makeBiquad(BiquadType::Peak, p.midFreq, sr, p.midQ, p.midGainDb));
            high.setCoeffs(makeBiquad(BiquadType::HighShelf, p.highFreq, sr, 0.7071f, p.highGainDb));
        }
    }

    void process(float* left, float* right, int numSamples)
    {
        if (!params.enabled) return;
        low.process(left, right, numSamples);
        mid.process(left, right, numSamples);
        high.process(left, right, numSamples);
    }

    void processMono(float* buffer, int numSamples)
    {
        if (!params.enabled) return;
        low.processMono(buffer, numSamples);
        mid.processMono(buffer, numSamples);
        high.processMono(buffer, numSamples);
    }

    void reset()
    {
        low.reset();
        mid.reset();
        high.reset();
    }

private:
    float sr = 44100.0f;
    EqParams params;
    StereoBiquad low, mid, high;
};

} // namespace mhat