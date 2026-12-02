#pragma once

#include <cmath>
#include <atomic>
#include <array>

namespace mhat
{

// Compresor feed-forward estéreo con rodilla blanda (soft knee)
// Detector en dB, suavizado attack/release en dominio dB, makeup gain, bypass
// Incluye monitor para visualización en tiempo real (entrada, salida, GR)

struct CompParams;

    bool enabled = false;
    bool bypass = false;

    float thresholdDb = -12.0f;  // -60..0 dB
    float ratio = 4.0f;          // 1..20
    float attackMs = 10.0f;      // 0.1..300 ms
    float releaseMs = 100.0f;    // 1..2000 ms
    float kneeDb = 6.0f;         // 0..48 dB
    float makeupDb = 0.0f;       // 0..24 dB
};

// Monitor del compresor: anillo de columnas {in, out, gr} en dB
// Escrito por hilo de audio (atomic relaxed), leído por UI sin bloqueos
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

    // Llamar por muestra (o cada N muestras) desde el hilo de audio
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

    // UI: leer última columna válida
    Column getLatest() const
    {
        int idx = (writeIdx - 1 + CAPACITY) % CAPACITY;
        return buffer[idx];
    }

    // UI: leer todo el buffer para dibujar histórico (copia atómica)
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


// Compresor estéreo enlazado (linked stereo)
class Compressor
{
public:
    Compressor() = default;

    void prepare(float sampleRate)
    {
        sr = sampleRate;
        // Coeficientes de suavizado en dB (attack/release)
        // tau = 1 - exp(-1 / (time * sr))
        reset();
    }

    void setParams(const CompParams& p)
    {
        params = p;
        updateCoeffs();
    }

    // Procesa in-place stereo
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

            // Enlazado estéreo: usar pico de ambos canales para detector
            const float inPeak = std::max(std::abs(inL), std::abs(inR));
            const float inDb = inPeak > 0 ? 20.0f * std::log10(inPeak) : -120.0f;

            // Detector: ganancia objetivo en dB
            float targetGainDb;
            if (inDb <= params.thresholdDb)
            {
                targetGainDb = 0.0f;
            }
            else
            {
                // Soft knee
                const float knee = params.kneeDb;
                if (knee > 0 && inDb < params.thresholdDb + knee)
                {
                    // En la rodilla: interpolación suave
                    const float x = (inDb - params.thresholdDb) / knee; // 0..1
                    const float ratio = 1.0f + (params.ratio - 1.0f) * x * x * (3.0f - 2.0f * x); // smoothstep
                    targetGainDb = -(inDb - params.thresholdDb) * (1.0f - 1.0f / ratio);
                }
                else
                {
                    // Por encima de la rodilla: ratio fijo
                    targetGainDb = -(inDb - params.thresholdDb) * (1.0f - 1.0f / params.ratio);
                }
            }

            targetGainDb += params.makeupDb;

            // Suavizado attack/release en dB
            if (targetGainDb < gainDb)
                gainDb += (targetGainDb - gainDb) * attackCoeff; // attack: gain baja (más compresión)
            else
                gainDb += (targetGainDb - gainDb) * releaseCoeff; // release: gain sube

            const float gain = std::pow(10.0f, gainDb / 20.0f);
            const float outL = inL * gain;
            const float outR = inR * gain;

            left[i] = outL;
            right[i] = outR;

            if (monitor)
                monitor->pushSample(inL, inR, outL, outR);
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
            const float out = in * gain;

            buffer[i] = out;

            if (monitor)
                monitor->pushSample(in, 0, out, 0);
        }
    }

    void reset()
    {
        gainDb = 0.0f;
        updateCoeffs();
    }

    // Para curva de transferencia (UI): dado input dB, devuelve output dB (estado estacionario)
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

    // Para visualizar attack/release (UI): respuesta al escalón
    // Devuelve array de gainDb en función del tiempo (ms)
    void getEnvelopeResponse(float* outGainDb, int numPoints, float maxTimeMs) const
    {
        // Simular entrada constante a -6 dB (por encima del threshold típico)
        const float testInDb = -6.0f;
        float g = 0.0f;
        const float dt = maxTimeMs / numPoints;

        for (int i = 0; i < numPoints; ++i)
        {
            float targetGainDb;
            if (testInDb <= params.thresholdDb)
                targetGainDb = 0.0f;
            else
            {
                const float knee = params.kneeDb;
                if (knee > 0 && testInDb < params.thresholdDb + knee)
                {
                    const float x = (testInDb - params.thresholdDb) / knee;
                    const float ratio = 1.0f + (params.ratio - 1.0f) * x * x * (3.0f - 2.0f * x);
                    targetGainDb = -(testInDb - params.thresholdDb) * (1.0f - 1.0f / ratio);
                }
                else
                {
                    targetGainDb = -(testInDb - params.thresholdDb) * (1.0f - 1.0f / params.ratio);
                }
            }
            targetGainDb += params.makeupDb;

            if (targetGainDb < g)
                g += (targetGainDb - g) * (1.0f - std::exp(-dt / params.attackMs));
            else
                g += (targetGainDb - g) * (1.0f - std::exp(-dt / params.releaseMs));

            outGainDb[i] = g;
        }
    }

private:
    void updateCoeffs()
    {
        // Conversión ms -> coeficiente por muestra (dominio dB)
        // attack: qué tan rápido baja el gain (más compresión)
        // release: qué tan rápido sube el gain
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
