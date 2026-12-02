#pragma once

#include <cmath>
#include <vector>

namespace mhat
{

// Delay estéreo con feedback, filtro paso bajo en feedback, sync a BPM
// Buffer preallocado (max 2s @ 48kHz = 96000 muestras)

struct DelayParams;  // forward

class StereoDelay
{
public:
    StereoDelay() = default;

    void prepare(float sampleRate, int maxDelaySamples = 96000)
    {
        sr = sampleRate;
        bufferL.assign(maxDelaySamples, 0.0f);
        bufferR.assign(maxDelaySamples, 0.0f);
        writeIdx = 0;
        fbStateL = fbStateR = 0.0f;
        // LPF coef para feedback (corte ~3-8 kHz variable)
        lpfCoeff = 0.0f;
    }

    void setParams(const DelayParams& p, float bpm = 120.0f)
    {
        params = p;
        currentBpm = bpm;
        delaySamples = calcDelaySamples();
        // LPF en feedback: cutoff variable con damp (0 = brillante, 1 = oscuro)
        // fc = 20000 * (1 - damp), clamp a Nyquist * 0.49
        float fc = 20000.0f * (1.0f - params.damp);
        if (fc > sr * 0.49f) fc = sr * 0.49f;
        if (fc < 20.0f) fc = 20.0f;
        lpfCoeff = std::exp(-2.0f * float(M_PI) * fc / sr);
    }

    void setBpm(float bpm)
    {
        currentBpm = bpm;
        if (params.sync)
            delaySamples = calcDelaySamples();
    }

    void process(float* left, float* right, int numSamples)
    {
        if (!params.enabled || params.bypass) return;

        const float wet = params.mix;
        const float dry = 1.0f - wet;
        const float fb = params.feedback;

        for (int i = 0; i < numSamples; ++i)
        {
            const float inL = left[i];
            const float inR = right[i];

            // Leer del buffer circular
            int readIdx = writeIdx - delaySamples;
            if (readIdx < 0) readIdx += (int)bufferL.size();

            float delayedL = bufferL[readIdx];
            float delayedR = bufferR[readIdx];

            // Feedback con LPF
            fbStateL = delayedL + fbStateL * lpfCoeff * fb;
            fbStateR = delayedR + fbStateR * lpfCoeff * fb;

            // Escribir en buffer (input + feedback)
            bufferL[writeIdx] = inL + fbStateL;
            bufferR[writeIdx] = inR + fbStateR;

            writeIdx = (writeIdx + 1) % (int)bufferL.size();

            // Dry/wet
            left[i] = inL * dry + delayedL * wet;
            right[i] = inR * dry + delayedR * wet;
        }
    }

    void processMono(float* buffer, int numSamples)
    {
        if (!params.enabled || params.bypass) return;

        const float wet = params.mix;
        const float dry = 1.0f - wet;
        const float fb = params.feedback;

        for (int i = 0; i < numSamples; ++i)
        {
            const float in = buffer[i];

            int readIdx = writeIdx - delaySamples;
            if (readIdx < 0) readIdx += (int)bufferL.size();

            float delayed = bufferL[readIdx];  // Usar L para mono

            fbStateL = delayed + fbStateL * lpfCoeff * fb;
            bufferL[writeIdx] = in + fbStateL;

            writeIdx = (writeIdx + 1) % (int)bufferL.size();

            buffer[i] = in * dry + delayed * wet;
        }
    }

    void reset()
    {
        std::fill(bufferL.begin(), bufferL.end(), 0.0f);
        std::fill(bufferR.begin(), bufferR.end(), 0.0f);
        writeIdx = 0;
        fbStateL = fbStateR = 0.0f;
    }

    // Tiempo de cola estimado (feedback decay to -60dB)
    float getTailTimeMs() const
    {
        if (params.feedback <= 0) return 0.0f;
        // n such that fb^n = 10^(-60/20) = 0.001
        // n = log(0.001) / log(fb)
        float n = std::log(0.001f) / std::log(params.feedback);
        return n * (delaySamples / sr) * 1000.0f;
    }

private:
    int calcDelaySamples() const
    {
        if (!params.sync)
            return int(params.timeMs * 0.001f * sr);

        // Sync modes: 0=1/4, 1=1/8, 2=1/16, 3=1/8T, 4=1/16T, 5=1/8 dotted
        static const float mult[6] = {
            1.0f,      // 1/4
            0.5f,      // 1/8
            0.25f,     // 1/16
            0.5f * 2.0f / 3.0f,   // 1/8 triplet = 1/12
            0.25f * 2.0f / 3.0f,  // 1/16 triplet = 1/24
            0.5f * 1.5f           // 1/8 dotted = 3/16
        };
        int idx = std::clamp(params.syncNote, 0, 5);
        float beatMs = 60000.0f / currentBpm;  // ms per beat (quarter note)
        return int(beatMs * mult[idx] * 0.001f * sr);
    }

    float sr = 44100.0f;
    DelayParams params;
    float currentBpm = 120.0f;

    std::vector<float> bufferL, bufferR;
    int writeIdx = 0;
    int delaySamples = 0;

    float fbStateL = 0, fbStateR = 0;
    float lpfCoeff = 0.0f;
};

} // namespace mhat