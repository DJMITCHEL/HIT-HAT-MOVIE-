#pragma once

#include <cmath>

namespace mhat
{

// Transient Shaper: modifica el ataque y sustain de la envolvente
// attackPct: -100..+100% (negativo = suavizar ataque, positivo = enfatizar)
// sustainPct: -100..+100% (negativo = reducir cola, positivo = alargar)
// Implementación: detector de envolvente rápido/lento + ganancia variable

struct TransParams;  // forward

class TransientShaper
{
public:
    void prepare(float sampleRate)
    {
        sr = sampleRate;
        // Coeficientes para detectores de envolvente
        // Attack detector: muy rápido (1-2 ms)
        // Release detector: más lento (50-100 ms)
        attackCoeff = 1.0f - std::exp(-1.0f / (0.0015f * sr));  // ~1.5 ms
        releaseCoeff = 1.0f - std::exp(-1.0f / (0.050f * sr));  // ~50 ms
        reset();
    }

    void setParams(const TransParams& p)
    {
        params = p;
        // Convertir porcentaje a factor de ganancia
        // +100% = 2x, -100% = 0.5x (aprox)
        attackGain = 1.0f + params.attackPct * 0.01f;
        sustainGain = 1.0f + params.sustainPct * 0.01f;
        // Clampear
        attackGain = std::max(0.1f, std::min(4.0f, attackGain));
        sustainGain = std::max(0.1f, std::min(4.0f, sustainGain));
    }

    void process(float* left, float* right, int numSamples)
    {
        if (!params.enabled || params.bypass) return;

        for (int i = 0; i < numSamples; ++i)
        {
            float inL = left[i];
            float inR = right[i];

            // Envolvente rápida (ataque)
            float envFastL = std::abs(inL);
            float envFastR = std::abs(inR);
            envFastL = envFastL > envFastLPrev ? envFastL : envFastLPrev + (envFastL - envFastLPrev) * attackCoeff;
            envFastR = envFastR > envFastRPrev ? envFastR : envFastRPrev + (envFastR - envFastRPrev) * attackCoeff;
            envFastLPrev = envFastL;
            envFastRPrev = envFastR;

            // Envolvente lenta (sustain)
            float envSlowL = std::abs(inL);
            float envSlowR = std::abs(inR);
            envSlowL = envSlowL > envSlowLPrev ? envSlowL : envSlowLPrev + (envSlowL - envSlowLPrev) * releaseCoeff;
            envSlowR = envSlowR > envSlowRPrev ? envSlowR : envSlowRPrev + (envSlowR - envSlowRPrev) * releaseCoeff;
            envSlowLPrev = envSlowL;
            envSlowRPrev = envSlowR;

            // Diferencial = componente transitorio (ataque)
            float transientL = envFastL - envSlowL;
            float transientR = envFastR - envSlowR;
            // Sostenido = componente lenta
            float sustainedL = envSlowL;
            float sustainedR = envSlowR;

            // Aplicar ganancias
            float outL = inL + transientL * (attackGain - 1.0f) * (inL > 0 ? 1.0f : -1.0f);
            float outR = inR + transientR * (attackGain - 1.0f) * (inR > 0 ? 1.0f : -1.0f);

            // Sustain: escalar la parte sostenida
            // Para simplificar: aplicar ganancia al señal completo basado en envolvente lenta
            float sustainFactorL = 1.0f + (sustainGain - 1.0f) * (sustainedL / (envFastL + 1e-6f));
            float sustainFactorR = 1.0f + (sustainGain - 1.0f) * (sustainedR / (envFastR + 1e-6f));
            sustainFactorL = std::max(0.1f, std::min(4.0f, sustainFactorL));
            sustainFactorR = std::max(0.1f, std::min(4.0f, sustainFactorR));

            outL *= sustainFactorL;
            outR *= sustainFactorR;

            left[i] = outL;
            right[i] = outR;
        }
    }

    void processMono(float* buffer, int numSamples)
    {
        if (!params.enabled || params.bypass) return;

        for (int i = 0; i < numSamples; ++i)
        {
            float in = buffer[i];

            float envFast = std::abs(in);
            envFast = envFast > envFastPrev ? envFast : envFastPrev + (envFast - envFastPrev) * attackCoeff;
            envFastPrev = envFast;

            float envSlow = std::abs(in);
            envSlow = envSlow > envSlowPrev ? envSlow : envSlowPrev + (envSlow - envSlowPrev) * releaseCoeff;
            envSlowPrev = envSlow;

            float transient = envFast - envSlow;
            float sustained = envSlow;

            float out = in + transient * (attackGain - 1.0f) * (in > 0 ? 1.0f : -1.0f);
            float sustainFactor = 1.0f + (sustainGain - 1.0f) * (sustained / (envFast + 1e-6f));
            sustainFactor = std::max(0.1f, std::min(4.0f, sustainFactor));
            out *= sustainFactor;

            buffer[i] = out;
        }
    }

    void reset()
    {
        envFastLPrev = envFastRPrev = 0.0f;
        envSlowLPrev = envSlowRPrev = 0.0f;
        envFastPrev = envSlowPrev = 0.0f;
    }

private:
    float sr = 44100.0f;
    TransParams params;

    // Coeficientes detectores
    float attackCoeff = 0.0f;
    float releaseCoeff = 0.0f;

    // Estado estéreo
    float envFastLPrev = 0, envFastRPrev = 0;
    float envSlowLPrev = 0, envSlowRPrev = 0;

    // Estado mono
    float envFastPrev = 0, envSlowPrev = 0;

    // Ganancias calculadas
    float attackGain = 1.0f;
    float sustainGain = 1.0f;
};

} // namespace mhat