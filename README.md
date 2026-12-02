# M-HAT - DJ MICHEL Hi-Hat Creation Studio
> Para continuar el proyecto en otra cuenta: leer primero **HANDOFF.md**.
> **Fase 5 DSP + Fase 6 completadas (tests). UI/JUCE pendiente de compilar.**
Plugin VST3 (JUCE + CMake) para FL Studio en Windows 64 bits.

## Estado: Fase 6 (Mixer + Master)
### Núcleo (probado sin JUCE)
- Fases 1-4: AudioEngine, Sampler, MidiEngine, MidiPatternEditor
- **Fase 5 DSP implementado y testeado:**
  - Procesadores por golpe: EQ (3 bandas), Compresor, Saturación, Transient, Reverb, Delay
  - Cadena FX: Pitch → Volume → Pan → EQ → Comp → Sat → Trans → Rev → Delay
  - Start/Length/Reverse reales con fundidos (0.5ms/2ms)
  - Compresor con monitor atómico (GR real, curva transferencia, attack/release)
  - Detección de tono YIN + nombres nota convención FL (C5 = MIDI 60)
- **Fase 6 implementada y testeada:**
  - **MixerEngine:** 10 canales (hasta 92), Volume/Pan/Pitch/Fine/Mute/Solo, medidores Peak/RMS atómicos, solo exclusivo
  - **MasterProcessor:** Master Vol → EQ(3b) → Comp → Sat → Limiter, medidores Peak/RMS/PeakHold, curva transferencia comp
  - Tests: `cmake -S . -B build-tests -DMHAT_ONLY_TESTS=ON && cmake --build build-tests && ctest --test-dir build-tests`

### UI/JUCE (pendiente compilar)
- Panel FX con sliders por módulo (Fase 5)
- CompresorView: curva transferencia, osciloscopio in/out/GR, medidores dB, attack/release
- Vista "Notas" en piano roll (teclado + nombres de nota)
- Tono detectado en SamplesPage + botón "Afinar"
- **MIXER tab:** 10 tiras con faders, pan, pitch, mute, solo, medidores, acceso FX
- **MASTER tab:** Master Vol, EQ, Comp, Sat, Limiter, medidores Peak/RMS + Hold
- **PITCH tab:** afinación global, detune
- Plugin redimensionable + selector escala (50%-200%)
- Indicador tempo DAW visible

## Compilar en local
```bash
# Solo tests (rápido, sin JUCE)
cmake -S . -B build-tests -DMHAT_ONLY_TESTS=ON
cmake --build build-tests
ctest --test-dir build-tests --output-on-failure

# Plugin completo (descarga JUCE 8.0.6)
cmake -B build -A x64
cmake --build build --config Release
```
VST3: `build/MHAT_artefacts/Release/VST3/M-HAT.vst3` → copiar a `C:\Program Files\Common Files\VST3\`

## Compilar con GitHub
1. Subir a repo **privado** GitHub
2. Actions → M-HAT-VST3 → corregir errores compilación (log)
3. Cada push ejecuta tests + compila VST3

## Archivos importantes
- `HANDOFF.md` — Estado completo, reglas, plan Fase 5
- `INSTALACION_Y_COMPILACION.md` — Guía paso a paso
- `FASE5_COMPLETADA.md` — Resumen técnico Fase 5
- `FASE6_COMPLETADA.md` — Resumen técnico Fase 6
- `docs/ARCHITECTURE.md` — Arquitectura detallada
- `docs/ESPECIFICACION_ORIGINAL.md` — Especificación original del usuario

## Tus MIDIs
No subas MIDIs de terceros a repo público. Usa "Carpeta de MIDIs..." dentro del plugin para apuntar a ellos.
87 MIDIs entregados (algunos de terceros: khemics, 1loushi). Nota dominante 60 (C5 FL).
**Aún NO se han entregado WAVs** → pedir 1-2 para probar sampler.

## Próximos pasos
1. Subir a GitHub → corregir errores compilación JUCE (Fases 1-6)
2. Probar en FL Studio 26 (WAVs, MIDI, tempo, FX, drag&drop, Mixer, Master)
3. **Fase 7:** UI pestañas PITCH, MIXER, MASTER
4. **Fase 8:** Presets (6 base: DJ MICHEL DARK HATS, DETROIT TRAP HATS, DRILL HATS, FAST ROLLS, STREET HATS, AMERIKANO HATS)
5. **Fase 9:** Export WAV estéreo 16/24-bit, 44.1/48 kHz
6. **Fase 10:** Test completo FL Studio
