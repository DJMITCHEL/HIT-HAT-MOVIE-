# TODO lo que DJ MICHEL me ha dicho y entregado (para continuar en otra cuenta)

Cuenta original: conversacion sobre el plugin **M-HAT - DJ MICHEL HI-HAT CREATION STUDIO**.
Este archivo recoge, en orden, todas las peticiones, archivos, preferencias y decisiones. Esta autocontenido: la especificacion
original completa va como Anexo A. Los archivos del proyecto estan en `M-HAT-proyecto-completo.zip` (leer tambien `HANDOFF.md` dentro).

## 1. Quien es y como trabaja
- Se hace llamar **DJ MICHEL**. Produce **Trap, Drill y Detroit Trap**. Usa **FL Studio 26** en **Windows 11 de 64 bits**.
- Escribe en **espanol**, mensajes cortos y directos; pide resultados visuales (imagenes, maquetas, **vistas previas interactivas con botones**).
- Quiere un plugin VST3 **REAL y funcional**, no una maqueta: motor de audio, sampler, generador MIDI, procesamiento por golpe e interfaz profesional.
- Usa sus propios sonidos WAV (los dara el) y sus propios MIDI (87 archivos ya entregados).
- Quiere continuar el proyecto en **otra cuenta**; por eso se recopila todo aqui.

## 2. Cronologia de todo lo que pidio (casi literal, en orden)
1. Envio la **especificacion completa** (Anexo A) y pidio: *"Quiero crear ese plugin. Dime como hacerlo en GitHub. Bien explicado, y dame 3 visualizaciones de como sera el plugin y explicame cada cosa que hace."*
   - Se le explico el flujo GitHub (repo privado, Visual Studio 2022, CMake, JUCE, GitHub Actions que compila el .vst3 en Windows) y se hicieron 3 maquetas (SAMPLES, MIDI, MIXER con compresor).
2. *"Dame 2 formas diferentes del plugin: mira en internet los skins de plugins y creala en base a eso y dejame verlo."*
   - Se investigo y se hicieron 2 estilos: A) hardware (placa metalica, pads, knobs con anillo) y B) moderno minimalista.
3. *"Dame lo para esto en GitHub."* -> se entrego el ZIP de la **Fase 1** (CMakeLists, esqueleto JUCE, workflow de GitHub Actions).
4. Subio una **imagen de referencia de estetica** (`IMG_2866.jpeg`, plugins de Platone Studio: paneles oscuros redondeados, knobs de anillo luminoso cian, lineas de neon, analizador de espectro):
   *"Utiliza esta estetica para mi plugin. Y comenzamos la segunda fase. Y dame una imagen de como se veria ya hecho."*
   -> **Fase 2** (motor de audio, 10 slots, 32 voces, nueva estetica) y una imagen del resultado final. Se mantuvo el **amarillo** (su marca) y se ofrecio cian como variante.
5. *"Pasa la fase 3."* -> **Fase 3** (sampler: cargar WAV, arrastrar y soltar, forma de onda, preescucha, bancos, hasta 92 slots, estado en el proyecto).
6. *"Dame 3 imagenes diferentes de como se veria."* -> 3 maquetas (SAMPLES amarilla, MIXER en cian, PITCH).
7. *"Crea un previo para ver como funciona ahora mismo, como antes que me dabas un previo que yo podia interactuar con los botones."*
   -> vista previa interactiva (Web Audio): sampler con sonidos de prueba, secuenciador, tonalidad, mixer, master con compresor. Aviso dado: es una simulacion web, no el VST.
8. Subio **`HIT_HAT_MID_1.zip`** (87 MIDIs) y dijo: *"TE PASO LOS MIDS. VAMOS CON LA FASE 4. TAMBIEN QUIERO QUE SE PUEDA EXPORTAR PARA EL DAW Y QUE SE PUEDA PONER A TEMPO LOS MID. QUE EL COMPRESOR SE VEA COMO ACTUAR VISUALMENTE, QUE SE VEA COMO SE VE EL ATTACK, TAMBIEN EL RATIO Y EL RESTO, QUE SE VEA LA ENTRADA Y SALIDA DEL VOLUMEN."*
   -> **Fase 4** (motor MIDI) entregada. Exportar .mid y arrastrar al DAW hechos; tempo: los patrones siguen el BPM del DAW. **El compresor visual NO esta hecho todavia** (es de la Fase 5).
9. *"Listo, vamos con el paso 5, y tambien quiero que agregue al piano roll las notas, y al sampler tambien que se vea en que tono esta el sampler, que se ajuste el tempo del plugin al DAW FL para que se sincronicen, que me de la posibilidad de agrandar o empequenecer mas el plugin."*
   -> Se empezo a preparar la Fase 5 (diseno decidido) pero **no se implemento**; quedo documentada en `HANDOFF.md`.
10. *"Dame todo el proyecto para darselo a otra cuenta que tengo para continuar con esto."* -> `M-HAT-proyecto-completo.zip`.
11. *"Dame toda tu informacion que te di en todo este tiempo... todo es todo, y dime como se la doy a la otra cuenta."* -> este archivo.

## 3. Archivos que subio
- `IMG_2866.jpeg`: referencia de estetica (Platone Studio). Copia en el ZIP: `docs/referencia/estetica_platone_referencia.jpeg`.
- `HIT_HAT_MID_1.zip`: 87 archivos MIDI "HIT HAT ..." (algunos de terceros, p. ej. creditos de khemics y 1loushi en los nombres). Lista en el Anexo B.
- **Todavia NO ha entregado ningun WAV** (los 10 sonidos iniciales). Cuando toque probar el sampler hay que pedirle 1 o 2.

## 4. Reglas que impuso (cumplirlas siempre)
- Trabajar por fases; despues de cada una: archivos creados, que esta terminado, que queda, comprobar que compila, corregir antes de seguir.
- No declarar terminada ninguna funcion que no funcione. No botones decorativos. No eliminar funciones anteriores. No cambiar el diseno sin justificarlo.
- No inventar sonidos ni usar sonidos de referencia como si fueran suyos.
- No simular una salida MIDI que no funcione. No afirmar que se detecta la tonalidad de FL Studio (FL no la envia; AUTO KEY solo analiza el MIDI recibido; el MANUAL siempre funciona).
- El compresor debe mostrar la reduccion de ganancia del **detector real**, nunca una animacion falsa.
- Los parametros por golpe deben guardarse con el proyecto y los presets; se pueden editar varios golpes a la vez.

## 5. Estetica y decisiones de diseno
- Negro/gris oscuro + **amarillo #FFC400**, paneles redondeados, **knobs con anillo luminoso**, lineas de neon, medidores animados, formas de onda reales.
- Pestanas: SAMPLES, MIDI, PITCH, MIXER, MASTER. Ventana inicial 1000x640.
- Variante en cian mostrada (igual que su referencia); **aun no ha elegido** entre amarillo y cian.
- Cambiar de color es una linea en `UI/MHatLookAndFeel.h`.

## 6. Decisiones tecnicas ya tomadas
- C++17, JUCE 8.0.6 (FetchContent), CMake, VST3, instrumento con MIDI in y out. Solo ASCII en los textos del codigo.
- Resolucion interna 960 ticks por negra; patrones en tiempo musical (siguen el BPM del DAW). Notas MIDI entrantes 36+N -> slot N+1 (max 92 slots).
- MIDIs del usuario: importacion por defecto en modo PITCH (nota 60 = 0 st), porque casi todos usan la nota 60 con variaciones de pitch.
- Convencion de nombres de nota de FL Studio: **MIDI 60 = C5**.
- Hilo de audio sin reservas de memoria, sin bloqueos, sin disco; relevo entre hilos con colas FIFO.
- Plan de la Fase 5 completo (EQ, compresor, saturacion, transient, reverb, delay por golpe; Start/Length/Reverse reales; monitor del compresor;
  deteccion de tono YIN; vista Notas del piano roll; indicador de tempo del DAW; ventana redimensionable y escala) esta en `HANDOFF.md` seccion 5.

## 7. Que se entrego en esta cuenta
- `M-HAT-fase1.zip`, `M-HAT-fase2.zip`, `M-HAT-fase3.zip`, `M-HAT-fase4.zip` y `M-HAT-proyecto-completo.zip` (= Fase 4 + documentacion de traspaso).
- Maquetas e imagenes (inline, no guardadas como archivo): SAMPLES, MIDI, MIXER/compresor, estilos A y B, vista final neon, 3 vistas (SAMPLES amarilla, MIXER cian, PITCH) y la **vista previa interactiva**.
  Si se quiere recuperar la vista previa interactiva, pedirle a la nueva cuenta que la recree con esta descripcion: 5 pestanas, 10 slots con sonidos de ruido sintetico etiquetados "TEST",
  secuenciador 16 pasos x 4 canales con parametros por golpe, tonalidad manual de 12 notas mayor/menor, mixer de 4 canales con mute/solo y medidores, master con compresor real de Web Audio (barra de GR real).

## 8. Estado actual
- Fases 1 a 4 escritas. **El nucleo MIDI sin JUCE esta probado** (g++, sanitizers; 86 de 87 MIDIs importan y exportan en ida y vuelta; 1 MIDI no tiene notas).
- **Nada de lo que usa JUCE se ha compilado nunca**, ni se ha probado en FL Studio (salida MIDI, tempo, arrastrar y soltar, redimensionado).
- Pendiente: Fase 5 (procesadores por golpe + compresor visual + notas en el piano roll + tono del sample + indicador de tempo + redimensionado), Fase 6 (Mixer/Master),
  Fase 7 (pestanas PITCH/MIXER/MASTER), Fase 8 (presets: DJ MICHEL DARK HATS, DETROIT TRAP HATS, DRILL HATS, FAST ROLLS, STREET HATS, AMERIKANO HATS),
  Fase 9 (exportar WAV 16/24 bit, 44.1/48 kHz, patron y loops a BPM), Fase 10 (probar en FL Studio 26).
- Start, Length, Reverse y Bypass de FX ya se guardan por golpe pero **todavia no actuan sobre el audio**.

## 9. Siguientes pasos recomendados
1. Subir `M-HAT` a un repositorio **privado** de GitHub, mirar Actions y corregir errores de compilacion (pegar el log).
2. Cuando compile: probar en FL Studio (cargar WAV, tocar notas 36 a 45, importar un MIDI, arrastrar al piano roll, comprobar tempo).
3. Implementar la Fase 5 segun `HANDOFF.md`.
4. Pedirle 1 o 2 WAV suyos para probar el sampler con sonidos reales.
5. Preguntarle si prefiere amarillo o cian.


---
# ANEXO A: Especificacion original (texto integro)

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

---
# ANEXO B: Los 87 MIDIs que entrego (HIT_HAT_MID_1.zip)

- @DjMitchel- hit hat MIDI (4kt) - C#m.mid
- Ambient 2.mid
- Ambient.mid
- Angry_HH_Midi @khemics_.mid
- AyKhemicsOnThaTrack_HH_Midi @khemics_.mid
- Basic_HH_Midi @khemics_.mid
- Boring_HH_Midi @khemics_.mid
- Bounce_HH_Midi @khemics_.mid
- Butterfly.mid
- Chad_HH_Midi @khemics_.mid
- Classic.mid
- Cobra_HH_Midi @khemics_.mid
- Cold.mid
- Covenant_HH_Midi @khemics_.mid
- Curiosity_HH_Midi @khemics_.mid
- Def.mid
- Destroy.mid
- Detroid.mid
- Devils_HH_Midi @khemics_.mid
- Ditroip  Hi Hat 1.mid
- Entourage_HH_Midi @khemics_.mid
- Frozen_HH_Midi @khemics_.mid
- Geek.mid
- HIT HAT (C) TRAP 1.mid
- HIT HAT BONDOL 4.mid
- HIT HAT MID TRE.mid
- Hard.mid
- Izaye.mid
- Juggle_HH_Midi @khemics_.mid
- Kush_HH_Midi @khemics_.mid
- Lucky.mid
- MissTheRage.mid
- Mistake_HH_Midi @khemics_.mid
- Murakami_HH_Midi @khemics_.mid
- Polygon_HH_Midi @khemics_.mid
- Quick_HH_Midi @khemics_.mid
- Slowmo.mid
- Spain.mid
- Strawberry.mid
- Summers_HH_Midi @khemics_.mid
- SuperRage.mid
- SuperTrapin.mid
- Switch_HH_Midi @khemics_.mid
- TimeLapse_HH_Midi @khemics_.mid
- Trust_HH_Midi @khemics_.mid
- Water.mid
- hihat 1 - 158 @1loushi.mid
- hihat 10 - 160 @1loushi.mid
- hihat 11 - 163 @1loushi.mid
- hihat 12 - 163 @1loushi.mid
- hihat 13 - 150 (slide c1, c2) @1loushi.mid
- hihat 14 - 155 @1loushi.mid
- hihat 15 - 114 @1loushi.mid
- hihat 16 - 150 (slide b0, b1, b2, b3) @1loushi.mid
- hihat 17 - 162 @1loushi.mid
- hihat 18 - 150 (slide c4, c3, c2, c1) @1loushi.mid
- hihat 19 - 160 @1loushi.mid
- hihat 2 - 156 @1loushi.mid
- hihat 20 - 150 (slide , c3, c2) @1loushi.mid
- hihat 21 - 144 @1loushi.mid
- hihat 22 - 125 @1loushi.mid
- hihat 23 - 153 @1loushi.mid
- hihat 24 - 163 @1loushi.mid
- hihat 25 - 156 @1loushi.mid
- hihat 26 - 126 @1loushi.mid
- hihat 27 - 168 @1loushi.mid
- hihat 28 - 124 @1loushi.mid
- hihat 29 - 156 @1loushi.mid
- hihat 3 - 156 @1loushi.mid
- hihat 30 - 162 @1loushi.mid
- hihat 31 - 156 @1loushi.mid
- hihat 32 - 139 @1loushi.mid
- hihat 33 - 115 @1loushi.mid
- hihat 34 - 145 @1loushi.mid
- hihat 35 - 163 @1loushi.mid
- hihat 36 - 160 @1loushi.mid
- hihat 37 - 160 @1loushi.mid
- hihat 38 - 160 @1loushi.mid
- hihat 39 - 160 @1loushi.mid
- hihat 4 - 160 @1loushi.mid
- hihat 40 - 160 @1loushi.mid
- hihat 5 - 160 @1loushi.mid
- hihat 6 - 160 @1loushi.mid
- hihat 7 - 153 (slide c1, c2) @1loushi.mid
- hihat 8 - 162 (slide c2, d2) @1loushi.mid
- hihat 9 - 140 @1loushi.mid
- hit hat 2090.mid

---
# ANEXO C: Analisis de esos MIDIs

- 87 archivos; 86 contienen notas (9466 notas en total); "HIT HAT BONDOL 4.mid" solo trae controladores (sin notas).
- Resolucion 96 PPQ, compas 4/4, tempos incrustados entre 102 y 168 BPM, casi todos de 8 compases, un solo canal.
- Nota dominante 60 (C5 en FL); el resto son variaciones de pitch (deslizamientos de hi-hat). Solo 10 archivos usan una unica nota.
- Posiciones sobre rejilla de 1/16, con subdivisiones de 1/32, 1/64 y tresillos de 1/32.
- 478 notas con duracion 0 (se les asigna 1/16). Velocities de 4 a 127 (media 92).
