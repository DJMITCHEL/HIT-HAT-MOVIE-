#pragma once

#include <cmath>
#include <vector>
#include <string>

namespace mhat
{

// Motor de detección de tono (YIN) y utilidades de nota
// Convención FL Studio: MIDI 60 = C5 (octava = nota/12 - 1)

class PitchEngine
{
public:
    // Detectar tono fundamental usando algoritmo YIN
    // Devuelve frecuencia en Hz, o 0 si no se detecta tono claro
    // threshold: umbral de diferencia acumulada (0.1-0.2 típico, 0.15 default)
    static float detectPitchYin(const float* samples, int numSamples, float sampleRate, float threshold = 0.15f);

    // Convertir frecuencia Hz a nota MIDI (float, puede ser fraccional)
    static float freqToMidi(float freqHz);

    // Convertir nota MIDI a frecuencia Hz
    static float midiToFreq(float midiNote);

    // Obtener nombre de nota con convención FL Studio (MIDI 60 = C5)
    // midiNote: puede ser fraccional (ej. 60.5 = C5 + 50 cents)
    // Devuelve string como "C5", "F#5 +12c", "sin tono"
    static std::string getNoteNameFl(float midiNote, bool showCents = true);

    // Obtener nombre de nota sin cents (para mostrar en UI compacta)
    static std::string getNoteNameFlShort(float midiNote);

    // Afinación: dado tono detectado y nota objetivo, calcular cents de corrección
    // Devuelve cents necesarios para afinar a la nota objetivo (-50..+50)
    static float getTuneCents(float detectedFreq, float targetMidiNote);

    // Verificar si una muestra tiene contenido tonal (no solo ruido)
    // Analiza autocorrelación y relación pico/promedio
    static bool hasTonalContent(const float* samples, int numSamples, float sampleRate, float minPeakRatio = 3.0f);

private:
    // Diferencia acumulada normalizada YIN
    static void computeYinDifference(const float* x, int n, float* d, int tauMax);

    // Umbral adaptativo para YIN
    static float findThreshold(const float* d, int tauMax, float threshold);
};

} // namespace mhat