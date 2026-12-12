# VALPODELICA · CYMATICS — Pad & Atmos Engine v1.0

Un sintetizador (VST3 / AU / Standalone) para diseñar pads, drones y atmósferas psicodélicas
en la línea del space-rock de festival de los 90: supersaws que respiran, filtros resonantes que
giran y burbujean, ecos dub, phaser, reverb con shimmer y runs arpegiados en escalas orientales.

## Concepto

Igual que ZENITH FM, todo el diseño sonoro pesado vive en **8 MOTORES DE ESTILO**. Eliges el estilo,
lo moldeas con 6 macros y le das carácter con 4 perillas + 2 de FX.

| Estilo | Motor | Qué recrea |
|---|---|---|
| **NEBULA** | 7 sierras + tri, LP24, LFO seno lento | pad nebuloso enorme con brillo shimmer |
| **SWIRL** | 5 sierras + pulso PWM, LP24 resonante, LFO triangular | el filtro que gira: barridos burbujeantes |
| **ETHER** | seno + armónicos (+19, +24 st), LP12 | campanas de vidrio, cola infinita |
| **DRONE** | quintas y octavas apiladas, bandpass, LFO de deriva | tanpura cósmica, zumbido ritual |
| **DUB** | acordes cortos, LP24 oscuro, eco 3/16 con feedback alto | stabs dub que se pierden en la niebla |
| **COSMIC** | sierras, LP12 muy resonante, LFO sample & hold | burbujas sci-fi, telemetría marciana |
| **TIDE** | 7 sierras, ensemble + phaser lento | máquina de cuerdas, olas de phaser |
| **VORTEX** | ruido + bandpass errante | viento solar, respiración, whooshes |

## Controles

**CORE (MACROS)**
- **TONE**: brillo; mueve el filtro ±3 octavas alrededor del corte del estilo.
- **SWIRL**: profundidad y velocidad del LFO del filtro (L/R desfasados 90°, el pad gira en estéreo). El mod wheel suma aquí.
- **DRIFT**: apertura del supersaw + deriva analógica lenta e independiente de cada oscilador.
- **BLOOM**: ataque, release y envolvente de filtro de ×0.25 a ×4.
- **SHIMMER**: capa una octava arriba + octavador dentro de la realimentación de la reverb.
- **AIR**: ruido respirado que entra al filtro.

**CHARACTER**: RES (resonancia) · PHASER (6 etapas con feedback) · ENSEMBLE (chorus triple tipo string machine) · WIDTH (paneo de las sierras + M/S)

**FX RACK**: ECHO (ping-pong dub sincronizado al BPM, con saturación y wow de cinta) · SPACE (reverb FDN de 8 líneas modulada)

**ARP · ESCALAS**: UP, DOWN, UP/DOWN, RANDOM sobre las notas tocadas, y **SCALE RUN**: recorre la escala
desde la nota más grave (sube y baja), ideal con GLIDE para glissandos líquidos.
Escalas: Hijaz, Dórico, Lidio, Mixolidio, Penta menor, Bhairav, Hirajoshi, Tonos enteros.
Rate 1/4 … 1/32 (incluye tresillos), 1–4 octavas, sincronizado al DAW.

**MASTER**: VOLUME + limitador suave · GLIDE · **HOLD / DRONE** (las notas quedan sonando; un acorde nuevo reemplaza al anterior) · vúmetro

**Extras**: logo de Valpodelica Music en la cabecera, interfaz en gris oscuro con acentos dorados (el mismo dorado del plato cimático), 24 presets de fábrica (3 por estilo, también como programas del DAW), botón **MUTATE**,
plato cimático reactivo (ver abajo), osciloscopio, barra de ayuda contextual,
12 voces de polifonía, pedal de sustain (CC64), pitch bend ±2 st, ganancia compensada por estilo.

Doble clic en cualquier perilla la devuelve a su valor por defecto.

## Presets de fábrica

| Estilo | Presets |
|---|---|
| NEBULA | Mother Nebula · Stardust · Slow Orbit |
| SWIRL | Acid Spiral · Snake Filter · Valpo Madness (arp SCALE RUN Hijaz) |
| ETHER | Crystal Bells · Liquid Glass (arp UP/DOWN Lidio) · Aurora Australis |
| DRONE | Cosmic Tanpura · Meskaline Nights (arp SCALE RUN Bhairav) · Sacred Hum |
| DUB | Sacred Aura · Submarine Dub (arp UP) · Harbor Fog |
| COSMIC | Alien Trip · Lost Probe · Telemetry (arp RANDOM Penta menor) |
| TIDE | Ensemble Tide · Neon Strings · Phase Wave |
| VORTEX | Solar Wind · Andean Vortex · Forest Breath |

## Plato cimático

El panel visual simula un plato de Chladni: arena que vibra y se junta en las líneas nodales.
Una FFT del audio de salida reparte la energía en 16 bandas (70 Hz – 6 kHz) y cada banda
excita un modo del plato (n, m): los graves dan figuras simples y abiertas, los agudos figuras densas.
La figura final es la suma ponderada de los modos, así que cada acorde, nota del arpegio o
barrido de filtro dibuja un patrón distinto y se transforma en vivo de uno a otro.

- El **volumen** afila y enciende las líneas: en silencio la figura se congela y se apaga.
- Cada estilo tiene su **simetría radial** (5 a 12 pliegues), como el agua sobre un parlante.
- **SWIRL** hace girar el plato.

## Compilar

Necesitas CMake ≥ 3.22 y un compilador C++17 (Visual Studio 2022 en Windows, Xcode en macOS).
JUCE 8.0.4 se descarga solo.

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

El resultado queda en `build/Cymatics_artefacts/Release/` (VST3, AU en Mac, Standalone).
Copia el `.vst3` a:
- Windows: `C:\Program Files\Common Files\VST3\`
- macOS: `~/Library/Audio/Plug-Ins/VST3/` (y el `.component` en `~/Library/Audio/Plug-Ins/Components/`)

**Sin compilar en tu máquina:** sube esta carpeta a un repositorio de GitHub. El workflow
`.github/workflows/build.yml` compila Windows, macOS (universal) y Linux, y deja los
plugins listos en la pestaña *Actions → Artifacts*.

> En macOS los builds sin firmar pueden necesitar `xattr -cr "Valpodelica Cymatics.vst3"`.

**Arnés de prueba** (renderiza los 24 presets a WAV y captura la UI):
```bash
cmake -B build -DCYMATICS_BUILD_TESTS=ON && cmake --build build --config Release
./build/CymaticsRender_artefacts/Release/CymaticsRender ./renders
```

## Estructura

```
Resources/valpodelica_logo.png  logo Valpodelica Music (máscara blanca; la UI lo tiñe de dorado)
Source/Styles.h          8 motores de estilo, escalas, ganancias y 24 presets (edítalos aquí)
Source/Engine.h          DSP: voces supersaw/morph, SVF, LFO, arpegiador, ensemble, phaser, eco, reverb shimmer
Source/PluginProcessor.* parámetros, MIDI, presets, estado
Source/PluginEditor.*    interfaz psicodélica (LookAndFeel, plato cimático, scope)
Tests/RenderTest.cpp     arnés: renderiza los presets a WAV y captura la UI
```

## Ideas de uso

- **El barrido clásico**: estilo SWIRL, SWIRL al 80 %, RES al 70 %, ECHO al 50 %. Mantén un acorde y deja que gire.
- **Runs orientales**: preset *Valpo Madness* o *Meskaline Nights*, toca una sola nota grave; cambia la ESCALA en vivo.
- **Colchón para un tema entero**: NEBULA o TIDE con HOLD activo, BLOOM alto y SHIMMER al gusto.
- Automatiza **SWIRL** y **TONE** en el DAW: son las dos perillas con más "viaje".
