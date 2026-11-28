# MP3D — Firmware del reproductor MP3

## Qué es
MP3D es un reproductor de música portátil hecho por mí (estilo iPod Classic): ESP32-S3 + DAC I2S + pantalla TFT + microSD + encoder. La electrónica está **terminada y soldada**. Este proyecto es **reescribir el firmware desde cero**, de forma ordenada y entendible, conservando el hardware tal y como está.

El firmware anterior se hizo con ayuda de IA cuando tenía poca experiencia: funciona a medias y no lo recuerdo bien. Sirve como **referencia** (sobre todo para pines y para ver qué falló), no como base para copiar.

## Alcance
**Sí:** reproducir MP3 desde la SD con una interfaz de menús fluida y fiable: navegar por canciones/álbumes, play/pausa, siguiente/anterior, volumen, brillo, batería.

**No (de momento):**
- El software de PC para subir música con portadas y metadatos → en pausa hasta que el firmware funcione.
- Portadas en pantalla, ecualizador, modo sleep, etc. → solo después de terminar el MVP.
- Cualquier "función extra" que aparezca en notas, comentarios o docs antiguos: tratarla como **ruido**. Muchas eran inviables. Si dudas, pregúntame antes de implementarla.

## Hardware (no se puede cambiar)
| Componente | Modelo |
|---|---|
| MCU | ESP32-S3 (DevKitC-1, N16R8: 16 MB flash, 8 MB PSRAM OPI) |
| DAC | PCM5102A por I2S → jack 3,5 mm |
| Pantalla | ST7789 2,4" IPS 320×240, SPI, librería TFT_eSPI |
| Almacenamiento | microSD por SPI, FAT32 |
| Entrada | encoder rotatorio (click wheel) + botón ENTER + botón BACK |
| Energía | LiPo + TP4056 (USB-C) |

### Pines (según el repo de GitHub, que está desactualizado)
> ⚠️ **Hay que verificarlos contra el esquemático/PCB de `docs/` antes de escribir código.** Si no coinciden, manda la PCB. Si algo no se puede confirmar, pregúntame. Nunca cambies un pin "porque queda mejor": el ESP32 ya está soldado.

| Función | GPIO |
|---|---|
| SD SCK / MISO / MOSI / CS | 18 / 17 / 13 / 5 |
| I2S BCK / LRCK(WS) / DOUT | 14 / 15 / 16 (`SetPinout(14,15,16)`) |
| Retroiluminación TFT (PWM) | 3 |
| Encoder A / B | 47 / 21 |
| Botón ENTER / BACK | 1 / 2 (activos a nivel bajo, pull-up) |
| TFT (SCK, MOSI, CS, DC, RST) | **desconocidos**: estaban en el `User_Setup.h` de la librería TFT_eSPI, fuera del repo. Hay que sacarlos del esquemático. |
| Lectura de batería (ADC) | **por confirmar** en el esquemático |

Notas:
- La configuración de TFT_eSPI tiene que ir en `platformio.ini` (`-DUSER_SETUP_LOADED` y los `-D` de pines), **no** en la carpeta de la librería, para que quede versionada.
- GPIO 3 es un pin de arranque (*strapping*) en el S3. Hay que comprobar que no da problemas al encender.
- Con PSRAM OPI, los GPIO 35–37 están ocupados. Que no se use ninguno.

## Entorno
- PlatformIO + framework Arduino (`board = esp32-s3-devkitc-1`, `memory_type = qio_opi`, particiones de 16 MB, `ARDUINO_USB_CDC_ON_BOOT=1`).
- Librerías del firmware anterior: TFT_eSPI, ESP8266Audio (MP3 + I2S), ESP32Encoder (declarada, pero no se usaba). Se pueden cambiar si hay una razón clara: explícamela antes.
- Yo pruebo en el hardware real. Tú no puedes, así que cada cambio tiene que venir con **qué probar y qué debería ver** (en pantalla o por el monitor serie a 115200).

## Problemas conocidos del firmware anterior (los que hay que evitar)
1. **El encoder cortaba la música.** Había una ISR en CHANGE sobre los dos pines con debounce hecho a mano. Cada paso mandaba un evento → la UI redibujaba → el audio se quedaba sin datos. Hipótesis que hay que comprobar:
   - La UI y el audio compiten por el SPI o por la SD. `getSongByIndex()` abre la SD desde la tarea de UI mientras el audio está leyendo.
   - TFT y SD pueden estar en el mismo periférico SPI.
   - No había `AudioFileSourceBuffer`, así que cualquier retardo de la SD se oye.
   - Alternativa para el encoder: el periférico PCNT por hardware (ESP32Encoder ya lo usa), sin ISR propia.
2. **Refresco de pantalla incómodo.** `actualizarPantalla()` hace `fillScreen()` en cada cambio de estado y redibuja menús enteros. Solución esperada: redibujar solo lo que cambia o usar sprites (`TFT_eSprite`, hay PSRAM de sobra) y limitar los FPS. Tiene que aplicarse a **todas** las pantallas, no a algunas.
3. **No encendía del todo al arrancar.** Sospecha: todo arrancaba a la vez (retroiluminación al 100 %, SD, DAC, pantalla) → pico de consumo/brownout. Hay que hacer un arranque escalonado: backlight apagado al principio, inicializar periféricos uno a uno con un pequeño retardo, subir el brillo al final y registrar `esp_reset_reason()` por serie para ver si hay brownouts.
4. **Menús a medias que bloqueaban.** Ejemplo concreto: el menú principal salta a `LIST_ALBUMS`, que no tiene manejador → la UI se queda colgada. También existía `LIST_ARTISTS` sin implementar. Regla nueva: **ningún menú sale en pantalla si no funciona entero**. Si algo no está listo, no aparece.

## Arquitectura objetivo (orientativa, propón mejoras)
- **Tarea de audio** con la prioridad más alta, fijada a un núcleo. Es la única que toca la SD mientras suena música, y recibe órdenes por una cola.
- **Tarea de UI** en el otro núcleo: consume eventos y redibuja solo lo necesario, con un límite de FPS.
- **Entrada**: encoder por PCNT y botones con debounce por polling o tiempo, generando eventos en una cola.
- **Máquina de estados** clara: cada estado tiene manejador y función de dibujo, y todo estado tiene una salida (BACK siempre funciona).
- **Biblioteca**: índice en la SD (tipo `SONGS.DAT`) creado al arrancar o bajo demanda, con lecturas sin bloquear el audio.
- Código en módulos pequeños (`audio/`, `ui/`, `input/`, `library/`, `power/`) con un `pins.h` único como fuente de verdad.

## Plan por fases (cada fase se prueba en el hardware antes de pasar a la siguiente)
0. **Reconocimiento**: ordenar la carpeta, confirmar pines, crear el proyecto nuevo vacío que compile.
1. **Arranque estable**: secuencia escalonada, la pantalla enciende siempre y se muestra la causa del reset.
2. **Entrada**: encoder y botones fiables, probados por serie sin UI.
3. **Audio**: reproducir un MP3 fijo sin cortes mientras se gira el encoder sin parar.
4. **UI base**: menú principal y lista de canciones sin parpadeo.
5. **Reproductor**: pantalla de reproducción, play/pausa, siguiente/anterior, volumen y modos normal/aleatorio/repetir.
6. **Ajustes**: brillo PWM, tema y batería.
7. Solo después: álbumes/artistas y luego extras.

## Cómo quiero que trabajes
- Antes de cada fase, explícame en pocas líneas qué vas a hacer y por qué. Quiero **entender** el firmware, no solo tenerlo.
- Cambios pequeños, que compilen (`pio run`), con un commit por paso que funcione.
- El código antiguo va a `legacy/` y no se borra: es la referencia.
- No borres archivos de la carpeta del proyecto. Si sobra algo, propón moverlo.
- Comentarios en español, breves.
- Si algo de los docs contradice este archivo, avísame.
