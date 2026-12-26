# REVERB LUNA — by Joseph Tineo
Manual de usuario (versión 1.0.0)

## Cómo obtener el VST3 y el instalador

### Opción A: en la nube con GitHub (no requiere Visual Studio)
1. Crea una cuenta en github.com y un repositorio nuevo.
2. Sube **todo el contenido** de la carpeta ReverbLuna, incluida `.github` (con GitHub Desktop es lo más fácil).
3. Abre la pestaña **Actions** → *Build Reverb Luna* → **Run workflow**.
4. Si termina en verde, descarga `ReverbLuna-Windows-x64`: contiene el instalador `.exe` y el VST3.
5. Si termina en rojo, copia el texto del error y pégalo en el chat para corregirlo.

### Opción B: en tu PC
Instala Visual Studio 2022 (carga de trabajo "Desarrollo para el escritorio con C++"), CMake 3.22+ y Git. En la carpeta del proyecto:

    cmake -B build -G "Visual Studio 17 2022" -A x64
    cmake --build build --config Release
    ctest --test-dir build -C Release --output-on-failure

Para el instalador, abre `installer\ReverbLuna.iss` con Inno Setup 6.3 o superior y pulsa Compile.

## Instalación
Ejecuta el instalador como administrador. También puedes copiar la carpeta `Reverb Luna.vst3` a `C:\Program Files\Common Files\VST3\`.

## REAPER
1. Options → Preferences → Plug-ins → VST → **Re-scan**.
2. En una pista, pulsa **FX** y busca "Reverb Luna".
3. Como envío: crea una pista para la reverb, pon **Mix al 100 %** y envía la voz a esa pista.

## Controles
| Control | Función |
|---|---|
| Mix | Balance seco / reverberado (potencia constante) |
| Pre-Delay | Separación entre la voz y la reverb (0–250 ms) |
| Sync | Pre-delay en ms o en negra, corchea o semicorchea según el tempo |
| Decay | Duración de la cola, 0.1–20 s |
| High Damping | Cuánto antes se apagan los agudos |
| Tone | Oscuro (menos de 50) o brillante (más de 50) |
| Size / Diffusion | Tamaño del espacio / densidad de las reflexiones |
| Early / Tail | Nivel de las primeras reflexiones / de la cola |
| Level | Volumen de la señal reverberada |
| Width / Depth | Amplitud estéreo / independencia entre canales de la cola |
| Mod | Movimiento interno que suaviza la cola |
| Duck | Baja la reverb mientras suena la voz |
| Low Cut / High Cut | Filtros de la reverb (salida) |
| In LoCut / In HiCut | Filtros de lo que entra a la reverb |
| Freeze | Sostiene la cola actual y deja de admitir señal nueva |
| Protect | Limita suavemente los picos de salida por encima de 0.9 |
| ON/OFF | Bypass real: con OFF sale exactamente la señal de entrada |

Doble clic en una perilla devuelve su valor inicial.

## Presets
Elige uno de fábrica en la lista. **Guardar** sobrescribe tu preset actual, **Como...** crea uno nuevo, **Cargar** abre uno guardado y **Reset** restaura los valores iniciales. Se guardan en `%APPDATA%\Joseph Tineo\Reverb Luna\Presets`. El proyecto del DAW conserva los ajustes.

Los presets vocales son puntos de partida: ajusta Mix, Decay y Pre-Delay de oído según la voz y el tempo.

## Lista de pruebas en REAPER
- [ ] Aparece en la lista de efectos y abre su ventana.
- [ ] Se oye reverb y los medidores se mueven.
- [ ] Cada control y cada modo cambia el sonido sin clics.
- [ ] Sync sigue los cambios de tempo.
- [ ] Guardar y cargar presets funciona.
- [ ] Al cerrar y reabrir el proyecto se conservan los ajustes.
- [ ] Funciona en pista mono y estéreo, a 44.1 y 96 kHz.

## Licencia de JUCE
JUCE tiene licencia doble (AGPLv3 o comercial). Antes de vender o distribuir el plugin sin publicar el código, revisa las condiciones en juce.com.
