#pragma once

#include "FxParams.h"
#include "Biquad.h"
#include "Compressor.h"
#include "Saturation.h"
#include "Transient.h"
#include "Reverb.h"
#include "Delay.h"

namespace mhat
{

// Cadena de efectos por golpe (HitFxChain)
// Orden fijo: Pitch -> Volume -> Pan -> EQ -> Compressor -> Saturation -> Transient -> Reverb -> Delay
// Preparado fuera del hilo de audio (reserva todo), start() configura y limpia solo módulos activos
// La voz sigue viva hasta que acaba la cola (reverb tail, delay feedback)

struct TriggerParams;  // forward (de Trigger.h)

class HitFxChain
{
public:
    HitFxChain() = default;

    // Preparar TODOS los procesadores (reserva memoria, buffers) - FUERA del hilo de audio
    void prepare(float sampleRate)
    {
        sr = sampleRate;
        eq.prepare(sampleRate);
        comp.prepare(sampleRate);
        sat.prepare(sampleRate);
        trans.prepare(sampleRate);
        rev.prepare(sampleRate);
        delay.prepare(sampleRate);
        reset();
    }

    // Configurar para un golpe específico y activar solo módulos necesarios
    // bpm para delay sync; monitor para compresor (puede ser nullptr)
    void start(const FxParams& fxParams, bool bypassAll, float bpm, CompressorMonitor* monitor)
    {
        params = fxParams;
        this->bypassAll = bypassAll;
        currentBpm = bpm;
        compMonitor = monitor;

        if (bypassAll || !params.anyOn())
        {
            active = false;
            tailSamples = 0;
            return;
        }

        active = true;

        // Configurar cada módulo si está habilitado
        if (params.eq.enabled)
            eq.setParams(params.eq);

        if (params.comp.enabled)
        {
            params.comp.bypass = false;
            comp.setParams(params.comp);
        }

        if (params.sat.enabled)
            sat.setParams(params.sat);

        if (params.trans.enabled)
            trans.setParams(params.trans);

        if (params.rev.enabled)
            rev.setParams(params.rev);

        if (params.delay.enabled)
            delay.setParams(params.delay, bpm);

        // Calcular cola total (máximo de reverb y delay)
        float revTail = params.rev.enabled ? rev.getTailTimeMs() : 0.0f;
        float delayTail = params.delay.enabled ? delay.getTailTimeMs() : 0.0f;
        float maxTailMs = std::max(revTail, delayTail);
        tailSamples = int(maxTailMs * 0.001f * sr);

        // Resetear estado de módulos activos
        if (params.eq.enabled) eq.reset();
        if (params.comp.enabled) comp.reset();
        if (params.sat.enabled) sat.reset();
        if (params.trans.enabled) trans.reset();
        if (params.rev.enabled) rev.reset();
        if (params.delay.enabled) delay.reset();

        tailCounter = 0;
    }

    // Procesar un bloque de audio (stereo)
    // Devuelve true si la cadena sigue activa (tiene cola), false si ya terminó
    bool process(float* left, float* right, int numSamples)
    {
        if (!active) return false;

        // Si no hay módulos activos, pasar directo
        if (!params.anyOn())
        {
            active = false;
            return false;
        }

        // Procesar en orden fijo
        // Nota: Pitch, Volume, Pan se aplican ANTES en HitVoice (son parámetros del trigger)
        // Aquí solo: EQ -> Comp -> Sat -> Trans -> Rev -> Delay

        if (params.eq.enabled)
            eq.process(left, right, numSamples);

        if (params.comp.enabled)
            comp.process(left, right, numSamples, compMonitor);

        if (params.sat.enabled)
            sat.process(left, right, numSamples);

        if (params.trans.enabled)
            trans.process(left, right, numSamples);

        if (params.rev.enabled)
            rev.process(left, right, numSamples);

        if (params.delay.enabled)
            delay.process(left, right, numSamples);

        // Verificar cola
        if (tailSamples > 0)
        {
            tailCounter += numSamples;
            if (tailCounter >= tailSamples)
            {
                active = false;
                return false;
            }
            return true;
        }

        return active;
    }

    // Versión mono
    bool processMono(float* buffer, int numSamples)
    {
        if (!active) return false;

        if (!params.anyOn())
        {
            active = false;
            return false;
        }

        if (params.eq.enabled)
            eq.processMono(buffer, numSamples);

        if (params.comp.enabled)
            comp.processMono(buffer, numSamples, compMonitor);

        if (params.sat.enabled)
            sat.processMono(buffer, numSamples);

        if (params.trans.enabled)
            trans.processMono(buffer, numSamples);

        if (params.rev.enabled)
            rev.processMono(buffer, numSamples);

        if (params.delay.enabled)
            delay.processMono(buffer, numSamples);

        if (tailSamples > 0)
        {
            tailCounter += numSamples;
            if (tailCounter >= tailSamples)
            {
                active = false;
                return false;
            }
            return true;
        }

        return active;
    }

    bool isActive() const { return active; }
    int getRemainingTailSamples() const { return std::max(0, tailSamples - tailCounter); }

    void reset()
    {
        active = false;
        tailSamples = 0;
        tailCounter = 0;
        eq.reset();
        comp.reset();
        sat.reset();
        trans.reset();
        rev.reset();
        delay.reset();
    }

private:
    float sr = 44100.0f;
    FxParams params;
    bool bypassAll = false;
    bool active = false;
    float currentBpm = 120.0f;

    // Procesadores
    EqProcessor eq;
    Compressor comp;
    SaturationProcessor sat;
    TransientShaper trans;
    ReverbProcessor rev;
    StereoDelay delay;

    // Monitor del compresor (puntero externo, puede ser nullptr)
    CompressorMonitor* compMonitor = nullptr;

    // Cola (tail)
    int tailSamples = 0;
    int tailCounter = 0;
};

} // namespace mhat