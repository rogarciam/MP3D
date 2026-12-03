# Hardware: pendientes e ideas

## 1. Pendiente en la placa actual (PCB v1)

| Qué | Para qué | Después, en el firmware |
|---|---|---|
| **Soldar R1 y R2 (100 kΩ / 100 kΩ)**, el divisor de tensión de la batería | Medir el nivel de batería por el GPIO7 | Poner `HAS_BAT_DIVIDER` a `1` en `firmware/include/pins.h` y comprobar con un multímetro que la tensión del registro (`Bateria: ... mV`) coincide con la de la batería. El icono de la cabecera aparece solo. |
| Soldar el pulsador **OPTIONS** (GPIO6, pulsador del encoder) | Un tercer botón | Añadirlo en `input/input.cpp` |
| **Cambiar el encoder** (la rueda de ratón actual resbala y apenas cuenta hacia atrás) | Rueda fiable en los dos sentidos | Ajustar `CUENTAS_POR_CLIC` en `input/input.cpp` |
| **Arreglar la alimentación con batería**: el 3V3 cae por debajo de 3,0 V y el DAC no suena | Que suene sin cable | Nada |

Opciones para la alimentación (elegir una):
1. Cambiar el regulador del DevKit (AMS1117) por uno de baja caída (~0,3 V). Comprobar antes que el nuevo tiene la misma disposición de patas.
2. Conversor buck-boost a 3,3 V alimentando el pin 3V3 (hay que evitar que choque con el regulador del DevKit cuando está el USB).
3. Elevador a 5 V (tipo MT3608) entre la batería y el pin 5V0. Ojo: algunos meten ruido audible.

> ⚠️ **Nunca** encender el interruptor con el USB conectado: en la v1 los 5 V del USB van directos a la batería sin pasar por el cargador.

## 2. Ideas para una PCB v2

> El planteamiento detallado (formato «stick», rueda, riesgos, pasos y coste) está en [`PCB_V2.md`](PCB_V2.md).

### Formato fino: el aparato del tamaño de la pantalla
Que el contorno lo marquen la pantalla y la zona de la rueda y los botones, como un iPod.
Para eso la placa deja de llevar módulos enchufados y monta los componentes directamente:

| Ahora (v1) | En la v2 |
|---|---|
| DevKit ESP32-S3 entero (con su USB, regulador y pines) | Módulo **ESP32-S3-WROOM-1 N16R8** soldado directamente (18 × 25 mm) |
| Módulo DAC PCM5102A | Chip **PCM5102A** en la placa, con su jack |
| Módulo lector microSD | Zócalo **microSD SMD** |
| Módulo TP4056 + interruptor que mete 5 V en la batería | Cargador con **gestión de alimentación** (power path): carga y alimenta a la vez sin dañar la batería = el «modo docking» de la lista de ideas, con pin de **CHRG** para mostrar «cargando» |
| Regulador AMS1117 del DevKit | **LDO de baja caída y bajo ruido** (ver por qué en `PCB_V2.md`; un buck-boost sería la alternativa) |
| 3 celdas 20650 (20 mm de grosor) | **Batería LiPo plana** (tipo «pouch», 5–8 mm). Es lo que más marca el grosor final |

Notas:
- El firmware casi no cambia: todos los pines están en `pins.h`. Si se mantienen los mismos GPIO, basta con recompilar.
- Muchos componentes serían SMD pequeños: o soldadura fina, o pedir la placa montada (JLCPCB/PCBWay).
- Conviene hacerla cuando el firmware del MVP esté terminado, para meter de una vez todo lo aprendido.

### Bluetooth
**Limitación importante:** el ESP32-S3 solo tiene **Bluetooth LE**, no el Bluetooth «clásico».
Los auriculares Bluetooth normales usan el clásico (perfil A2DP), así que **el S3 no puede enviarles audio por sí solo**.

| Opción | Cómo | Consumo aproximado | Valoración |
|---|---|---|---|
| **A. Módulo emisor Bluetooth aparte** | Un módulo transmisor A2DP (p. ej. de los basados en chips BK3266/KCX) que recibe el audio del DAC o por I2S y lo envía a los auriculares. El ESP32 lo enciende/apaga y lo controla. | ~20–40 mA mientras emite (y 0 si se le corta la alimentación) | **La más viable.** Cabe en una v2 con un transistor para apagarlo del todo cuando no se use. |
| B. Cambiar a un ESP32 «clásico» | El ESP32 original sí tiene Bluetooth clásico con A2DP | Alto mientras emite (del orden de 100 mA) | Menos RAM y sin la PSRAM octal: habría que rehacer parte del firmware. No compensa. |
| C. Bluetooth LE Audio (LC3) | El estándar nuevo de audio sobre BLE | — | Pocos auriculares lo soportan y no hay soporte práctico en el S3. Descartable por ahora. |

Lo que **sí** puede hacer el BLE del S3 sin hardware extra, con poco consumo (unos mA):
mando a distancia desde el móvil, ver qué suena, o ajustes. **No** sirve para pasar música: es demasiado lento.
Para eso está la idea del dock WiFi.

Sobre el consumo: con un emisor que se **corta de alimentación** cuando no se usa, el Bluetooth solo gasta mientras se escucha por él.
El menú tendría «Bluetooth: Sí/No» y la lista de dispositivos para conectar.

_Las cifras de consumo son orientativas; hay que confirmarlas con la hoja de datos del módulo concreto que se elija._
