# Especificacion original del usuario (texto integro)

PROYECTO: M-HAT - DJ MICHEL HI-HAT CREATION STUDIO

Quiero que actues como desarrollador senior especializado en plugins VST3, C++, JUCE, procesamiento digital de audio (DSP), MIDI y diseno de interfaces profesionales para produccion musical.

Vamos a desarrollar un plugin VST3 REAL para FL Studio 26 llamado: M-HAT - DJ MICHEL HI-HAT CREATION STUDIO

No quiero una simple maqueta visual. Quiero un instrumento virtual funcional, con motor de audio, sampler, generador MIDI, procesamiento individual y una interfaz grafica profesional.

## 1. TECNOLOGIA
C++17 o superior. JUCE Framework. Formato VST3. CMake para compilacion. Windows 11 de 64 bits. Compatibilidad con FL Studio 26. Procesamiento de audio en tiempo real. Arquitectura modular y codigo organizado. El proyecto debe poder abrirse y compilarse desde Visual Studio o mediante CMake.

## 2. DISENO VISUAL
Interfaz profesional inspirada en plugins comerciales de produccion musical. Fondo negro y gris oscuro. Amarillo intenso como color principal. Detalles metalicos. Knobs iluminados. Medidores animados. Formas de onda reales. Tipografia moderna. Estetica urbana, oscura y agresiva. Nombre principal: M-HAT. Marca: DJ MICHEL. Interfaz limpia, organizada y suficientemente grande para trabajar comodamente.

## 3. PESTANA SAMPLES
Sampler con 10 espacios iniciales para cargar archivos WAV. Funciones: importar WAV; arrastrar y soltar; reproducir y preescuchar cada sonido; cambiar los sonidos sin perder el patron MIDI; visualizar la forma de onda real; mostrar nombre y duracion; crear bancos de sonidos; anadir mas muestras sin limite artificial de 10; guardar y recuperar bancos. Los 10 sonidos iniciales los proporcionara el usuario posteriormente. No inventes archivos de sonido ni utilices sonidos de referencia como si fueran mis archivos.

## 4. MOTOR MIDI
Importar archivos MIDI. Crear patrones desde cero. Editar notas individualmente. Anadir y eliminar golpes. Mover notas. Duplicar patrones. Copiar y pegar secuencias. Combinar diferentes patrones MIDI. Modificar velocity individual. Crear rolls, stutters, triplets, repeticiones, variaciones. Humanizacion. Swing. Sincronizacion de BPM con FL Studio. Quiero poder utilizar mis propios archivos MIDI como referencia y anadir nuevos archivos posteriormente.
IMPORTANTE: estudiar la mejor implementacion de MIDI dentro de JUCE para VST3 y comprobar la compatibilidad real con FL Studio. No simular una salida MIDI que no funcione. Incluir exportacion de patrones MIDI a archivos .mid.

## 5. EDICION INDIVIDUAL DE CADA GOLPE
Cada nota MIDI con sus propios parametros: Volume -inf a +6 dB; Pan -100 a +100; Pitch -24 a +24 semitonos; Fine Tune -100 a +100 cents; Velocity 0-127; Start (posicion inicial de reproduccion); Length (duracion); Reverse; Mute; Solo; Bypass de efectos. Cada golpe puede seleccionar uno de los sonidos WAV disponibles.
IMPORTANTE: los parametros individuales deben guardarse con el proyecto y con los presets. Tambien debe ser posible seleccionar varios golpes y modificar parametros simultaneamente.

## 6. SISTEMA DE TONALIDAD
AUTO KEY: detectar tonalidad mediante informacion MIDI disponible; permitir recibir informacion de tonalidad desde una fuente compatible; mostrar la tonalidad detectada; aplicar el ajuste correspondiente.
MANUAL KEY: selector de las 12 notas; selector de modo mayor y menor; subir y bajar semitonos; afinacion individual de cada golpe.
La tonalidad automatica debe ser tecnicamente realista. No afirmar que se detecta la tonalidad de FL Studio si el host no proporciona esa informacion. El selector manual siempre debe funcionar.

## 7. PROCESAMIENTO INDIVIDUAL
Cada golpe con cadena de efectos independiente. Modulos: 1 Pitch, 2 Volume, 3 Pan, 4 EQ, 5 Compressor, 6 Saturation, 7 Transient Shaper, 8 Reverb, 9 Delay. Cada modulo: activacion y desactivacion, controles propios, bypass, visualizacion de parametros. El procesamiento debe ser real, no solamente visual. Optimizar para evitar cortes de audio y problemas de rendimiento.

## 8. COMPRESOR PROFESIONAL
Threshold, Ratio, Attack, Release, Knee, Makeup Gain, Bypass. VISUALIZACION: medidor de entrada, medidor de salida, medidor de Gain Reduction en dB, curva de compresion, visualizacion dinamica del procesamiento, indicador de reduccion de ganancia en tiempo real. La reduccion de ganancia debe proceder del detector real del compresor, no de una animacion ficticia.

## 9. PESTANA MIXER
10 canales iniciales, uno por cada sonido WAV. Cada canal: Volume, Pan, Pitch, Mute, Solo, medidor de senal, acceso a efectos, indicador de actividad. Los canales controlan individualmente los sonidos y sus golpes asociados.

## 10. PESTANA MASTER
Seccion de procesamiento general: Compressor, EQ, Saturation, Limiter opcional, medidores Peak y RMS, medidor de salida, control de volumen Master. Procesa la mezcla final de todos los Hi-Hats.

## 11. EXPORTACION
Archivos MIDI. WAV estereo. WAV a 24 bits y a 16 bits. 44.1 kHz y 48 kHz. Render del patron completo. Render de loops sincronizados con BPM. El usuario selecciona la ubicacion de guardado.

## 12. PRESETS
Guardar: sonidos cargados, patrones MIDI, BPM, tonalidad, volumen, pan, pitch, velocity, cadenas de efectos, parametros del compresor, configuracion Master.
Ejemplos: DJ MICHEL DARK HATS, DETROIT TRAP HATS, DRILL HATS, FAST ROLLS, STREET HATS, AMERIKANO HATS. Los presets se pueden guardar, modificar y eliminar.

## 13. ORGANIZACION DE LA INTERFAZ
Cinco pestanas: SAMPLES, MIDI, PITCH, MIXER, MASTER. Mantener el diseno negro y amarillo de DJ MICHEL. Las formas de onda, los secuenciadores, los knobs y los medidores deben ser funcionales y estar conectados al motor de audio.

## 14. ARQUITECTURA DEL CODIGO
Modulos separados: AudioEngine, SampleManager, MidiEngine, MidiPatternEditor, VoiceManager, PerHitProcessor, PitchEngine, Compressor, EQProcessor, SaturationProcessor, EffectsEngine, MixerEngine, MasterProcessor, PresetManager, ExportManager, PluginProcessor, PluginEditor. Buenas practicas de C++ y JUCE. Evitar asignaciones de memoria innecesarias en el hilo de audio. Evitar bloqueos, problemas de sincronizacion y operaciones de disco en el hilo de audio. Implementar guardado y recuperacion del estado del plugin.

## 15. FORMA DE TRABAJO
Trabajar por fases, NO crear todo de golpe. Fases: 1 analizar entorno; 2 arquitectura; 3 carpetas; 4 configurar JUCE y CMake; 5 primera version compilable; 6 motor de audio; 7 sampler; 8 MIDI; 9 procesadores individuales; 10 interfaz; 11 presets; 12 compilar y probar el VST3 en FL Studio.
Despues de cada fase: indicar archivos creados, funciones terminadas, que queda pendiente, comprobar que compila, corregir errores antes de continuar, no declarar una funcion terminada si no funciona realmente. Si necesitas WAV o MIDI, solicitarlos cuando llegue el momento. No sustituir funcionalidades reales por botones decorativos. No eliminar funciones anteriores. No cambiar el diseno visual sin justificarlo.

## OBJETIVO FINAL
Plugin VST3 profesional llamado M-HAT, desarrollado por DJ MICHEL, que permita crear patrones de Hi-Hats de Trap, Drill y Detroit Trap utilizando mis propios sonidos WAV y archivos MIDI. Debe funcionar dentro de FL Studio 26, permitir procesamiento individual de cada golpe, mostrar visualmente el audio y el comportamiento del compresor en tiempo real y permitir exportar el resultado final.
