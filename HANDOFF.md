# M-HAT - Documento de traspaso (leer primero)

Proyecto: **M-HAT - DJ MICHEL HI-HAT CREATION STUDIO**, plugin VST3 (instrumento) para FL Studio 26,
Windows 11 x64, C++17 + JUCE 8 + CMake. Idioma de trabajo con el usuario: **espanol**.
Especificacion completa original del usuario: `docs/ESPECIFICACION_ORIGINAL.md`.
Referencia de estetica (imagen del usuario): `docs/referencia/estetica_platone_referencia.jpeg`.

## 1. Como trabajar con este usuario (reglas que pidio)
- Trabajar POR FASES. Tras cada fase: listar archivos creados, que esta terminado, que queda pendiente,
  comprobar que compila, corregir errores antes de seguir. **No declarar terminado nada que no funcione.**
- No sustituir funciones reales por botones decorativos. No eliminar funciones anteriores. No cambiar el
  diseno visual sin justificarlo.
- NO inventar sonidos ni usar sonidos de referencia como si fueran suyos. Los 10 WAV iniciales los dara el usuario.
  (Existe un boton "Sonidos de prueba (TEST)" con ruido sintetico, etiquetado como no suyo.)
- Ser honesto: la compilacion con JUCE NO se ha podido probar desde el entorno donde se escribio (sin internet,
  sin JUCE, sin Windows, sin FL Studio). Ver seccion 3.
- Le gustan las **vistas previas interactivas** (maquetas HTML con botones que suenan) y las imagenes de como se vera.
- Estetica elegida: negro/gris oscuro + **amarillo #FFC400**, paneles redondeados, knobs de anillo luminoso, lineas
  de neon, medidores animados. Referencia: imagen de Platone Studio (cian); se mantuvo el amarillo por ser su marca.
  Una variante cian fue mostrada como alternativa; el usuario no eligio todavia.

## 2. Estado por fases
| Fase | Contenido | Estado |
|------|-----------|--------|
| 1 | Estructura, CMake, JUCE (FetchContent 8.0.6), editor 5 pestanas vacias, estado APVTS | hecha (sin compilar) |
| 2 | AudioEngine: 10 slots, 32 voces, MIDI sample-accurate, master suavizado, medidor | hecha (sin compilar) |
| 3 | Sampler: cargar WAV (boton / arrastrar), forma de onda real, preescucha, bancos .mhatbank, hasta 92 slots, relevo seguro entre hilos, estado en el proyecto | hecha (sin compilar) |
| 4 | Motor MIDI: patrones, piano roll, importar/exportar .mid, generadores, humanizar/swing, tempo del DAW, arrastrar al DAW | nucleo **probado**; UI/JUCE sin compilar |
| 5 | Procesadores por golpe (EQ, compresor, saturacion, transient, reverb, delay), Start/Length/Reverse reales, visualizacion del compresor | **NO empezada** (ver seccion 5) |
| 6 | MixerEngine (10 canales) + MasterProcessor (comp, EQ, sat, limiter, Peak/RMS) | pendiente |
| 7 | Pestanas PITCH, MIXER, MASTER (UI) | pendiente |
| 8 | PresetManager (guardar/modificar/borrar; DJ MICHEL DARK HATS, DETROIT TRAP HATS, DRILL HATS, FAST ROLLS, STREET HATS, AMERIKANO HATS) | pendiente |
| 9 | ExportManager: WAV estereo 16/24 bit, 44.1/48 kHz, render de patron y loops a BPM | pendiente |
| 10 | Compilar y probar en FL Studio 26 (MIDI out real, drag&drop, tempo, redimensionado) | pendiente |

Peticiones nuevas del usuario aun sin implementar (incluirlas en la Fase 5/7):
1. **Notas en el piano roll**: mostrar los nombres de nota de los golpes y una vista "Notas" (eje vertical = pitch con teclado).
   Convencion de FL Studio: MIDI 60 = **C5** (octava = nota/12).
2. **Tono del sample en el sampler**: mostrar la nota/tono detectado de cada sample (YIN/autocorrelacion). Los hats son ruido:
   mostrar "sin tono" cuando la confianza sea baja; no inventar tono. Opcion "Afinar" (corregir cents).
3. **Sincronizar el tempo del plugin con FL**: ya sigue el BPM y la posicion del host (`MidiEngine`); falta un indicador visible
   ("DAW 140 BPM, reproduciendo") y probarlo en FL.
4. **Plugin redimensionable**: `setResizable(true,true)`, limites, guardar tamano en el estado y selector de escala
   (`setScaleFactor`: 50 %, 75 %, 100 %, 125 %, 150 %, 200 %).
5. **Compresor visual** (pedido antes): mostrar entrada y salida de volumen, reduccion de ganancia en vivo, curva de transferencia con el punto de
   trabajo, y que se vea el efecto de **attack, ratio, knee, release**. Debe salir del detector real (nunca animacion falsa).
   Hay una maqueta interactiva HTML hecha con Web Audio como referencia visual; la version C++ no existe.

## 3. Que esta probado y que NO
**Probado (g++ 11+, `-fsanitize=address,undefined`, 0 avisos):** todo el nucleo sin JUCE:
`Pattern`, `PatternOps`, `MidiFileIO` (importar/exportar SMF), `PatternScheduler`, `MidiEngine`, `SpscRing/Handoff`.
`Tests/core_tests.cpp`; con la variable `MHAT_TEST_MIDI_DIR` tambien prueba carpeta de MIDIs reales (87 del usuario:
86 importan, 1 no tiene notas, 9466 notas, ida y vuelta correcta en los 86).
Ejecutar: `cmake -S . -B build-tests -DMHAT_ONLY_TESTS=ON && cmake --build build-tests && ctest --test-dir build-tests --output-on-failure`
(el workflow de GitHub ya lo hace en un job `core-tests`).

**NO compilado nunca (alto riesgo de errores menores de compilacion):** todo lo que usa JUCE:
`AudioEngine`, `SampleManager`, `MidiPatternEditor`, `PluginProcessor/Editor`, `UI/*` (`SamplesPage`, `MidiPage`, `MHatLookAndFeel`).
No se sabe si el workflow de GitHub Actions llego a ponerse en verde. **Primer paso: subir a GitHub, mirar el log de Actions y corregir
errores de compilacion antes de anadir nada.**
Puntos a vigilar: API `juce::FontOptions` (JUCE 8), `juce::Optional` (`hasValue()`), `Component::SafePointer` en lambdas,
`FileChooser::launchAsync`, `performExternalDragDropOfFiles`, codificacion de fuentes (usar solo ASCII en literales; MSVC).

**No verificado en FL Studio:** que FL entregue BPM/posicion (VST3 ProcessContext), salida MIDI del VST3 (`producesMidi`) y puerto MIDI de salida
del wrapper, arrastrar y soltar archivos al plugin, arrastrar el .mid desde el plugin al piano roll/playlist de FL, redimensionado.
No afirmar que "detecta la tonalidad de FL": FL no la envia; AUTO KEY solo puede analizar el MIDI recibido. El selector MANUAL debe funcionar siempre.

## 4. Arquitectura (resumen; detalle en `docs/ARCHITECTURE.md`)
- Notas MIDI entrantes: nota 36+N dispara el slot N+1 (maximo 92 slots = notas 36..127).
- `Source/Audio/AudioEngine`: 32 voces polifonicas, interpolacion lineal, pan 0 dB al centro (L=cos*sqrt2, R=sin*sqrt2),
  colas FIFO mensajes->audio y audio->mensajes (lo retirado se libera en el hilo de mensajes; **nunca** se libera ni reserva memoria en audio).
  `processBlock(out, midi, scheduledHits, n)` mezcla por offset de muestra los eventos MIDI y los golpes del secuenciador.
- `Source/Audio/Trigger.h`: `TriggerParams` (slot, velocity, volumeDb, pan, pitchSemis, fineCents), `ScheduledHit`, `TransportInfo`.
- `Source/Audio/SpscRing.h`: `SpscRing` (cola 1 productor/1 consumidor) y `Handoff<T>` (relevo seguro de datos inmutables a audio).
- `Source/Midi/Pattern.h`: **resolucion interna 960 ticks por negra**, 4/4, `Hit` (tick, length, slot, note, velocity, volumeDb, pan, pitch, fine,
  start, lengthPct, reverse, mute, solo, fxBypass), `Pattern` (hasta 32 compases), `PlayPattern` (version inmutable para audio).
  Los patrones se guardan en tiempo MUSICAL: siguen solos el BPM del DAW.
- `PatternOps`: addHit, deleteHits, moveHits, quantize, swing, humanize, roll, stutter, triplet, repeat, variation, combine,
  copy/paste, scaleTime. `MidiFileIO`: importar SMF (modo PITCH: nota 60 = 0 st, o modo SLOTS: nota 36 = slot 1), exportar SMF
  (notas = slots o notas = pitch, BPM en el meta-evento, repeticiones).
- `MidiEngine` (audio): sigue transporte del host (posicion en negras + BPM) o reloj interno (boton PLAY), velocidad x0.5/x1/x2,
  evita golpes duplicados/perdidos entre bloques (`PlayCursor`).
- `MidiPatternEditor` (hilo de mensajes): 8 patrones, seleccion, portapapeles, importar/exportar, estado (ValueTree "PATTERNS"),
  `edit(lambda)` = bloquea, edita, publica a audio y notifica a la UI.
- `SampleManager`: lee WAV/AIFF/FLAC (max 30 s), picos para la forma de onda, bancos `.mhatbank` (XML con ruta absoluta y relativa), estado ("SAMPLES").
- UI: `MHatLookAndFeel` (knob anillo luminoso), `SamplesPage`, `MidiPage` (piano roll por slots, velocity, inspector de golpes, generadores,
  biblioteca de carpeta de MIDIs, exportar, arrastrar al DAW). Pestanas PITCH, MIXER, MASTER son placeholders.
- Hallazgos de los MIDIs del usuario (87 archivos "HIT HAT ..."): PPQ 96, 4/4, tempos 102 a 168 BPM, casi todos 8 compases, un solo canal,
  nota dominante 60 y el resto como variaciones de pitch; rejilla de 1/16 con 1/32, 1/64 y tresillos; **478 notas con duracion 0**
  (se les da 1/16); velocities 4 a 127. Por eso el modo de importacion por defecto es PITCH. Los MIDIs son de terceros y **no van en el repo**.

## 5. Plan detallado de la FASE 5 (diseno ya decidido; implementar en este orden)
Principio: todo el DSP y la logica en C++ **sin JUCE** (header-only o .cpp en `Source/Processing`) para poder probarlo con g++ y tests.
1. `Processing/FxParams.h`: `struct FxParams` con modulos on/off y parametros: EQ (low shelf 120 Hz, mid peak con frecuencia, high shelf 8 kHz),
   Compressor (thr, ratio, attack ms, release ms, knee dB, makeup dB), Saturation (drive dB, mix %), Transient (attack %, sustain %),
   Reverb (size, damp, mix), Delay (time ms o sync a BPM: 1/4, 1/8, 1/16, 1/8T, 1/16T, 1/8 punteado; feedback; mix). Anadir `FxParams fx` a `Hit`,
   serializacion a texto (para ValueTree), `anyOn()`.
2. `Biquad.h` (RBJ: peak, low/high shelf), `EqProcessor`, `Compressor` (feed-forward, rodilla blanda, detector en dB, suavizado attack/release
   en dominio dB, estereo enlazado, makeup, bypass), `SaturationProcessor` (tanh con compensacion), `TransientShaper` (envolventes rapida/lenta),
   `StereoDelay` (buffer prealocado, realimentacion con paso bajo), `ReverbProcessor` (Freeverb: 8 combs + 4 allpass por canal, escalado por sample rate).
3. `CompressorMonitor`: anillo de 512 columnas {entrada, salida, GR} escritas por el hilo de audio con `std::atomic<float>` (relaxed) cada ~1.3 ms
   (`sampleRate/750` muestras) + valores en dB; la UI las lee sin bloqueos. Una instancia para el golpe seleccionado (`hitId` en `TriggerParams`,
   la UI fija el id monitorizado) y otra para el Master (Fase 6).
4. `HitFxChain` (por voz, orden del usuario): Pitch -> Volume -> Pan -> EQ -> Compressor -> Saturation -> Transient -> Reverb -> Delay.
   `prepare(sr)` reserva TODO (delay max 1 s, reverb) fuera del hilo de audio; `start(fx, bypass, bpm, monitor)` configura y limpia solo los
   modulos activos; calcula la **cola** (reverb por tamano, delay por feedback) y la voz sigue viva hasta que acabe.
5. `HitVoice` (std, reemplaza el struct Voice de `AudioEngine`): reproduce con **Start, Length (1..100 %), Reverse reales** (fundidos cortos
   0.5 ms entrada / 2 ms salida para evitar clics), tune del slot, y pasa por `HitFxChain`. Robo de voces: primero las que estan en cola, luego la mas antigua.
   `TriggerParams` debe llevar todos los parametros del golpe + `fx` + `hitId` + `bpm` (`makeTrigger(const Hit&, bpm)`).
6. Tests (g++): EQ (shelf/peak ganancia correcta), compresor (salida estatica = thr + (in-thr)/ratio con entrada continua, attack lento reduce menos
   al principio, release recupera, monitor recibe columnas con GR<0), transient (attack +100 sube pico, sustain -100 baja cola), saturacion acotada,
   delay (eco en la muestra correcta, nada antes), reverb (cola finita que decae), `HitVoice` (reverse = fuente invertida, start, length, cola de FX), round trip de `FxParams`.
7. `Processing/PitchEngine`: `detectPitch` (YIN, ventana de 4096 en la zona mas fuerte, umbral 0.15, tonal solo si hay minimo claro), `noteName` (convencion FL: C5 = 60),
   afinacion por slot (`tuneSemis` con comando `SetTune` por la cola FIFO), boton "Afinar" en `SamplesPage`, texto "Tono F#5 +12c" o "sin tono". Probar con senos y ruido.
8. UI: vista **Notas** del piano roll (teclado con nombres, golpe en su fila = 60 + pitch, arrastrar vertical = pitch), nombres de nota dentro de los golpes, zoom horizontal;
   panel FX con selector de modulo (EQ/COMP/SAT/TRANS/REV/DELAY), interruptor de modulo y sliders; **CompressorView**: curva de transferencia con punto de
   trabajo, osciloscopio entrada (gris) / salida (amarillo) / GR (rojo), medidores IN/OUT/GR en dB, mini grafico de respuesta attack/release; boton "Probar golpe".
9. Editor: indicador de tempo del DAW (`MidiEngine` expone host playing/BPM/ppq por atomics), redimensionable (`setResizeLimits`, tamano guardado en el estado)
   y selector de escala (`setScaleFactor`).
Despues: Fase 6 (Mixer/Master), 7 (pestanas PITCH/MIXER/MASTER), 8 (presets), 9 (exportacion WAV), 10 (probar en FL).

## 6. Estructura del repositorio
```
CMakeLists.txt            plugin VST3 + opciones MHAT_BUILD_TESTS / MHAT_ONLY_TESTS (tests sin JUCE)
.github/workflows/build.yml   job core-tests (ubuntu) + job build (windows, sube M-HAT.vst3 como artefacto)
Source/Audio/             AudioEngine, Trigger.h, SpscRing.h
Source/Midi/              Pattern, PatternOps, MidiFileIO, PatternScheduler, MidiEngine (std) + MidiPatternEditor (JUCE)
Source/Sampler/           SampleManager
Source/UI/                MHatLookAndFeel, SamplesPage, MidiPage
Source/Processing|Mixer|Presets|Export/   vacios (fases 5 a 9)
Tests/core_tests.cpp      pruebas del nucleo
docs/                     ARCHITECTURE.md, ESPECIFICACION_ORIGINAL.md, PROMPT_NUEVA_CUENTA.md, referencia/
```
Compilar en local: `cmake -B build -A x64` y `cmake --build build --config Release`; el VST3 queda en
`build/MHAT_artefacts/Release/VST3/M-HAT.vst3` (copiar a `C:\Program Files\Common Files\VST3\`).

## 7. Preferencias tecnicas ya decididas
- JUCE 8.0.6 fijado con FetchContent (sin submodulos). Solo ASCII en literales de texto del codigo.
- Hilo de audio: sin new/delete, sin mutex, sin disco, sin juce::String. Datos compartidos solo por `Handoff`/FIFO o atomics.
- Cualquier cambio de la UI que toque el patron pasa por `MidiPatternEditor::edit(...)`.
- Start/Length/Reverse/FX bypass ya se guardan en el estado y en los golpes, pero **todavia no se aplican al audio** (Fase 5).
