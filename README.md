# REGGAETON MELODY PRO — VM Music
Creador: Vaker Flow · *Crea – Edita – Transforma – Produce* · versión 0.1.0

Aplicación independiente y plugin VST3 (instrumento y efecto) hechos en C++ con JUCE 8.

## Cómo obtener el programa en Windows

### Opción A: sin instalar nada (GitHub compila por ti)
1. Crea una cuenta en github.com y un repositorio nuevo.
2. Sube todo el contenido de esta carpeta, **incluida la carpeta oculta `.github`**.
   Lo más fácil es con GitHub Desktop (la subida por la web puede omitir carpetas ocultas).
3. Abre la pestaña **Actions** → *Compilar para Windows* → *Run workflow*.
4. Cuando termine en verde, descarga **ReggaetonMelodyPro-Windows** (trae el instalador, el .exe y los VST3).

### Opción B: en tu PC
1. Instala [Visual Studio 2022 Community](https://visualstudio.microsoft.com/es/vs/community/) marcando **Desarrollo para el escritorio con C++**.
2. Instala [CMake](https://cmake.org/download/) (marca *Add to PATH*) y [Git](https://git-scm.com/download/win).
3. Doble clic en `COMPILAR_WINDOWS.bat`. La primera vez descarga JUCE (necesita internet).
4. Opcional: instala [Inno Setup](https://jrsoftware.org/isdl.php) y compila `installer/ReggaetonMelodyPro.iss`.

## Uso en FL Studio
- Copia las carpetas `.vst3` a `C:\Program Files\Common Files\VST3` (el instalador lo hace solo).
- FL Studio: *Options → Manage plugins → Find installed plugins*.
- **Reggaeton Melody Pro** va en el Channel Rack; **Reggaeton Melody Pro FX** en un insert del mixer.
- Para llevar la melodía a FL: arrastra el botón **ARRASTRAR MIDI**, o usa *Exportar MIDI*.
- Con *Seguir DAW* activado (Ajustes), el clip suena cuando FL reproduce. Desactívalo si solo quieres usar el MIDI.

## Atajos del piano roll
Clic: dibujar · arrastrar: mover · borde derecho: duración · clic derecho: borrar · Shift+clic o Ctrl+arrastrar: seleccionar ·
Ctrl+C / V / A / Z / Y · flechas: transponer · rueda: subir/bajar · Ctrl+rueda: zoom.

## Estado real de cada función
| Función | Estado |
|---|---|
| 16 tipos de melodía, 7 escalas, 4/4 3/4 6/8, variaciones | Funciona (probado). Motor por reglas, no es IA |
| 11 transformaciones y edición MIDI | Funciona |
| 19 efectos con ON/OFF, intensidad, 3 controles, presets y visualización | Procesan audio (probado). Sincronía BPM en los efectos rítmicos y de modulación |
| 24 presets de fábrica y presets propios | Funciona |
| Audio a MIDI monofónico | Bueno con melodías limpias y aisladas |
| Audio a MIDI polifónico | **Aproximado**: acordes simples. En mezclas completas habrá muchos errores |
| BPM, tonalidad, acordes | Estimaciones. Solo mayor/menor y compás 4/4; corrige a mano |
| Melodía principal en una canción completa (con voz y batería) | **No fiable** todavía (requiere separación de fuentes) |
| Proyectos, MIDI, WAV 24 bits | Funciona |
| Instrumentos | Sintetizados, sin muestras reales |

## Lo verificado y lo que falta
Compilado y probado en **Linux**: pruebas de motores y procesador, y `pluginval` nivel 5 en ambos VST3.
**Todavía no se ha compilado ni probado en Windows ni dentro de FL Studio.**

Siguientes etapas sugeridas: ajustar la interfaz a tu imagen de referencia; instrumentos con muestras;
editor de curvas para Sidechain y Time Gate; más presets; separación de fuentes para el analizador.

## Estructura
```
Source/Core   generador, transformaciones, análisis, MIDI
Source/DSP    efectos y sintetizador
Source/UI     interfaz y piano roll
Source/Presets.cpp   biblioteca de presets
tests/        pruebas automáticas
```

## Licencia de JUCE
JUCE se usa bajo AGPLv3 o bajo una licencia comercial de JUCE (hay un nivel gratuito con límite de ingresos).
Si vas a vender o distribuir el programa sin publicar el código, revisa https://juce.com/get-juce antes.
