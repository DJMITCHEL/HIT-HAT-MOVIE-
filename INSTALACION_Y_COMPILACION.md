# M-HAT - Guía de Instalación y Compilación

**Proyecto:** M-HAT - DJ MICHEL HI-HAT CREATION STUDIO  
**Fase actual:** Fase 6 (Mixer + Master) - **DSP + Tests completados**  
**Entorno:** Windows 11 x64, FL Studio 26, Visual Studio 2022, CMake, JUCE 8.0.6

---

## 1. Requisitos Previos

### Software Necesario
- **Windows 11** de 64 bits
- **Visual Studio 2022** (Community, Professional o Enterprise)
  - Descarga: https://visualstudio.microsoft.com/es/downloads/
  - Al instalar, marcar: "Desarrollo para escritorio con C++" y "CMake"
- **Git** para clonar repositorios
  - Descarga: https://git-scm.com/download/win
- **CMake** (incluido en VS 2022, pero puede instalarse aparte si se prefiere)
  - Descarga: https://cmake.org/download/

### No Necesario (lo descarga CMake automáticamente)
- JUCE 8.0.6 se descarga automáticamente mediante `FetchContent` en CMakeLists.txt

---

## 2. Clonar el Repositorio (GitHub)

1. Crear cuenta en GitHub: https://github.com/
2. Crear repositorio **privado** llamado `M-HAT`
3. Subir todos los archivos de la carpeta `M-HAT` del ZIP
4. Clonar localmente:
   ```bash
   git clone https://github.com/TU_USUARIO/M-HAT.git
   cd M-HAT
   ```
5. (Opcional) Subir a GitHub desde la carpeta local:
   ```bash
   git add .
   git commit -m "Fase 5: procesadores DSP + compresor + pitch"
   git push origin main
   ```

### GitHub Actions (CI/CD)
El repositorio incluye `.github/workflows/build.yml` que:
- Ejecuta tests del núcleo (sin JUCE) en Ubuntu
- Compila el plugin VST3 en Windows y lo sube como artefacto
- **Primer paso obligatorio:** subir a GitHub → ir a pestaña "Actions" → ver si compila sin errores → si hay errores, copiar log y corregir ANTES de seguir

---

## 3. Compilación con CMake (Línea de Comandos)

### Opción A: Solo Tests del Núcleo (sin JUCE, rápido)
```bash
# Configurar
cmake -S . -B build-tests -DMHAT_ONLY_TESTS=ON

# Compilar
cmake --build build-tests

# Ejecutar tests
ctest --test-dir build-tests --output-on-failure
```
**Resultado esperado:** `TODOS LOS TESTS OK`

### Opción B: Compilar Plugin Completo (VST3)
```bash
# Configurar (descarga JUCE 8.0.6 automáticamente)
cmake -B build -A x64

# Compilar
cmake --build build --config Release
```

**Ubicación del VST3 resultante:**
```
build/MHAT_artefacts/Release/VST3/M-HAT.vst3
```

### Copiar VST3 a FL Studio
```bash
# Copiar a carpeta VST3 del sistema (requiere permisos de administrador)
copy "build\MHAT_artefacts\Release\VST3\M-HAT.vst3" "C:\Program Files\Common Files\VST3\"
```

---

## 4. Compilación con Visual Studio 2022 (Interfaz Gráfica)

1. Abrir Visual Studio 2022
2. Archivo → Abrir → Carpeta → seleccionar carpeta `M-HAT`
3. VS detectará `CMakeLists.txt` automáticamente
4. Esperar a que CMake configure (descargará JUCE)
5. En el explorador de soluciones, seleccionar configuración `Release` / `x64`
6. Compilar → Compilar todo (Ctrl+Shift+B)
7. El VST3 estará en `build/MHAT_artefacts/Release/VST3/M-HAT.vst3`

---

## 5. Prueba en FL Studio 26

### Paso 1: Cargar el Plugin
1. Abrir FL Studio 26
2. Ir a: Add → More → Manage Plugins
3. Buscar "M-HAT" → marcar como "Plugin" (no "Effect")
4. Añadir M-HAT al Channel Rack o Piano Roll

### Paso 2: Cargar Sonidos WAV
- **IMPORTANTE:** El plugin NO incluye sonidos. Debes cargar tus propios WAVs.
- En la pestaña **SAMPLES**, hacer clic en "Cargar WAV" o arrastrar archivos WAV desde el explorador.
- Máximo recomendado: 10 WAVs iniciales (el plugin soporta hasta 92 slots).
- Los sonidos de prueba "TEST" usan ruido sintético (etiquetado como no tuyo).

### Paso 3: Probar MIDI
1. En el Piano Roll, tocar notas **36 a 45** (C1 a D#2) → disparan slots 1-10.
2. Importar un archivo MIDI:
   - En pestaña **MIDI**, botón "Importar .mid"
   - Seleccionar uno de tus 87 MIDIs (ej. `HIT HAT (C) TRAP 1.mid`)
   - El modo por defecto es **PITCH** (nota 60 = 0 semitonos)
3. Arrastrar patrón desde el plugin al Piano Roll de FL:
   - En pestaña MIDI, botón "Arrastrar al DAW"
   - Arrastrar el icono `.mid` generado al Piano Roll de FL

### Paso 4: Verificar Tempo
- El plugin sigue el BPM del DAW automáticamente.
- En Fase 5 se añadirá indicador visible: "DAW 140 BPM, reproduciendo"
- Probar: cambiar BPM en FL (120 → 140 → 160) y verificar que los patrones se sincronizan.

### Paso 5: Probar Procesadores por Golpe (Fase 5)
1. Seleccionar un golpe en el piano roll.
2. En el inspector (panel derecho), activar módulos FX:
   - **EQ:** ajustar low/mid/high gains
   - **Compresor:** threshold, ratio, attack, release, knee, makeup
   - **Saturación:** drive, mix
   - **Transient:** attack %, sustain %
   - **Reverb:** size, damp, mix
   - **Delay:** sync (1/4, 1/8, 1/16...), feedback, mix
3. **Compresor visual:** la curva de transferencia y GR en vivo se mostrarán en tiempo real.
4. **Start/Length/Reverse:** ahora afectan al audio real.

### Paso 5b: Probar Mixer y Master (Fase 6)
1. Ir a pestaña **MIXER** (cuando UI esté lista):
   - 10 tiras de canal: fader Volume, knob Pan, Pitch, Fine, Mute, Solo
   - Medidores Peak + RMS por canal en tiempo real
   - Solo exclusivo: activar Solo en un canal silencia los demás
2. Ir a pestaña **MASTER**:
   - Master Volume fader
   - Master EQ (Low shelf 120Hz, Mid peak, High shelf 8kHz)
   - Master Compresor (Threshold, Ratio, Attack, Release, Knee, Makeup) + curva transferencia + GR
   - Master Saturación (Drive, Mix)
   - Master Limiter (Ceiling, Release)
   - Medidores Peak L/R, RMS L/R, Peak Hold L/R

### Paso 6: Detección de Tono del Sample
- En pestaña **SAMPLES**, cada sample muestra su tono detectado (ej. "C5", "F#5 +12c" o "sin tono").
- Botón "Afinar" permite corregir cents.
- Los hi-hats son ruido → mostrarán "sin tono" si no hay periodicidad clara.

### Paso 7: Redimensionar Plugin
- La ventana es redimensionable (Fase 5).
- En el menú del plugin (esquina superior), selector de escala: 50%, 75%, 100%, 125%, 150%, 200%.
- El tamaño se guarda con el proyecto de FL.

---

## 6. Estructura del Proyecto

```
M-HAT/
├── CMakeLists.txt                 # Configuración CMake + JUCE FetchContent
├── .github/workflows/build.yml    # GitHub Actions (CI/CD)
├── Source/
│   ├── Audio/                     # AudioEngine, Trigger, SpscRing
│   ├── Midi/                      # MidiEngine, MidiPatternEditor, PatternOps
│   ├── Sampler/                   # SampleManager
│   ├── Processing/                # FxParams, Biquad, Compressor, Saturation, Transient, Reverb, Delay, PitchEngine, HitFxChain
│   ├── Mixer/                     # MixerEngine, MasterProcessor (Fase 6)
│   ├── UI/                        # MHatLookAndFeel, SamplesPage, MidiPage
│   └── PluginProcessor/Editor    # Entrada principal JUCE
├── Tests/
│   └── core_tests.cpp             # Tests del núcleo + DSP (Fase 5) + Mixer/Master (Fase 6)
└── docs/                          # ARCHITECTURE.md, ESPECIFICACION_ORIGINAL.md
```

---

## 7. Notas Importantes

### Compilación con JUCE (riesgo alto)
- **NUNCA se ha compilado código JUCE** en el entorno de desarrollo (sin Windows/JUCE/FL).
- Primer paso: GitHub Actions → corregir errores de compilación (pegar log).
- Puntos de riesgo: `FontOptions` (JUCE 8), `Optional::hasValue()`, `SafePointer` en lambdas, `FileChooser::launchAsync`, encoding ASCII (MSVC).

### Sonidos
- **NO inventar sonidos.** El usuario debe cargar sus propios WAVs.
- Los 10 WAVs iniciales los proporcionará DJ MICHEL.
- Botón "Sonidos de prueba (TEST)" usa ruido sintético, etiquetado como no suyo.

### MIDI
- 87 MIDIs entregados (algunos de terceros: khemics, 1loushi).
- Resolución 96 PPQ, 4/4, tempos 102-168 BPM, nota dominante 60 (C5 en FL).
- Modo de importación por defecto: **PITCH** (nota 60 = 0 st).

### Tempo y Tonalidad
- El plugin sigue el BPM del DAW (VST3 ProcessContext).
- **NO detecta tonalidad de FL Studio** (FL no la envía).
- AUTO KEY solo analiza MIDI recibido; MANUAL siempre funciona.

### Compresor Visual
- La visualización (entrada/salida/GR, curva, attack/release) usa el **detector real**.
- Nunca animación falsa.

---

## 8. Próximos Pasos (Fases 7-10)

| Fase | Contenido | Estado |
|------|-----------|--------|
| 5 | Procesadores por golpe + compresor visual + notas piano roll + tono sample + redimensionado | ✅ DSP + Tests (UI pendiente) |
| 6 | MixerEngine (10 canales) + MasterProcessor | ✅ DSP + Tests |
| 7 | Pestañas PITCH, MIXER, MASTER (UI) | ⏳ Pendiente |
| 8 | PresetManager (6 presets base) | ⏳ Pendiente |
| 9 | ExportManager: WAV 16/24-bit, 44.1/48 kHz | ⏳ Pendiente |
| 10 | Probar en FL Studio 26 (MIDI out, drag&drop, tempo) | ⏳ Pendiente |

---

## 9. Contacto y Soporte

- **Proyecto:** M-HAT - DJ MICHEL HI-HAT CREATION STUDIO
- **Documentación:** `docs/ARCHITECTURE.md`, `docs/ESPECIFICACION_ORIGINAL.md`
- **Handoff:** `HANDOFF.md` (estado completo y plan detallado)

**Recuerda:** Trabajar POR FASES. No declarar terminado nada que no funcione. No botones decorativos. No eliminar funciones anteriores.