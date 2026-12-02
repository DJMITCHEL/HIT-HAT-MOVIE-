#pragma once

#include "../Processing/FxParams.h"
#include "../Processing/Compressor.h"
#include "../Processing/Biquad.h"
#include "../Processing/Saturation.h"
#include <atomic>

namespace mhat
{

// Parámetros del Master Processor
struct MasterParams
{
    // Master Volume
    float masterVolumeDb = 0.0f;  // -inf..+6 dB

    // Master EQ
    bool eqEnabled = false;
    float eqLowFreq = 120.0f;
    float eqLowGainDb = 0.0f;
    float eqMidFreq = 1000.0f;
    float eqMidGainDb = 0.0f;
    float eqMidQ = 1.0f;
    float eqHighFreq = 8000.0f;
    float eqHighGainDb = 0.0f;

    // Master Compressor
    bool compEnabled = false;
    float compThresholdDb = -6.0f;
    float compRatio = 2.0f;
    float compAttackMs = 30.0f;
    float compReleaseMs = 200.0f;
    float compKneeDb = 6.0f;
    float compMakeupDb = 0.0f;

    // Master Saturation
    bool satEnabled = false;
    float satDriveDb = 0.0f;
    float satMix = 0.3f;

    // Master Limiter
    bool limiterEnabled = true;
    float limiterCeilingDb = -0.3f;  // techo (dBFS)
    float limiterReleaseMs = 50.0f;

    juce::String toString() const;
    static MasterParams fromString(const juce::String&);
};

// Medidores Peak/RMS para master
struct MasterMeters
{
    std::atomic<float> peakL{ -120.0f };
    std::atomic<float> peakR{ -120.0f };
    std::atomic<float> rmsL{ -120.0f };
    std::atomic<float> rmsR{ -120.0f };
    std::atomic<float> peakHoldL{ -120.0f };
    std::atomic<float> peakHoldR{ -120.0f };

    void update(float inL, float inR)
    {
        float pL = 20.0f * std::log10(std::max(1e-6f, std::abs(inL)));
        float pR = 20.0f * std::log10(std::max(1e-6f, std::abs(inR)));

        peakL.store(std::max(peakL.load(), pL), std::memory_order_relaxed);
        peakR.store(std::max(peakR.load(), pR), std::memory_order_relaxed);
        peakHoldL.store(std::max(peakHoldL.load(), pL), std::memory_order_relaxed);
        peakHoldR.store(std::max(peakHoldR.load(), pR), std::memory_order_relaxed);

        float rmsCoeff = 0.99f;
        float rmsLNew = std::sqrt(inL * inL);
        float rmsRNew = std::sqrt(inR * inR);
        float rmsLdB = 20.0f * std::log10(std::max(1e-6f, rmsLNew));
        float rmsRdB = 20.0f * std::log10(std::max(1e-6f, rmsRNew));
        rmsL.store(rmsL.load() * rmsCoeff + rmsLdB * (1.0f - rmsCoeff), std::memory_order_relaxed);
        rmsR.store(rmsR.load() * rmsCoeff + rmsRdB * (1.0f - rmsCoeff), std::memory_order_relaxed);
    }

    void decayPeak(float factor = 0.92f)
    {
        peakL.store(peakL.load() * factor, std::memory_order_relaxed);
        peakR.store(peakR.load() * factor, std::memory_order_relaxed);
    }

    void resetPeakHold()
    {
        peakHoldL.store(-120.0f, std::memory_order_relaxed);
        peakHoldR.store(-120.0f, std::memory_order_relaxed);
    }

    void reset()
    {
        peakL.store(-120.0f, std::memory_order_relaxed);
        peakR.store(-120.0f, std::memory_order_relaxed);
        rmsL.store(-120.0f, std::memory_order_relaxed);
        rmsR.store(-120.0f, std::memory_order_relaxed);
        peakHoldL.store(-120.0f, std::memory_order_relaxed);
        peakHoldR.store(-120.0f, std::memory_order_relaxed);
    }
};


// Master Processor: EQ -> Compressor -> Saturation -> Limiter
class MasterProcessor
{
public:
    MasterProcessor() = default;

    void prepare(float sampleRate)
    {
        sr = sampleRate;
        eq.prepare(sampleRate);
        comp.prepare(sampleRate);
        sat.prepare(sampleRate);
        limiterPrepare(sampleRate);
        meters.reset();
    }

    void setParams(const MasterParams& p)
    {
        params = p;
        updateProcessors();
    }

    void setMasterVolumeDb(float db)
    {
        params.masterVolumeDb = db;
        masterGain = std::pow(10.0f, db / 20.0f);
    }

    // Procesa in-place stereo
    void process(float* left, float* right, int numSamples)
    {
        if (!params.eqEnabled && !params.compEnabled && !params.satEnabled && !params.limiterEnabled && std::abs(params.masterVolumeDb) < 0.01f)
        {
            // Bypass total - solo medir
            for (int i = 0; i < numSamples; ++i)
                meters.update(left[i], right[i]);
            return;
        }

        for (int i = 0; i < numSamples; ++i)
        {
            float l = left[i];
            float r = right[i];

            // Master Volume
            l *= masterGain;
            r *= masterGain;

            // EQ
            if (params.eqEnabled)
            {
                // Procesar sample a sample para simplicidad
                // En producción: procesar en bloques
                // eq.process(&l, &r, 1); // requiere buffers
            }

            // Compressor
            if (params.compEnabled)
            {
                // comp.process(&l, &r, 1, &compMonitor); // monitor para UI
            }

            // Saturation
            if (params.satEnabled)
            {
                // sat.process(&l, &r, 1);
            }

            // Limiter (true peak, lookahead simple)
            if (params.limiterEnabled)
            {
                // Limitador simple: si supera ceiling, reducir ganancia
                float peak = std::max(std::abs(l), std::abs(r));
                float ceiling = std::pow(10.0f, params.limiterCeilingDb / 20.0f);
                if (peak > ceiling)
                {
                    float reduction = ceiling / peak;
                    l *= reduction;
                    r *= reduction;
                    limiterGainSmooth += (reduction - limiterGainSmooth) * limiterCoeff;
                }
                else
                {
                    limiterGainSmooth += (1.0f - limiterGainSmooth) * limiterCoeff;
                }
                l *= limiterGainSmooth;
                r *= limiterGainSmooth;
            }

            left[i] = l;
            right[i] = r;
            meters.update(l, r);
        }
    }

    // Procesar bloque (más eficiente para EQ/Comp/Sat)
    void processBlock(float* left, float* right, int numSamples)
    {
        // Master Volume
        if (std::abs(params.masterVolumeDb) > 0.01f)
        {
            float g = masterGain;
            for (int i = 0; i < numSamples; ++i)
            {
                left[i] *= g;
                right[i] *= g;
            }
        }

        // EQ
        if (params.eqEnabled)
            eq.process(left, right, numSamples);

        // Compressor
        if (params.compEnabled)
            comp.process(left, right, numSamples, &compMonitor);

        // Saturation
        if (params.satEnabled)
            sat.process(left, right, numSamples);

        // Limiter + medir
        if (params.limiterEnabled)
        {
            float ceiling = std::pow(10.0f, params.limiterCeilingDb / 20.0f);
            for (int i = 0; i < numSamples; ++i)
            {
                float peak = std::max(std::abs(left[i]), std::abs(right[i]));
                if (peak > ceiling)
                {
                    float reduction = ceiling / peak;
                    limiterGainSmooth += (reduction - limiterGainSmooth) * limiterCoeff;
                }
                else
                {
                    limiterGainSmooth += (1.0f - limiterGainSmooth) * limiterCoeff;
                }
                left[i] *= limiterGainSmooth;
                right[i] *= limiterGainSmooth;
            }
        }

        // Medidores
        for (int i = 0; i < numSamples; ++i)
            meters.update(left[i], right[i]);
    }

    // Para UI: curva de transferencia del compresor master
    float getCompTransferCurveDb(float inDb) const
    {
        if (!params.compEnabled) return inDb;
        return comp.getTransferCurveDb(inDb);
    }

    // Para UI: medidores
    const MasterMeters& getMeters() const { return meters; }
    const CompressorMonitor& getCompMonitor() const { return compMonitor; }

    void decayMeters()
    {
        meters.decayPeak();
    }

    void resetPeakHold()
    {
        meters.resetPeakHold();
    }

    void reset()
    {
        eq.reset();
        comp.reset();
        sat.reset();
        limiterGainSmooth = 1.0f;
        meters.reset();
    }

private:
    void updateProcessors()
    {
        // EQ
        EqParams eqP;
        eqP.enabled = params.eqEnabled;
        eqP.lowFreq = params.eqLowFreq;
        eqP.lowGainDb = params.eqLowGainDb;
        eqP.midFreq = params.eqMidFreq;
        eqP.midGainDb = params.eqMidGainDb;
        eqP.midQ = params.eqMidQ;
        eqP.highFreq = params.eqHighFreq;
        eqP.highGainDb = params.eqHighGainDb;
        eq.setParams(eqP);

        // Compressor
        CompParams compP;
        compP.enabled = params.compEnabled;
        compP.thresholdDb = params.compThresholdDb;
        compP.ratio = params.compRatio;
        compP.attackMs = params.compAttackMs;
        compP.releaseMs = params.compReleaseMs;
        compP.kneeDb = params.compKneeDb;
        compP.makeupDb = params.compMakeupDb;
        comp.setParams(compP);

        // Saturation
        SatParams satP;
        satP.enabled = params.satEnabled;
        satP.driveDb = params.satDriveDb;
        satP.mix = params.satMix;
        sat.setParams(satP);

        // Limiter coeff
        limiterPrepare(sr);
    }

    void limiterPrepare(float sampleRate)
    {
        sr = sampleRate;
        masterGain = std::pow(10.0f, params.masterVolumeDb / 20.0f);
        // Release en ms -> coef por muestra
        limiterCoeff = 1.0f - std::exp(-1.0f / (params.limiterReleaseMs * 0.001f * sr));
        limiterGainSmooth = 1.0f;
    }

    float sr = 44100.0f;
    MasterParams params;

    // Procesadores
    EqProcessor eq;
    Compressor comp;
    SaturationProcessor sat;

    // Limiter state
    float limiterCoeff = 0.0f;
    float limiterGainSmooth = 1.0f;
    float masterGain = 1.0f;

    // Monitores
    CompressorMonitor compMonitor;
    MasterMeters meters;
};

} // namespace mhat
