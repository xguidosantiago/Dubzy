# DUBZY — dub chord tools

Dos plugins VST3 / AU que comparten el mismo motor de ritmo y efectos:

| Plugin | Tipo | Dónde va en Ableton |
|---|---|---|
| **DUBZY FX** | Efecto de audio (gate rítmico tipo Tantra) | Después de un instrumento (Operator, Wavetable…) o en cualquier pista de audio |
| **DUBZY SYNTH** | Instrumento (acordes dub) | Como instrumento en una pista MIDI |

![DUBZY FX](docs/dubzy_fx_ui.png)

## Descargar

Plugins listos para usar (se actualizan solos cada vez que se compila):

- **Windows (VST3):** [DUBZY-Windows-VST3.zip](https://github.com/xguidosantiago/Dubzy/releases/latest/download/DUBZY-Windows-VST3.zip)
- **macOS (VST3 + AU):** [DUBZY-macOS-VST3-AU.zip](https://github.com/xguidosantiago/Dubzy/releases/latest/download/DUBZY-macOS-VST3-AU.zip)

O mirá todas las versiones en [Releases](https://github.com/xguidosantiago/Dubzy/releases).

**Instalación en Windows:** descomprimí y copiá las carpetas `DUBZY FX.vst3` y `DUBZY SYNTH.vst3` enteras a `C:\Program Files\Common Files\VST3\`. En Ableton: *Preferences → Plug-ins → Rescan*.

**Instalación en macOS:** los `.vst3` de la carpeta `VST3` van en `~/Library/Audio/Plug-Ins/VST3/` y los `.component` de la carpeta `AU` van en `~/Library/Audio/Plug-Ins/Components/`. Después ejecutá el comando `xattr` de la sección *Compilar → macOS* para que macOS no los bloquee.

## DUBZY FX

Recibe la señal que le llega (por ejemplo un acorde sostenido de Operator) y la **recorta con el patrón rítmico**, sincronizado al tempo. Después la pasa por filtro, distorsión, phaser, delay de cinta y reverb. Las colas del delay y la reverb siguen sonando entre golpe y golpe.

- **SHAPE**: forma de cada golpe. ATTACK, DECAY, DEPTH (cuánto recorta: 100% = silencio total entre golpes, menos = tipo trémolo) e INPUT (ganancia de entrada).
- **OUTPUT**: DUST (siseo de cinta y vinilo, apagado por defecto), DRY/WET (mezcla con la señal original) y VOLUME.

**Modo MIDI en el FX:** el efecto necesita recibir notas. En Ableton, creá una pista MIDI, escribí el ritmo en un clip y en *MIDI To* elegí la pista donde está DUBZY FX y luego "DUBZY FX". En FL Studio, en el plugin elegí un puerto MIDI de entrada y mandale las notas desde un canal *MIDI Out* con el mismo puerto.

**Uso típico:** en una pista MIDI con Operator, escribí acordes largos en el clip y poné DUBZY FX después de Operator. Con el transporte parado sigue funcionando con su propio reloj, al tempo del proyecto.

## DUBZY SYNTH

Escribís **una nota** en el clip MIDI y DUBZY SYNTH arma el acorde y lo toca con el patrón.

- **CHORD**: 13 tipos de acorde (m7, m9, m11, m add9, Dub Stack, fourths, 7sus4, sus2, m6/9, minor, maj7, maj9, fifths) y **THRU** para tocar tus propios acordes. Además INVERSION, OPEN (voicing abierto), OCTAVE, ATTACK y DECAY.
- **OSCILLATORS**: dos osciladores, A y B, cada uno con 8 formas de onda (SAW, SQUARE, PULSE, TRIANGLE, SINE, SUPERSAW, ORGAN, NOISE). Controles:
  - B TUNE: afinación de B, ±24 semitonos.
  - A/B MIX: mezcla entre los dos osciladores.
  - FM B>A: B modula la frecuencia de A. Con dos senos da campanas y timbres metálicos.
  - PULSE W: ancho de pulso de la onda PULSE.
  - DETUNE: desafinación, para dar ancho estéreo.
  - SUB: senoidal una octava abajo, para dar peso.

## Compartido por los dos

- **TRIGGER** (arriba del módulo de ritmo): **PATTERN** usa el patrón interno; **MIDI** hace que cada nota de tu piano roll dispare un golpe que dura lo que dura la nota (para escribir tus propios ritmos en Ableton, FL Studio, etc.); **OFF** (sólo FX) apaga el gate y deja sólo los efectos.
- **RHYTHM**: **64 patrones de fábrica** de 16 pasos y un patrón **USER** que se edita con clics en los pasos (acento → normal → fantasma → silencio). Velocidad de 1/4 a 1/32 con tresillos, swing, gate, acento y probabilidad. Sincroniza con el transporte de Ableton.
- **FILTER**: LOWPASS / BANDPASS / HIGHPASS de 24 dB con resonancia, envolvente por golpe y LFO lento.
- **DISTORTION**: cuatro tipos y controles DRIVE, TONE y MIX.
  - TAPE: saturación suave.
  - TUBE: asimétrica y cálida.
  - FUZZ: recorte duro.
  - CRUSH: reduce bits y sample rate.
- **PHASER**, **DELAY** de cinta sincronizado (con wow/flutter, ping-pong y feedback que puede autooscilar sin romper nada) y **REVERB**.
- **Azar**: cada módulo tiene su botón de azar, que elige valores dentro de rangos musicales. Además están RANDOM (elige un patrón), GENERATE (inventa uno nuevo) y **RANDOMIZE ALL**.
- **Presets**: 17 de fábrica en FX y 21 en SYNTH, que también aparecen en el menú de presets de Ableton. Los tuyos se guardan en `Documentos/DUBZY Presets/FX` y `.../SYNTH`.

## Compilar

### Opción fácil: que lo compile GitHub

1. Creá un repositorio en GitHub y subí el **contenido** de esta carpeta. Verificá que se haya subido `.github/workflows/build.yml`.
2. Abrí **Actions → Build DUBZY → Run workflow**.
3. Cuando termine, descargá los plugins desde **Artifacts**.

### Windows

Necesitás Build Tools for Visual Studio 2022 (con *Desktop development with C++*), CMake y Git.

```
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target DubzyFX_VST3 DubzySynth_VST3
```

Los plugins quedan en:
- `build\DubzyFX_artefacts\Release\VST3\DUBZY FX.vst3`
- `build\DubzySynth_artefacts\Release\VST3\DUBZY SYNTH.vst3`

Copiá **las dos carpetas `.vst3` enteras** a `C:\Program Files\Common Files\VST3\`.

### macOS

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target DubzyFX_VST3 DubzySynth_VST3 DubzyFX_AU DubzySynth_AU -j8
```

Los `.vst3` van en `~/Library/Audio/Plug-Ins/VST3/` y los `.component` en `~/Library/Audio/Plug-Ins/Components/`. Si los bajaste de GitHub, quitales la cuarentena para que macOS no los bloquee:

```
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/DUBZY*.vst3 ~/Library/Audio/Plug-Ins/Components/DUBZY*.component
```

Por último, en Ableton: **Preferences → Plug-ins → Rescan**.

> Si tenías instalada la versión anterior (`DUBZY.vst3`, que era solo instrumento), borrala de la carpeta VST3 para no tener duplicados.

## Pruebas

```
cmake -B build -DDUBZY_BUILD_TESTS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --target DubzyFXTests DubzySynthTests
```

## Estructura

| Archivo | Qué hace |
|---|---|
| `Source/Patterns.h` | Los 64 patrones (`X` acento, `x` normal, `o` fantasma, `.` silencio) |
| `Source/Chords.h` | Tipos de acorde del SYNTH |
| `Source/Presets.h` | Presets de fábrica (FX y SYNTH) |
| `Source/Params.h` | Parámetros de cada variante |
| `Source/DSP.h` | Osciladores, envolvente, filtro, distorsión, phaser, delay, polvo |
| `Source/PluginProcessor.*` | Gate rítmico, secuenciador, sinte, azar, presets |
| `Source/PluginEditor.*`, `Source/DubzyLookAndFeel.*` | Interfaz |

## Licencias

- **JUCE 8**: AGPLv3 o licencia comercial. Para uso personal no hay problema.
- Fuente **Cascadia Code** © Microsoft, SIL Open Font License 1.1.
