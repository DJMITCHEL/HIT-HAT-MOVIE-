# Hit Hat Movie

Plugin VST3 (Windows, para FL Studio) de **DJ Mitchel** para crear y mover hi-hats de trap, drill y rap.

- Carga **tu propio hi-hat** (wav, mp3, aiff o flac, de hasta 10 s): arrástralo al recuadro o tócalo.
- **26 patrones** en carpetas: Trap (10), Drill (8) y Rap (8). Cada uno trae sus velocidades, rolls, fantasmas, swing y hats abiertos.
- **Movimiento de paneo** (10 estilos): vaivén, ping-pong, zigzag, humano, roll que se abre, etc.
- **Tono**: sube o baja el hi-hat hasta 12 semitonos, y **Caída en rolls** hace que los rolls cambien de tono.
- **Visualizador en vivo**: cada golpe muestra su volumen en el canal izquierdo y derecho, más una curva con el tono.
- **Arrastra el patrón como MIDI** al piano roll de FL Studio (todas las notas en C5).

## Compilar con GitHub (lo más fácil)

1. Crea un repositorio en GitHub y sube todo el contenido de esta carpeta.
2. Entra a la pestaña **Actions**. El flujo **Build VST3** se ejecuta solo con cada push.
3. Cuando termine (unos 10–15 minutos la primera vez), abre la ejecución y descarga el artefacto **HitHatMovie-VST3-Windows**.
4. Descomprime y copia la carpeta `Hit Hat Movie.vst3` en `C:\Program Files\Common Files\VST3`.
5. En FL Studio: **Options > Manage plugins > Find installed plugins**.

## Compilar en tu PC

Necesitas Visual Studio 2022 (con "Desarrollo para el escritorio con C++") y CMake.

```
cmake -S . -B build
cmake --build build --config Release
```

El plugin queda en `build/HitHatMovie_artefacts/Release/VST3/`.

## Cómo usarlo en FL Studio

El plugin es un **instrumento** (generador): suena solo, sin MIDI de entrada.

1. Añádelo al Channel Rack y carga tu hi-hat.
2. Elige carpeta, patrón y movimiento.
3. Dale a play en el transporte de FL: el plugin sigue el tempo y la posición del proyecto.
   Con el transporte parado, el visualizador se mueve solo como vista previa, pero no suena.
4. Para editar el patrón, arrastra el botón **Arrastra el patrón (MIDI)** al piano roll de un canal con tu hi-hat. También puedes tocarlo para guardar el `.mid` en `Documentos/HitHatMovie`.

## Estructura

```
CMakeLists.txt            Proyecto y descarga de JUCE
Source/Patterns.*         Los 26 patrones y los 10 movimientos de paneo
Source/PluginProcessor.*  Audio: reproduce el sample, tono, paneo, exporta MIDI
Source/PluginEditor.*     Interfaz: búho, carpetas, visualizador, botón MIDI
.github/workflows/        Compilación automática en Windows
```

## Notas

- Este código no se compiló antes de entregarlo (no había JUCE disponible), así que puede salir algún error de compilación. Si pasa, copia el error de la pestaña Actions y se corrige.
- Los patrones están hechos con convenciones comunes de cada género, no copiados de canciones concretas. Los paneos son sugerencias para ajustar de oído.
- La tipografía del título usa Impact (viene con Windows). Si quieres una fuente tipo graffiti, hay que incluirla en el proyecto.
- JUCE se distribuye bajo licencia AGPLv3 o licencia comercial. Si vas a vender o repartir el plugin sin publicar el código, revisa las condiciones en juce.com/juce-8-licence.
- Ideas para después: función para analizar tus propios audios y extraer patrones de hi-hat, más carpetas, y Mac.
