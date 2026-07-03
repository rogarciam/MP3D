# MP3D 🎵

> **Un reproductor de música portátil DIY y de código abierto.**

![Demo plaback gif uso](assets/demo_playback.gif)

## ¿Qué es esto?

**MP3D** es un proyecto personal enfocado en diseñar y construir un reproductor de música portátil de alta fidelidad (Hi-Fi) desde cero. 

Inspirado en la estética minimalista y ergonómica del iPod Classic, MP3D utiliza un **ESP32-S3** como cerebro y un DAC I2S dedicado para ofrecer un audio limpio y sin estática. No hay nube, no hay suscripciones, no hay distracciones. Solo una tarjeta MicroSD, auriculares y música. Este repositorio sirve como bitácora y archivo central del hardware, software y diseño mecánico del proyecto.

## 🎯 Objetivos del Proyecto

- **Audio de Alta Calidad:** DAC PCM5102A para escuchar la música exactamente como fue concebida, mitigando ruidos parásitos.
- **Diseño Transparente (Clear Case):** Un chasis impreso en 3D/resina diseñado para exhibir los componentes electrónicos internos.
- **Navegación Táctil:** Uso de una *Click Wheel* física y controles de estado sólido.
- **Autonomía:** Batería recargable con gestión de carga inteligente (USB-C) orientada a ofrecer 15-20 horas de reproducción.
- **Desarrollo Integral:** Creación del firmware (PlatformIO / C++ / LVGL), diseño de la PCB (KiCad) y modelado 3D del chasis.

## 🚧 Estado del Proyecto: En Desarrollo (Prototipo)

El proyecto se encuentra en **fase de prototipado en protoboard** y desarrollo temprano de software. 

**Características funcionales actuales:**
- ✅ Lectura de sistema de archivos FAT32 desde MicroSD.
- ✅ Extracción de nombres de álbumes y listas de canciones.
- ✅ Reproducción de pistas de audio hacia el DAC vía I2S.
- ✅ Interfaz gráfica básica con sistema de menús.
- ✅ *Click wheel* funcional para navegación.
- ✅ Configuración de temas visuales (UI) y simulación de brillo por software.

**Próximos retos técnicos:**
- 🛠️ Diseño y enrutado de la placa de circuito impreso (PCB) en KiCad.
- 🛠️ Control por hardware (PWM) de la retroiluminación de la pantalla.
- 🛠️ Circuito de lectura analógica para medir el porcentaje real de la batería.

## ⚙️ Arquitectura de Hardware (Core)

| Componente | Función |
| :--- | :--- |
| **ESP32-S3** | Microcontrolador principal (Gestión de UI, I2S y SPI). |
| **PCM5102A** | DAC I2S de 32-bit para salida Jack 3.5mm. |
| **ST7789 (2.4" IPS)** | Pantalla para la interfaz gráfica. |
| **Lector MicroSD SPI** | Almacenamiento masivo para bibliotecas de música. |
| **Click Wheel / Encoder** | Navegación vertical y selección. |
| **TP4056 + LiPo** | Gestión de batería y recarga vía USB. |

## 🗺️ Hoja de Ruta (Roadmap)

- [x] **Fase 1 (MVP Protoboard):** Conexión de ESP32, Pantalla, SD, y DAC. Validación de reproducción y UI.
- [ ] **Fase 2 (Esquemáticos KiCad):** Migración del esquema a un diagrama eléctrico profesional para resolver ruidos parásitos.
- [ ] **Fase 3 (PCB y Hardware Integrado):** Primeras placas base fabricadas y soldadas.
- [ ] **Fase 4 (Diseño Mecánico):** Modelado 3D del chasis y botones.
- [ ] **Fase 5 (Refinamiento de Software):** Carga de carátulas (Album Art), ecualizador integrado y modo "Sleep" de ultrabajo consumo.

## 📄 Licencia

Este proyecto está distribuido bajo la licencia **Apache License 2.0**. Consulta el archivo `LICENSE` para más detalles.