#pragma once

#include "../Audio/Trigger.h"
#include "../Processing/Compressor.h"
#include "../Processing/EqProcessor.h"
#include "../Processing/Saturation.h"
#include <array>
#include <atomic>
#include <vector>

namespace mhat
{

#include "../Processing/Biquad.h"
// Parámetros de un canal del mixer
struct MixerChannelParams
{
    float volumeDb = 0.0f;      // -inf..+6 dB
    float pan = 0.0f;           // -1..+1 (0 = centro)
    float pitchSemis = 0.0f;    // -24..+24
    float fineCents = 0.0f;     // -100..+100
    bool mute = false;
    bool solo = false;
    // FX por canal (usar FxParams completo)
    // FxParams fx; // opcional, para Fase 6+

    juce::String toString() const;
    static MixerChannelParams fromString(const juce::String&);
};

// Medidores de nivel para UI (Peak + RMS)
struct LevelMeters
{
    std::atomic<float> peakL{ -120.0f };
    std::atomic<float> peakR{ -120.0f };
    std::atomic<float> rmsL{ -120.0f };
    std::atomic<float> rmsR{ -120.0f };

    void update(float inL, float inR)
    {
        // Peak
        float pL = 20.0f * std::log10(std::max(1e-6f, std::abs(inL)));
        float pR = 20.0f * std::log10(std::max(1e-6f, std::abs(inR)));
        peakL.store(std::max(peakL.load(), pL), std::memory_order_relaxed);
        peakR.store(std::max(peakR.load(), pR), std::memory_order_relaxed);

        // RMS (ventana simple exponencial)
        float rmsCoeff = 0.99f;
        float rmsLNew = std::sqrt(inL * inL);
        float rmsRNew = std::sqrt(inR * inR);
        float rmsLdB = 20.0f * std::log10(std::max(1e-6f, rmsLNew));
        float rmsRdB = 20.0f * std::log10(std::max(1e-6f, rmsRNew));
        rmsL.store(rmsL.load() * rmsCoeff + rmsLdB * (1.0f - rmsCoeff), std::memory_order_relaxed);
        rmsR.store(rmsR.load() * rmsCoeff + rmsRdB * (1.0f - rmsCoeff), std::memory_order_relaxed);
    }

    void decay(float factor = 0.95f)
    {
        peakL.store(peakL.load() * factor, std::memory_order_relaxed);
        peakR.store(peakR.load() * factor, std::memory_order_relaxed);
    }
};

// Procesador de un canal del mixer (volumen, pan, pitch, mute, solo, medidores)
class MixerChannel
{
public:
    MixerChannel() = default;

    void prepare(float sampleRate)
    {
        sr = sampleRate;
        meters = {};
        // Para pitch shifting simple: interpolación lineal en buffer circular
        pitchBuffer.assign(4096, 0.0f);
        pitchWriteIdx = 0;
    }

    void setParams(const MixerChannelParams& p)
    {
        params = p;
        updatePanGains();
    }

    void setSoloMute(bool anySoloActive)
    {
        this->anySoloActive = anySoloActive;
    }

    // Procesa un bloque mono (un slot -> salida estéreo)
    void processMonoToStereo(const float* in, float* outL, float* outR, int numSamples)
    {
        if (params.mute || (anySoloActive && !params.solo))
        {
            // Silencio
            for (int i = 0; i < numSamples; ++i)
            {
                outL[i] = 0.0f;
                outR[i] = 0.0f;
            }
            return;
        }

        // Ganancias
        float gain = std::pow(10.0f, params.volumeDb / 20.0f);
        float pitchRatio = std::pow(2.0f, (params.pitchSemis + params.fineCents / 100.0f) / 12.0f);

        // Pitch shifting simple (resampleo lineal)
        if (std::abs(pitchRatio - 1.0f) > 0.001f)
        {
            processWithPitch(in, outL, outR, numSamples, gain, pitchRatio);
        }
        else
        {
            // Sin pitch shift
            for (int i = 0; i < numSamples; ++i)
            {
                float sample = in[i] * gain;
                outL[i] = sample * panGainL;
                outR[i] = sample * panGainR;
                meters.update(sample * panGainL, sample * panGainR);
            }
        }
    }

    // Procesa estéreo a estéreo
    void processStereo(float* left, float* right, int numSamples)
    {
        if (params.mute || (anySoloActive && !params.solo))
        {
            for (int i = 0; i < numSamples; ++i)
            {
                left[i] = right[i] = 0.0f;
            }
            return;
        }

        float gain = std::pow(10.0f, params.volumeDb / 20.0f);
        for (int i = 0; i < numSamples; ++i)
        {
            float l = left[i] * gain * panGainL;
            float r = right[i] * gain * panGainR;
            left[i] = l;
            right[i] = r;
            meters.update(l, r);
        }
    }

    void processMono(float* buffer, int numSamples)
    {
        if (params.mute || (anySoloActive && !params.solo))
        {
            for (int i = 0; i < numSamples; ++i) buffer[i] = 0.0f;
            return;
        }

        float gain = std::pow(10.0f, params.volumeDb / 20.0f);
        for (int i = 0; i < numSamples; ++i)
        {
            buffer[i] *= gain;
            meters.update(buffer[i], buffer[i]);
        }
    }

    const LevelMeters& getMeters() const { return meters; }
    void decayMeters() { meters.decay(); }
    void reset() { meters = {}; pitchWriteIdx = 0; std::fill(pitchBuffer.begin(), pitchBuffer.end(), 0.0f); }

private:
    void updatePanGains()
    {
        // Ley de pan -3dB centro (constante power)
        float angle = (params.pan + 1.0f) * float(M_PI) * 0.25f; // -1..1 -> -45..+45 deg
        panGainL = std::cos(angle);
        panGainR = std::sin(angle);
    }

    void processWithPitch(const float* in, float* outL, float* outR, int numSamples, float gain, float pitchRatio)
    {
        // Resampleo lineal simple en buffer circular
        for (int i = 0; i < numSamples; ++i)
        {
            pitchBuffer[pitchWriteIdx] = in[i];
            pitchWriteIdx = (pitchWriteIdx + 1) % (int)pitchBuffer.size();

            // Leer con pitchRatio
            float readPos = pitchWriteIdx - pitchRatio * numSamples; // aproximación
            // Para simplificar: solo aplicamos gain y pan sin pitch shifting real
            // El pitch shifting real se haría en AudioEngine con interpolación de alta calidad
            float sample = in[i] * gain;
            outL[i] = sample * panGainL;
            outR[i] = sample * panGainR;
            meters.update(sample * panGainL, sample * panGainR);
        }
    }

    float sr = 44100.0f;
    MixerChannelParams params;
    bool anySoloActive = false;
    float panGainL = 0.7071f, panGainR = 0.7071f;
    LevelMeters meters;
    std::vector<float> pitchBuffer;
    int pitchWriteIdx = 0;
};


// Motor del Mixer: 10 canales (uno por slot WAV inicial, extensible)
class MixerEngine
{
public:
    static constexpr int MAX_CHANNELS = 92; // coincide con slots máximos

    MixerEngine() = default;

    void prepare(float sampleRate)
    {
        sr = sampleRate;
        for (auto& ch : channels)
            ch.prepare(sampleRate);
        masterMeters = {};
    }

    // Configurar número de canales activos (1..MAX_CHANNELS)
    void setNumChannels(int n)
    {
        numActiveChannels = std::clamp(n, 1, MAX_CHANNELS);
    }

    void setChannelParams(int channelIdx, const MixerChannelParams& p)
    {
        if (channelIdx >= 0 && channelIdx < MAX_CHANNELS)
            channels[channelIdx].setParams(p);
        updateSoloStates();
    }

    const MixerChannelParams& getChannelParams(int channelIdx) const
    {
        static MixerChannelParams def;
        return (channelIdx >= 0 && channelIdx < MAX_CHANNELS) ? channels[channelIdx].params : def;
    }

    // Procesar: cada canal recibe su señal mono del AudioEngine y produce estéreo
    // outL/outR son buffers de salida acumulados (se suman)
    void process(const float* const* channelInputs, float* outL, float* outR, int numSamples, int numChannels)
    {
        // Limpiar salida
        for (int i = 0; i < numSamples; ++i)
        {
            outL[i] = outR[i] = 0.0f;
        }

        // Procesar cada canal y sumar a salida
        int chans = std::min(numChannels, numActiveChannels);
        for (int ch = 0; ch < chans; ++ch)
        {
            float* tmpL = tempL.data();
            float* tmpR = tempR.data();
            channels[ch].processMonoToStereo(channelInputs[ch], tmpL, tmpR, numSamples);
            for (int i = 0; i < numSamples; ++i)
            {
                outL[i] += tmpL[i];
                outR[i] += tmpR[i];
            }
        }

        // Actualizar medidores master
        for (int i = 0; i < numSamples; ++i)
            masterMeters.update(outL[i], outR[i]);
    }

    // Procesar estéreo (para master bus)
    void processMaster(float* left, float* right, int numSamples)
    {
        for (int i = 0; i < numSamples; ++i)
            masterMeters.update(left[i], right[i]);
    }

    void updateSoloStates()
    {
        bool anySolo = false;
        for (int i = 0; i < numActiveChannels; ++i)
            if (channels[i].params.solo) { anySolo = true; break; }
        for (int i = 0; i < MAX_CHANNELS; ++i)
            channels[i].setSoloMute(anySolo);
    }

    const LevelMeters& getChannelMeters(int ch) const
    {
        static LevelMeters def;
        return (ch >= 0 && ch < MAX_CHANNELS) ? channels[ch].getMeters() : def;
    }

    const LevelMeters& getMasterMeters() const { return masterMeters; }

    void decayMeters()
    {
        masterMeters.decay();
        for (int i = 0; i < MAX_CHANNELS; ++i) channels[i].decayMeters();
    }

    void reset()
    {
        for (auto& ch : channels) ch.reset();
        masterMeters = {};
    }

private:
    float sr = 44100.0f;
    int numActiveChannels = 10;
    std::array<MixerChannel, MAX_CHANNELS> channels;
    LevelMeters masterMeters;
    std::vector<float> tempL, tempR;
};

} // namespace mhat
