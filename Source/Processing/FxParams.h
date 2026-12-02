#pragma once

#include <juce_core/juce_core.h>
#include <array>
#include <string>
#include <cmath>

namespace mhat
{

// Tipos de módulos de efectos (orden fijo en la cadena)
enum class FxModule : uint8_t
{
    Pitch = 0,
    Volume = 1,
    Pan = 2,
    EQ = 3,
    Compressor = 4,
    Saturation = 5,
    Transient = 6,
    Reverb = 7,
    Delay = 8,
    Count = 9
};

// Parámetros de EQ (3 bandas: low shelf, mid peak, high shelf)
struct EqParams
{
    bool enabled = false;

    // Low Shelf ~120 Hz
    float lowFreq = 120.0f;
    float lowGainDb = 0.0f;  // -24..+24 dB

    // Mid Peak (frecuencia variable)
    float midFreq = 1000.0f;
    float midGainDb = 0.0f;  // -24..+24 dB
    float midQ = 1.0f;       // 0.1..10

    // High Shelf ~8 kHz
    float highFreq = 8000.0f;
    float highGainDb = 0.0f; // -24..+24 dB

    // Serialización simple a texto (para ValueTree)
    juce::String toString() const;
    static EqParams fromString(const juce::String&);
};

// Parámetros de Compresor

struct CompParams
{
    bool enabled = false;
    bool bypass = false;  
 

    float thresholdDb = -12.0f;  // -60..0 dB
    float ratio = 4.0f;          // 1..20 (1:1 a 20:1)
    float attackMs = 10.0f;      // 0.1..300 ms
    float releaseMs = 100.0f;    // 1..2000 ms
    float kneeDb = 6.0f;         // 0..48 dB
    float makeupDb = 0.0f;       // 0..24 dB

    juce::String toString() const;
    static CompParams fromString(const juce::String&);
};

// Parámetros de Saturación
struct SatParams
{
    bool enabled = false;
    float driveDb = 0.0f;   // 0..48 dB
    float mix = 0.5f;       // 0..1

    juce::String toString() const;
    static SatParams fromString(const juce::String&);
};

// Parámetros de Transient Shaper
struct TransParams
{
    bool enabled = false;
    float attackPct = 0.0f;   // -100..+100 %
    float sustainPct = 0.0f;  // -100..+100 %

    juce::String toString() const;
    static TransParams fromString(const juce::String&);
};

// Parámetros de Reverb (Freeverb simplificado)
struct RevParams
{
    bool enabled = false;
    float size = 0.5f;    // 0..1 (tamaño de habitación)
    float damp = 0.5f;    // 0..1 (amortiguación HF)
    float mix = 0.3f;     // 0..1 (wet/dry)

    juce::String toString() const;
    static RevParams fromString(const juce::String&);
};

// Parámetros de Delay
struct DelayParams
{
    bool enabled = false;

    // Modo tiempo: true = sync a BPM, false = ms absolutos
    bool sync = true;

    // En modo sync: 0=1/4, 1=1/8, 2=1/16, 3=1/8T, 4=1/16T, 5=1/8 dotted
    int syncNote = 2;  // default 1/16
    float timeMs = 250.0f;  // 1..2000 ms (solo si !sync)

    float feedback = 0.3f;  // 0..0.95
    float mix = 0.3f;       // 0..1
    float damp = 0.3f;      // 0..1 (filtro paso bajo en feedback, 0 = brillante, 1 = oscuro)

    juce::String toString() const;
    static DelayParams fromString(const juce::String&);

    // Calcular tiempo en ms según BPM
    float getTimeMs(float bpm) const;
};

// Estructura completa de parámetros de efectos por golpe
struct FxParams
{
    // Módulos en orden fijo
    EqParams eq;
    CompParams comp;
    SatParams sat;
    TransParams trans;
    RevParams rev;
    DelayParams delay;

    // Bypass global de todos los FX
    bool bypassAll = false;

    // ¿Algún módulo está activo?
    bool anyOn() const
    {
        return eq.enabled || comp.enabled || sat.enabled ||
               trans.enabled || rev.enabled || delay.enabled;
    }

    // Serialización a texto (para guardar en ValueTree / presets)
    // Formato: "eq:...|comp:...|sat:...|trans:...|rev:...|delay:...|bypass:0/1"
    juce::String toString() const;

    // Deserialización
    static FxParams fromString(const juce::String& s);

    // Reset a valores por defecto
    static FxParams defaults() { return {}; }
git add Source/Processing/Compressor.h Source/Processing/PitchEngine.cpp Source/Mixer/MixerEngine.h Source/Processing/Saturation.h Source/Processing/FxParams.h
git commit -m "Fix compilation errors: atomic copy, M_PI, include paths, missing bypass fields"
git push origin main
};

// Añadir FxParams al Hit (se usa desde MidiPatternEditor / Pattern.h)
// En Pattern.h añadir: FxParams fx;
// Y en serialización de Hit: incluir fx.toString()

} // namespace mhat
