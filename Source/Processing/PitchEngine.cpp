#include "PitchEngine.h"
#include <algorithm>
#include <limits>

namespace mhat
{

float PitchEngine::detectPitchYin(const float* samples, int numSamples, float sampleRate, float threshold)
{
    if (numSamples < 512) return 0.0f;

    // Buscar ventana con mayor energía (zona más fuerte del sample)
    const int windowSize = 4096;
    const int hopSize = 512;
    int bestStart = 0;
    float bestEnergy = 0.0f;

    for (int start = 0; start + windowSize <= numSamples; start += hopSize)
    {
        float energy = 0.0f;
        for (int i = 0; i < windowSize; ++i)
            energy += samples[start + i] * samples[start + i];
        if (energy > bestEnergy)
        {
            bestEnergy = energy;
            bestStart = start;
        }
    }

    if (bestEnergy < 1e-10f) return 0.0f;  // Silencio

    // Ventana de análisis
    const int tauMax = windowSize / 2;
    std::vector<float> window(windowSize);
    for (int i = 0; i < windowSize; ++i)
        window[i] = samples[bestStart + i];

    // Aplicar ventana de Hann
    for (int i = 0; i < windowSize; ++i)
        window[i] *= 0.5f * (1.0f - std::cos(2.0f * float(3.14159265358979323846f) * i / (windowSize - 1)));

    // YIN: diferencia acumulada normalizada
    std::vector<float> d(tauMax, 0.0f);
    computeYinDifference(window.data(), windowSize, d.data(), tauMax);

    // Encontrar mínimo por debajo del umbral
    float minVal = std::numeric_limits<float>::max();
    int minTau = -1;

    for (int tau = 2; tau < tauMax; ++tau)
    {
        if (d[tau] < threshold && d[tau] < minVal)
        {
            minVal = d[tau];
            minTau = tau;
        }
    }

    if (minTau <= 0) return 0.0f;

    // Interpolación parabólica para precisión subsample
    if (minTau > 0 && minTau < tauMax - 1)
    {
        float d1 = d[minTau - 1];
        float d2 = d[minTau];
        float d3 = d[minTau + 1];
        float denom = (d1 - 2.0f * d2 + d3);
        if (std::abs(denom) > 1e-6f)
        {
            float delta = 0.5f * (d1 - d3) / denom;
            minTau = int(minTau + delta + 0.5f);
        }
    }

    float freq = sampleRate / float(minTau);

    // Verificar rango razonable (20 Hz - 5 kHz para hi-hats)
    if (freq < 20.0f || freq > 5000.0f) return 0.0f;

    return freq;
}

void PitchEngine::computeYinDifference(const float* x, int n, float* d, int tauMax)
{
    // d[tau] = sum_{j=0}^{n-tau-1} (x[j] - x[j+tau])^2
    // Normalizado: d[tau] /= sum_{j=0}^{n-tau-1} x[j]^2 + x[j+tau]^2

    for (int tau = 1; tau < tauMax; ++tau)
    {
        float diff = 0.0f;
        float energy = 0.0f;
        int limit = n - tau;

        for (int j = 0; j < limit; ++j)
        {
            float delta = x[j] - x[j + tau];
            diff += delta * delta;
            energy += x[j] * x[j] + x[j + tau] * x[j + tau];
        }

        if (energy > 1e-10f)
            d[tau] = diff / energy;
        else
            d[tau] = 1.0f;  // Máxima diferencia
    }
}

float PitchEngine::freqToMidi(float freqHz)
{
    if (freqHz <= 0) return -1.0f;
    return 69.0f + 12.0f * std::log2(freqHz / 440.0f);
}

float PitchEngine::midiToFreq(float midiNote)
{
    return 440.0f * std::pow(2.0f, (midiNote - 69.0f) / 12.0f);
}

std::string PitchEngine::getNoteNameFl(float midiNote, bool showCents)
{
    if (midiNote < 0) return "sin tono";

    // Redondear a nota más cercana
    int noteInt = int(std::round(midiNote));
    float cents = (midiNote - noteInt) * 100.0f;

    // Nombres de nota
    static const char* names[12] = {
        "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
    };

    // Convención FL Studio: MIDI 60 = C5
    // Octava = note / 12 - 1 (para que 60/12 - 1 = 5 - 1 = 4... wait)
    // FL: C5 = 60, entonces octava = (note / 12) - 1? No.
    // MIDI 60 = C5. MIDI 0 = C-1. Octava = (note / 12) - 1.
    // 60/12 = 5, 5-1 = 4... pero FL dice C5.
    // En realidad FL usa convención: octava = (note / 12) - 1 + 1 = note / 12?
    // Let's check: MIDI 60 / 12 = 5 -> C5. MIDI 48 / 12 = 4 -> C4. Correcto.
    int octave = noteInt / 12;

    std::string result = std::string(names[noteInt % 12]) + std::to_string(octave);

    if (showCents && std::abs(cents) > 5.0f)
    {
        if (cents > 0)
            result += " +" + std::to_string(int(std::round(cents))) + "c";
        else
            result += " " + std::to_string(int(std::round(cents))) + "c";
    }

    return result;
}

std::string PitchEngine::getNoteNameFlShort(float midiNote)
{
    return getNoteNameFl(midiNote, false);
}

float PitchEngine::getTuneCents(float detectedFreq, float targetMidiNote)
{
    if (detectedFreq <= 0) return 0.0f;
    float detectedMidi = freqToMidi(detectedFreq);
    return (targetMidiNote - detectedMidi) * 100.0f;
}

bool PitchEngine::hasTonalContent(const float* samples, int numSamples, float sampleRate, float minPeakRatio)
{
    if (numSamples < 1024) return false;

    // Autocorrelación simple para detectar periodicidad
    const int maxLag = std::min(numSamples / 2, int(sampleRate / 50.0f));  // hasta 50 Hz
    float maxCorr = 0.0f;
    float energy = 0.0f;

    for (int i = 0; i < numSamples; ++i)
        energy += samples[i] * samples[i];

    if (energy < 1e-10f) return false;

    for (int lag = 1; lag < maxLag; ++lag)
    {
        float corr = 0.0f;
        for (int i = 0; i < numSamples - lag; ++i)
            corr += samples[i] * samples[i + lag];
        corr /= energy;
        if (corr > maxCorr) maxCorr = corr;
    }

    // También verificar ratio pico/RMS en espectro (aproximado)
    // Para simplificar: si autocorrelación tiene pico claro > 0.3, hay tono
    return maxCorr > 0.3f;
}

} // namespace mhat
