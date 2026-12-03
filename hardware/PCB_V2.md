# MP3D v2: formato «stick»

Planteamiento para rehacer la placa con los mismos componentes de fondo
(ESP32-S3, PCM5102A, ST7789 2,4", microSD, LiPo), pero con forma de barra:
**pantalla en vertical arriba, rueda y botones debajo, y el ancho justo de la pantalla.**

Estado: **borrador para decidir.** Nada de esto está pedido ni comprado.

---

## 1. Tamaño al que se puede aspirar

| Pieza | Medida | De dónde sale |
|---|---|---|
| Pantalla 2,4" **sin el módulo azul** (panel con su cable plano) | ~43 × 60 × 2,4 mm | Panel típico de 2,4" 240×320. Confirmar con el panel concreto. El módulo actual mide 47 × 71 mm |
| Zona de la rueda | ~40–45 mm de alto | Una rueda de ~36 mm de diámetro más un margen |
| Paredes de la carcasa | ~2,5 mm por lado | Impresión FDM |

**Resultado aproximado: unos 48–50 mm de ancho × 115–120 mm de alto × 12–14 mm de grueso.**
Como referencia, el iPod Classic medía 62 × 104 × 10,5–14 mm.

Del grosor, lo que más pesa es la batería (unos 5 mm). Después vienen la PCB (1 mm), el módulo ESP32 (3,2 mm) y la pantalla (2,4 mm).
Hoy, las tres celdas 20650 ocupan 20 mm ellas solas.

---

## 2. Qué cambia respecto a la v1

| Bloque | v1 (ahora) | v2 propuesta | Por qué |
|---|---|---|---|
| Microcontrolador | DevKit entero | **ESP32-S3-WROOM-1 N16R8** soldado (18 × 25 mm) | Mismo chip y misma memoria: el firmware sirve tal cual |
| USB | El del DevKit | **USB-C directo al USB nativo del S3** (GPIO19/20) | Grabar y monitor serie sin adaptador. Y, sobre todo, deja la puerta abierta a que el aparato **aparezca como un pendrive** para copiar música sin sacar la SD. Esto hay que cablearlo en la placa: luego no se puede añadir |
| Carga | TP4056 + interruptor que mete 5 V en la batería | **Cargador con power path** y pin de «cargando» a un GPIO | Carga y funciona a la vez sin estropear la batería (el «modo docking»), y el aparato puede mostrar que está cargando |
| 3,3 V | AMS1117 del DevKit (el 3V3 cae y el DAC deja de sonar) | **LDO de baja caída y bajo ruido** | Simple y sin ruido para el audio. Aprovecha la batería hasta ~3,5 V (~90 %). Un buck-boost aprovecharía el último 10 %, pero mete conmutación cerca del DAC. *Esto corrige lo que puse en PENDIENTES.md: ahí proponía buck-boost.* |
| Batería | 3 × 20650 (20 mm de grosor) | **LiPo plana**, unos 40 × 60 × 5 mm, ~1200 mAh | Es lo que hace el aparato fino. Con unos 150 mA de consumo reproduciendo, salen unas **8 h** (aproximado, hay que medirlo) |
| Medida de batería | Divisor sin soldar | Divisor montado de fábrica | — |
| DAC | Módulo morado | **Chip PCM5102A** en la placa, con su jack | Menos espacio. Se puede usar un jack con contacto de detección para **pausar al desenchufar los cascos**, como el iPod |
| microSD | Módulo | Zócalo SMD con expulsión por muelle | — |
| Pantalla | Módulo de 47 × 71 mm en horizontal | **Panel desnudo** con conector para el cable plano, **en vertical** | Gana 4 mm de ancho y 11 mm de alto. El vertical es lo natural en una barra y deja sitio a la portada |
| Rueda | Rueda de ratón (resbala, apenas cuenta hacia atrás) | Ver la sección 3 | Es lo que define el aparato y lo que peor ha ido |
| Encendido | Interruptor que mete 5 V en la batería | Interruptor **después** del cargador | Apagado no gasta nada y sigue cargando |

### Lo que conviene decidir ahora, aunque se use más tarde
- **Bluetooth:** el S3 no puede mandar audio a cascos (ver PENDIENTES.md). Si se quiere algún día, dejar en la v2 el **hueco y las pistas** para un módulo emisor, con un transistor para cortarle la corriente. Si no, se puede quitar del todo.
- **Carcasa de metal:** bloquea la antena del ESP32. Si se quiere WiFi o BLE (dock, mando desde el móvil), la carcasa tiene que ser de plástico, al menos junto a la antena, o usar el **WROOM-1U con antena externa**.
- **Antena:** el WROOM-1 tiene que ir en un borde de la placa, sin cobre debajo.

---

## 3. La rueda: la decisión más importante

| Opción | Cómo | A favor | En contra |
|---|---|---|---|
| **A. Rueda táctil dibujada en la propia PCB** | Un anillo de 6–8 zonas de cobre que lee el **sensor táctil del ESP32-S3**, con 4–5 pulsadores debajo para el «clic» (menú, play, anterior, siguiente, centro) | Es la experiencia iPod de verdad. Sin piezas móviles y casi gratis | Hay que afinar la sensibilidad en el firmware. Hay que ensayarla antes en una placa de prueba |
| B. Encoder mecánico plano | Encoder con muescas tipo anillo o EC11 plano | Fiable y conocido | Cuesta encontrarlo con un tamaño y un tacto que queden bien. Más grueso |
| C. Rueda lateral (pulgar) | Rueda en el canto, estilo Walkman | Muy compacta en una barra | Menos «iPod» |

**Propuesta:** la A, con la B como plan de reserva.
Antes de la placa definitiva, encargar una **placa de prueba pequeña solo con la rueda**, conectarla a la v1 actual y comprobar que va fina.
Una placa de prueba cuesta poco (unos euros por 5 unidades más el envío). Es mucho más barato que equivocarse en la placa final.

---

## 4. Riesgos y cómo quitarlos antes de pedir la placa

| Riesgo | Cómo se comprueba antes |
|---|---|
| El cable plano del panel desnudo tiene un orden de pines distinto según el fabricante | Comprar **el panel concreto primero**, con su hoja de datos, y diseñar el conector a partir de ella |
| La retroiluminación del panel desnudo necesita su propio circuito (LEDs a ~3,1 V; con 3,3 V va muy justo) | Alimentarla desde la batería con un transistor y una resistencia o una fuente de corriente. Comprobarlo con el panel en la mesa |
| Ruido en el audio | Seguir la disposición recomendada en la hoja de datos del PCM5102A. Plano de masa continuo (mejor una placa de 4 capas) y filtro en su alimentación |
| La rueda táctil no responde bien | La placa de prueba de la sección 3 |
| Errores de huella (pines al revés, tamaños) | Revisar cada huella contra su hoja de datos y la vista 3D de KiCad, e imprimir la placa a escala 1:1 en papel y posar las piezas encima |

---

## 5. El firmware

Casi todo se aprovecha. Lo que cambia:
- **Pines:** un `pins.h` por placa y dos entornos en `platformio.ini` (`v1` y `v2`). El mismo código compila para las dos.
- **Pantalla en vertical (240 × 320):** reorganizar las pantallas. Las listas caben con más filas (unas 11 en vez de 8) y la de reproducción tiene sitio para la portada. Calculo una o dos sesiones como las nuestras.
- **Rueda táctil:** un controlador nuevo en `input/`. Es lo que más trabajo lleva, por el afinado.
- Lo nuevo que permite el hardware (cargando, pausar al quitar los cascos, modo pendrive) va como extras, uno a uno.

---

## 6. Pasos, cada uno con su «hecho cuando…»

| # | Paso | Hecho cuando… |
|---|---|---|
| 0 | Decidir: rueda, Bluetooth sí/no, tipo de carcasa, tamaño de batería | Las cuatro decisiones están apuntadas aquí |
| 1 | Comprar y probar lo dudoso en la mesa: panel desnudo con su conector, LiPo plana, un módulo de cargador con power path, placa de prueba de la rueda | Todo funciona conectado a la v1 actual |
| 2 | **Carcasa primero (Onshape):** el contorno, la posición de la pantalla, la rueda, el jack, el USB y la SD | Hay un modelo 3D con las medidas; la PCB se adapta a él y no al revés |
| 3 | Esquemático en KiCad | Revisado juntos bloque a bloque y con ERC limpio |
| 4 | Diseño de la PCB | DRC limpio, huellas revisadas, impresión 1:1 comprobada con las piezas reales |
| 5 | Pedido (JLCPCB/PCBWay, con montaje de los componentes pequeños) | — |
| 6 | Puesta en marcha **por bloques**: alimentación → USB → ESP32 → pantalla → SD → audio → rueda → carga | Cada bloque funciona antes de soldar o probar el siguiente |
| 7 | Firmware: entorno `v2`, pantalla vertical, rueda nueva | El aparato hace todo lo que hace la v1 |

**Plazos y coste (orientativos):**
- Tiempo: con dedicación parcial, de 1 a 2 meses. Los envíos de piezas y placas suman 3–5 semanas de espera, que se pueden aprovechar para otras cosas (por ejemplo, e-tunes).
- Coste: placas de prueba, 5 placas montadas, panel, batería y piezas sueltas suman unos 100–200 €. Depende mucho de cuántos componentes monte la fábrica.
