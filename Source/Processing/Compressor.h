#pragma once

#include <cmath>
#include <atomic>
#include <array>

namespace mhat
{

// ============================================================
// CompParams definido en FxParams.h
// ============================================================
struct CompParams;  // forward declaration

// ============================================================
// Monitor del compresor - Columnas con std::atomic (no copiable)
// ============================================================
class CompressorMonitor
{
public:
    static constexpr int CAPACITY = 512;

    struct Column
    {
        std::atomic<float> inDb{ -120.0f };
        std::atomic<float> outDb{ -120.0f };
        std::atomic<float> grDb{ 0.0f };
    };

    CompressorMonitor() : writeIdx(0), sampleCounter(0), samplesPerColumn(0) {}

    void prepare(float sampleRate, float updateHz = 750.0f)
    {
        samplesPerColumn = int(sampleRate / updateHz);
        if (samplesPerColumn < 1) samplesPerColumn = 1;
        sampleCounter = 0;
        writeIdx = 0;
    }

    void pushSample(float inL, float inR, float outL, float outR)
    {
        ++sampleCounter;
        if (sampleCounter >= samplesPerColumn)
        {
            sampleCounter = 0;
            const float inPeak = std::max(std::abs(inL), std::abs(inR));
            const float outPeak = std::max(std::abs(outL), std::abs(outR));
            const float inDb = inPeak > 0 ? 20.0f * std::log10(inPeak) : -120.0f;
            const float outDb = outPeak > 0 ? 20.0f * std::log10(outPeak) : -120.0f;
            const float gr = inDb - outDb;

            Column& col = buffer[writeIdx];
            col.inDb.store(inDb, std::memory_order_relaxed);
            col.outDb.store(outDb, std::memory_order_relaxed);
            col.grDb.store(gr, std::memory_order_relaxed);

            writeIdx = (writeIdx + 1) % CAPACITY;
        }
    }

    Column getLatest() const
    {
        int idx = (writeIdx - 1 + CAPACITY) % CAPACITY;
        return buffer[idx];
    }

    void readHistory(float* outInDb, float* outOutDb, float* outGrDb, int maxCols) const
    {
        int n = std::min(maxCols, CAPACITY);
        int start = (writeIdx - n + CAPACITY) % CAPACITY;
        for (int i = 0; i < n; ++i)
        {
            int idx = (start + i) % CAPACITY;
            outInDb[i] = buffer[idx].inDb.load(std::memory_order_relaxed);
            outOutDb[i] = buffer[idx].outDb.load(std::memory_order_relaxed);
            outGrDb[i] = buffer[idx].grDb.load(std::memory_order_relaxed);
        }
    }

private:
    std::array<Column, CAPACITY> buffer;
    int writeIdx;
    int sampleCounter;
    int samplesPerColumn;
};

// ============================================================
// Compresor estéreo enlazado
// ============================================================
class Compressor
{
public:
    Compressor() = default;

    void prepare(float sampleRate)
    {
        sr = sampleRate;
        reset();
    }

    void setParams(const CompParams& p)
    {
        params = p;
        updateCoeffs();
    }

    void process(float* left, float* right, int numSamples, CompressorMonitor* monitor = nullptr)
    {
        if (!params.enabled || params.bypass)
        {
            if (monitor)
            {
                for (int i = 0; i < numSamples; ++i)
                    monitor->pushSample(left[i], right[i], left[i], right[i]);
            }
            return;
        }

        for (int i = 0; i < numSamples; ++i)
        {
            const float inL = left[i];
            const float inR = right[i];

            const float inPeak = std::max(std::abs(inL), std::abs(inR));
            const float inDb = inPeak > 0 ? 20.0f * std::log10(inPeak) : -120.0f;

            float targetGainDb;
            if (inDb <= params.thresholdDb)
            {
                targetGainDb = 0.0f;
            }
            else
            {
                const float knee = params.kneeDb;
                if (knee > 0 && inDb < params.thresholdDb + knee)
                {
                    const float x = (inDb - params.thresholdDb) / knee;
                    const float ratio = 1.0f + (params.ratio - 1.0f) * x * x * (3.0f - 2.0f * x);
                    targetGainDb = -(inDb - params.thresholdDb) * (1.0f - 1.0f / ratio);
                }
                else
                {
                    targetGainDb = -(inDb - params.thresholdDb) * (1.0f - 1.0f / params.ratio);
                }
            }

            targetGainDb += params.makeupDb;

            if (targetGainDb < gainDb)
                gainDb += (targetGainDb - gainDb) * attackCoeff;
            else
                gainDb += (targetGainDb - gainDb) * releaseCoeff;

            const float gain = std::pow(10.0f, gainDb / 20.0f);
            left[i] = inL * gain;
            right[i] = inR * gain;

            if (monitor)
                monitor->pushSample(inL, inR, left[i], right[i]);
        }
    }

    void processMono(float* buffer, int numSamples, CompressorMonitor* monitor = nullptr)
    {
        if (!params.enabled || params.bypass)
        {
            if (monitor)
            {
                for (int i = 0; i < numSamples; ++i)
                    monitor->pushSample(buffer[i], 0, buffer[i], 0);
            }
            return;
        }

        for (int i = 0; i < numSamples; ++i)
        {
            const float in = buffer[i];
            const float inDb = std::abs(in) > 0 ? 20.0f * std::log10(std::abs(in)) : -120.0f;

            float targetGainDb;
            if (inDb <= params.thresholdDb)
                targetGainDb = 0.0f;
            else
            {
                const float knee = params.kneeDb;
                if (knee > 0 && inDb < params.thresholdDb + knee)
                {
                    const float x = (inDb - params.thresholdDb) / knee;
                    const float ratio = 1.0f + (params.ratio - 1.0f) * x * x * (3.0f - 2.0f * x);
                    targetGainDb = -(inDb - params.thresholdDb) * (1.0f - 1.0f / ratio);
                }
                else
                {
                    targetGainDb = -(inDb - params.thresholdDb) * (1.0f - 1.0f / params.ratio);
                }
            }
            targetGainDb += params.makeupDb;

            if (targetGainDb < gainDb)
                gainDb += (targetGainDb - gainDb) * attackCoeff;
            else
                gainDb += (targetGainDb - gainDb) * releaseCoeff;

            const float gain = std::pow(10.0f, gainDb / 20.0f);
            buffer[i] = in * gain;

            if (monitor)
                monitor->pushSample(in, 0, buffer[i], 0);
        }
    }

    void reset()
    {
        gainDb = 0.0f;
        updateCoeffs();
    }

    float getTransferCurveDb(float inDb) const
    {
        if (!params.enabled || params.bypass) return inDb;

        float targetGainDb;
        if (inDb <= params.thresholdDb)
            targetGainDb = 0.0f;
        else
        {
            const float knee = params.kneeDb;
            if (knee > 0 && inDb < params.thresholdDb + knee)
            {
                const float x = (inDb - params.thresholdDb) / knee;
                const float ratio = 1.0f + (params.ratio - 1.0f) * x * x * (3.0f - 2.0f * x);
                targetGainDb = -(inDb - params.thresholdDb) * (1.0f - 1.0f / ratio);
            }
            else
            {
                targetGainDb = -(inDb - params.thresholdDb) * (1.0f - 1.0f / params.ratio);
            }
        }
        return inDb + targetGainDb + params.makeupDb;
    }

private:
    void updateCoeffs()
    {
        attackCoeff = 1.0f - std::exp(-1.0f / (params.attackMs * 0.001f * sr));
        releaseCoeff = 1.0f - std::exp(-1.0f / (params.releaseMs * 0.001f * sr));
    }

    float sr = 44100.0f;
    CompParams params;
    float gainDb = 0.0f;
    float attackCoeff = 0.0f;
    float releaseCoeff = 0.0f;
};

} // namespace mhat
