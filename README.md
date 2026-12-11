# A1T4 – Animación de una tira WS2812B con FreeRTOS en STM32

Práctica **A1T4 – Ambientes de programación usando un RTOS** de la materia *Teoría y Práctica del IoT de Sistemas Embebidos* (Tema 4. Programación de sistemas embebidos).

Programa en C++ para una tarjeta **STM32F103C8T6 "Blue Pill"** con el núcleo Arduino **STM32duino**, el sistema operativo de tiempo real **FreeRTOS** (librería *STM32duino FreeRTOS*) y la librería **FastLED**, que reproduce cinco animaciones en una tira de LEDs direccionables **WS2812B**.

![Arquitectura](docs/img/fig_arquitectura.png)

## Características

- 3 tareas de FreeRTOS con prioridades distintas, una cola, un mutex y un temporizador de software.
- 5 animaciones implementadas como clases de C++ que heredan de una clase abstracta (`Animacion`): Arcoíris, Cometa, Respiración, Chispas y Fuego.
- Cambio de animación con un botón (con antirrebote) o automáticamente cada 8 s.
- Reporte por puerto serie de la animación activa, cuadros por segundo y pila libre de cada tarea.

| Tarea / objeto   | Tipo                  | Prioridad | Periodo | Función |
|------------------|-----------------------|:---------:|:-------:|---------|
| `tareaAnimacion` | Tarea                 | 3 | 20 ms | Dibuja un cuadro y lo envía a la tira (`FastLED.show()`) |
| `tareaBoton`     | Tarea                 | 2 | 10 ms | Lee el botón, filtra rebotes y envía `COMANDO_SIGUIENTE` |
| `tareaMonitor`   | Tarea                 | 1 | 1 s   | Latido del LED PC13 y reporte por `Serial` |
| `timerAuto`      | Timer de software     | 2 (servicio de timers) | 8 s | Avanza la animación si nadie pulsa el botón |
| `colaComandos`   | Cola (4 elementos)    | – | – | Comunica botón/timer → animación |
| `mutexSerial`    | Mutex                 | – | – | Evita que dos tareas escriban a la vez en `Serial` |

## Hardware

| Componente | Conexión |
|-----------|----------|
| Tira WS2812B (30 LEDs) – DIN | PA7, a través de una resistencia de 330 Ω |
| Tira WS2812B – 5V / GND | Fuente externa de 5 V (≥ 2 A), capacitor de 1000 µF entre 5V y GND |
| Botón | PB12 a GND (se usa la resistencia *pull-up* interna) |
| LED integrado | PC13 (activo en bajo) |
| ST-Link V2 | SWDIO, SWCLK, GND, 3.3V |
| Puerto serie (opcional) | PA9 (TX) / PA10 (RX), 115200 baudios |

> Las tierras de la fuente, la Blue Pill y la tira deben estar unidas. Si la Blue Pill se alimenta con la fuente de 5 V, no conecte también el pin 3.3V del ST-Link.

![Conexiones](docs/img/fig_conexiones.png)

## Estructura del proyecto

```
A1T4_FreeRTOS_WS2812B/
├── platformio.ini        Configuración de PlatformIO (placa, framework, librerías)
├── include/
│   ├── config.h          Pines, número de LEDs, tiempos, prioridades y pilas
│   └── animaciones.h     Clase abstracta Animacion y clases derivadas
├── src/
│   ├── main.cpp          setup(), tareas, cola, mutex y timer de FreeRTOS
│   └── animaciones.cpp   Implementación de las animaciones
└── docs/img/             Figuras de la documentación
```

## Compilar y cargar

Requisitos: Visual Studio Code + extensión **PlatformIO IDE**.

1. Abrir la carpeta del proyecto en VS Code (*File → Open Folder*).
2. PlatformIO descarga automáticamente la plataforma `ststm32`, el framework STM32duino y las librerías de `lib_deps`.
3. Compilar: botón ✓ de la barra inferior, o `pio run`.
4. Cargar con el ST-Link: botón → , o `pio run -t upload`.
5. Monitor serie: botón 🔌, o `pio device monitor`.

Resultado de la compilación:

```
RAM:   [=         ]  12.3% (used 2512 bytes from 20480 bytes)
Flash: [=====     ]  46.6% (used 30556 bytes from 65536 bytes)
```

## Nota sobre la versión de FastLED

Las versiones recientes de FastLED (por ejemplo, la 3.10.10) detectan el encabezado `cmsis_os.h` que trae *STM32duino FreeRTOS* e intentan usar su API CMSIS-RTOS v1, lo que produce el error `'osMutexDef_t' has no member named 'mutex'`. Por eso `platformio.ini` fija `fastled/FastLED@3.10.3`.

## Simulación de las animaciones

![Animaciones](docs/img/fig_animaciones.png)

## Autor

Pedro Isaac Pérez Zavala – Instituto Tecnológico de Nuevo León, Ingeniería en Sistemas Computacionales.
