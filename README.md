# MP3D

**Reproductor de música portátil hecho a mano, inspirado en el iPod Classic.**
Una microSD, unos auriculares y una rueda para moverte por tu música. Sin nube, sin suscripciones, sin distracciones.

![MP3D](docs/mp3D_delantera.jpeg)

---

## Qué es MP3D

MP3D es un reproductor de MP3 completo diseñado desde cero: electrónica, PCB, firmware y una herramienta de PC para preparar la música. La idea es recuperar la experiencia de un reproductor dedicado, con una interfaz de menús rápida y una rueda de navegación, y con un DAC de audio propio en lugar del audio integrado del microcontrolador.

La placa está diseñada en KiCad, fabricada y soldada. Este repositorio contiene **la versión definitiva del proyecto**: el hardware final y un firmware nuevo escrito para él.

## Esta versión

MP3D empezó como un prototipo en protoboard (guardado en la etiqueta [`v0-prototipo`](../../tree/v0-prototipo)). Ese prototipo sirvió para demostrar que la idea funcionaba: leía la SD, reproducía audio y tenía menús. También dejó claro qué había que hacer mejor.

Esta versión parte de dos cambios:

**1. Hardware definitivo.** El circuito pasa de la protoboard a una PCB propia, con el pinout cerrado y verificado contra los Gerbers de producción.

**2. Firmware reescrito desde cero.** No es un parche del prototipo, sino un firmware nuevo, ordenado y pensado para que se sienta como un producto terminado:

| Prototipo | Ahora |
|---|---|
| Pantalla y SD compartían el mismo bus SPI sin coordinarse | Cada una en su propio periférico SPI |
| El audio leía la SD directamente; cualquier retardo se oía | Tarea de audio dedicada, con prioridad alta y búfer |
| Encoder por interrupciones; girar la rueda podía cortar la música | Encoder leído por el contador hardware (PCNT) del ESP32-S3 |
| Cada cambio borraba y redibujaba la pantalla entera | Solo se redibuja lo que cambia, a ritmo constante |
| Todo arrancaba a la vez con el brillo al máximo | Arranque escalonado con fundido suave del logo |
| Algunos menús aparecían sin estar terminados y bloqueaban la interfaz | Solo aparece en pantalla lo que funciona de principio a fin |
| Un único archivo grande | Módulos pequeños (`audio`, `ui`, `input`, `library`, `power`) y un `pins.h` único |

**Lo que se busca:** que la música nunca se corte, que la rueda responda al momento y acelere al girarla rápido, que todas las pantallas se vean y se comporten igual, y que BACK siempre te saque de donde estés.

## Hardware

| Componente | Modelo |
|---|---|
| Microcontrolador | ESP32-S3 N16R8 (16 MB flash, 8 MB PSRAM) |
| Audio | DAC PCM5102A por I2S → jack de 3,5 mm |
| Pantalla | ST7789 2,4" IPS, 320×240 |
| Almacenamiento | microSD (FAT32) |
| Controles | rueda (encoder rotatorio) + ENTER + BACK |
| Energía | batería LiPo + cargador TP4056 (USB-C) |

## Estado

El firmware se desarrolla por fases. Cada una se prueba en el dispositivo real antes de pasar a la siguiente.

- [x] Proyecto base y pinout verificado contra la PCB
- [x] Arranque estable y con logo
- [ ] Rueda y botones
- [x] Reproducción de audio sin cortes
- [x] Menú principal y lista de canciones
- [x] Pantalla de reproducción: play/pausa, siguiente/anterior, volumen, aleatorio y repetir
- [x] Ajustes: brillo y tema, que se recuerdan al apagar (la batería, a falta de soldar el divisor)
- [x] Navegación por artistas y álbumes (etiquetas ID3 o carpetas `/Artista/Álbum/`)

> **Batería:** para ver el nivel hay que soldar el divisor de tensión (R1/R2) de la placa.
> El firmware ya lo tiene preparado. Esto y otros pendientes de hardware, junto con las ideas
> para una PCB v2 (formato fino, Bluetooth), están en [`hardware/PENDIENTES.md`](hardware/PENDIENTES.md).

## Estructura del repositorio

```
firmware/    Firmware (PlatformIO + Arduino). Los pines están en firmware/include/pins.h
hardware/
  kicad/     Esquemático, PCB y Gerbers de producción (Produccion_V1)
  datasheets/
  mecanica/  Modelos 3D de la rueda (encoder THQWGD001C)
  PENDIENTES.md  Lo que falta en la placa actual e ideas para la v2
  PCB_V2.md      Planteamiento de la v2 en formato «stick»
docs/        Mapa de pines, requisitos y fotos del dispositivo
pc-tool/     e-tunes, la herramienta de PC para preparar la SD (sin terminar)
```

## Compilar y grabar

Necesitas [PlatformIO](https://platformio.org/).

```
cd firmware
pio run -t upload
pio device monitor
```

## e-tunes (herramienta de PC)

> ⚠️ **Sin terminar.** e-tunes lleva tiempo parado y todavía hay que revisarlo y rematarlo. Puede que no funcione tal cual, y su formato de archivos puede cambiar cuando se retome. Por ahora el firmware no depende de él.

e-tunes es una aplicación de escritorio en Python (PyQt5) para preparar la tarjeta SD desde el ordenador. A partir de una carpeta de MP3:

- lee los metadatos (título, artista, álbum);
- genera la base de datos de canciones (`SONGS.DAT`) y los índices por álbum y artista;
- extrae las portadas y las convierte al formato de la pantalla (RGB565, 120×120);
- permite crear playlists.

Se retomará cuando el firmware básico esté terminado.

---

*El primer prototipo y su historial siguen disponibles en la etiqueta [`v0-prototipo`](../../tree/v0-prototipo).*
