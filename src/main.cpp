/**
 * @file    main.cpp
 * @brief   Animacion de una tira WS2812B con FreeRTOS en una STM32 Blue Pill.
 *
 * Practica A1T4 - Ambientes de programacion usando un RTOS
 * Materia: Teoria y Practica del IoT de Sistemas Embebidos
 * Autor:   Pedro Isaac Perez Zavala
 *
 * Arquitectura (FreeRTOS):
 *
 *   +-------------+   COMANDO_SIGUIENTE   +-----------------+   FastLED.show()
 *   | tareaBoton  | --------------------> |                 | ----------------> Tira WS2812B
 *   |  (prio 2)   |                       |  colaComandos   |
 *   +-------------+                       |  (xQueue, 4)    |
 *   +-------------+   COMANDO_SIGUIENTE   |                 |    +----------------+
 *   | timerAuto   | --------------------> |                 | -> | tareaAnimacion |
 *   | (8 s)       |                       +-----------------+    |   (prio 3)     |
 *   +-------------+                                              +----------------+
 *   +-------------+
 *   |tareaMonitor | -- Serial (protegido con mutexSerial) --> PC
 *   |  (prio 1)   | -- latido del LED PC13
 *   +-------------+
 *
 * - tareaAnimacion: cada 20 ms dibuja un cuadro y lo envia a la tira.
 *   Es la unica tarea que toca el arreglo leds[], por lo que no necesita
 *   candado; recibe los cambios de animacion por la cola.
 * - tareaBoton: muestrea el boton con antirrebote y pide la siguiente
 *   animacion. Tambien reinicia el temporizador de cambio automatico.
 * - timerAuto: temporizador de software de FreeRTOS; si nadie pulsa el
 *   boton en 8 s, avanza la animacion (modo demostracion).
 * - tareaMonitor: cada segundo parpadea el LED de la placa e imprime el
 *   estado (animacion, cuadros por segundo y pila libre de cada tarea).
 * - mutexSerial: el puerto serie lo usan dos tareas; el mutex evita que
 *   sus mensajes se mezclen.
 */
#include <Arduino.h>
#include <STM32FreeRTOS.h>
#include <FastLED.h>

#include "config.h"
#include "animaciones.h"

/* ------------------------------------------------------------------ */
/* Datos globales                                                      */
/* ------------------------------------------------------------------ */
static CRGB leds[NUM_LEDS];                /* bufer de color de la tira */

/* Instancias de las animaciones y tabla polimorfica para recorrerlas. */
static ArcoIris    animArcoIris;
static Cometa      animCometa;
static Respiracion animRespiracion;
static Chispas     animChispas;
static Fuego       animFuego;

static Animacion *const ANIMACIONES[] = {
    &animArcoIris, &animCometa, &animRespiracion, &animChispas, &animFuego
};
static constexpr uint8_t NUM_ANIMACIONES =
    sizeof(ANIMACIONES) / sizeof(ANIMACIONES[0]);

/* Comandos que viajan por la cola hacia la tarea de animacion. */
enum Comando : uint8_t {
    COMANDO_SIGUIENTE = 0,      /* pasar a la siguiente animacion */
};

/* Objetos de FreeRTOS */
static QueueHandle_t     colaComandos  = nullptr;
static SemaphoreHandle_t mutexSerial   = nullptr;
static TimerHandle_t     timerAuto     = nullptr;
static TaskHandle_t      hAnimacion    = nullptr;
static TaskHandle_t      hBoton        = nullptr;
static TaskHandle_t      hMonitor      = nullptr;

/* Estado publicado por la tarea de animacion para el monitor.
   Son variables de 8 y 32 bits: en Cortex-M3 su lectura/escritura es
   atomica, y solo una tarea las escribe. */
static volatile uint8_t  indiceActual = 0;
static volatile uint32_t cuadrosContados = 0;

/* ------------------------------------------------------------------ */
/* Utilidades                                                          */
/* ------------------------------------------------------------------ */

/** Imprime una linea en el puerto serie de forma segura entre tareas. */
static void imprimir(const char *texto)
{
    if (xSemaphoreTake(mutexSerial, pdMS_TO_TICKS(50)) == pdTRUE) {
        Serial.println(texto);
        xSemaphoreGive(mutexSerial);
    }
}

/** Se ejecuta si falla la creacion de un objeto del RTOS: parpadeo rapido. */
static void errorFatal()
{
    pinMode(PIN_LED_PLACA, OUTPUT);
    for (;;) {
        digitalWrite(PIN_LED_PLACA, !digitalRead(PIN_LED_PLACA));
        for (volatile uint32_t i = 0; i < 300000UL; i++) { }
    }
}

/* ------------------------------------------------------------------ */
/* Temporizador de software                                            */
/* ------------------------------------------------------------------ */

/** Callback del timer: se ejecuta en la tarea de servicio de timers. */
static void alVencerTimerAuto(TimerHandle_t)
{
    Comando cmd = COMANDO_SIGUIENTE;
    xQueueSend(colaComandos, &cmd, 0);   /* nunca bloquear en un callback */
}

/* ------------------------------------------------------------------ */
/* Tareas                                                              */
/* ------------------------------------------------------------------ */

/**
 * Tarea de mayor prioridad: genera la animacion a 50 cuadros/s.
 * vTaskDelayUntil() mantiene un periodo fijo aunque el calculo de cada
 * cuadro tarde distinto, lo que da una animacion fluida y determinista.
 */
static void tareaAnimacion(void *)
{
    uint8_t indice = 0;
    ANIMACIONES[indice]->iniciar(leds, NUM_LEDS);

    TickType_t ultimoDespertar = xTaskGetTickCount();

    for (;;) {
        /* 1. Revisar si hay un comando pendiente (sin esperar). */
        Comando cmd;
        if (xQueueReceive(colaComandos, &cmd, 0) == pdTRUE &&
            cmd == COMANDO_SIGUIENTE) {
            indice = (indice + 1) % NUM_ANIMACIONES;
            ANIMACIONES[indice]->iniciar(leds, NUM_LEDS);
            indiceActual = indice;
        }

        /* 2. Dibujar el cuadro y enviarlo a la tira. */
        ANIMACIONES[indice]->paso(leds, NUM_LEDS);
        FastLED.show();
        cuadrosContados = cuadrosContados + 1;

        /* 3. Dormir hasta el siguiente periodo: el CPU queda libre. */
        vTaskDelayUntil(&ultimoDespertar, pdMS_TO_TICKS(PERIODO_CUADRO_MS));
    }
}

/**
 * Lee el boton cada 10 ms. Una pulsacion se acepta cuando el pin se
 * mantiene en bajo durante ANTIRREBOTE_MS (filtro de rebotes mecanicos).
 */
static void tareaBoton(void *)
{
    const uint8_t muestrasNecesarias = ANTIRREBOTE_MS / PERIODO_BOTON_MS;
    uint8_t contador = 0;
    bool presionado = false;

    for (;;) {
        bool nivelBajo = (digitalRead(PIN_BOTON) == LOW);

        if (nivelBajo) {
            if (contador < muestrasNecesarias) {
                contador++;
            } else if (!presionado) {
                presionado = true;                     /* flanco valido */
                Comando cmd = COMANDO_SIGUIENTE;
                xQueueSend(colaComandos, &cmd, pdMS_TO_TICKS(10));
                xTimerReset(timerAuto, 0);             /* reinicia demo */
                imprimir("[Boton] Siguiente animacion");
            }
        } else {
            contador = 0;
            presionado = false;
        }

        vTaskDelay(pdMS_TO_TICKS(PERIODO_BOTON_MS));
    }
}

/**
 * Tarea de menor prioridad: latido del LED de la placa y reporte por el
 * puerto serie. Si esta tarea se ejecuta, significa que las de mayor
 * prioridad estan cediendo el CPU correctamente.
 */
static void tareaMonitor(void *)
{
    char linea[112];
    uint32_t cuadrosPrevios = 0;
    TickType_t ultimoDespertar = xTaskGetTickCount();

    for (;;) {
        digitalWrite(PIN_LED_PLACA, !digitalRead(PIN_LED_PLACA));

        uint32_t cuadros = cuadrosContados;
        uint32_t fps = cuadros - cuadrosPrevios;
        cuadrosPrevios = cuadros;

        snprintf(linea, sizeof(linea),
                 "[Monitor] t=%lus anim=%s fps=%lu | pila libre: anim=%lu boton=%lu mon=%lu",
                 (unsigned long)(xTaskGetTickCount() / configTICK_RATE_HZ),
                 ANIMACIONES[indiceActual]->nombre(),
                 (unsigned long)fps,
                 (unsigned long)uxTaskGetStackHighWaterMark(hAnimacion),
                 (unsigned long)uxTaskGetStackHighWaterMark(hBoton),
                 (unsigned long)uxTaskGetStackHighWaterMark(nullptr));
        imprimir(linea);

        vTaskDelayUntil(&ultimoDespertar, pdMS_TO_TICKS(PERIODO_MONITOR_MS));
    }
}

/* ------------------------------------------------------------------ */
/* Arduino                                                             */
/* ------------------------------------------------------------------ */

void setup()
{
    Serial.begin(115200);
    pinMode(PIN_LED_PLACA, OUTPUT);
    pinMode(PIN_BOTON, INPUT_PULLUP);

    /* Configuracion de FastLED */
    FastLED.addLeds<TIPO_LED, PIN_TIRA_LED, ORDEN_COLOR>(leds, NUM_LEDS)
           .setCorrection(TypicalLEDStrip);
    FastLED.setBrightness(BRILLO_MAXIMO);
    FastLED.setMaxPowerInVoltsAndMilliamps(5, LIMITE_MA);
    FastLED.clear(true);
    random16_add_entropy(analogRead(PA0));

    /* Objetos de comunicacion y sincronizacion */
    colaComandos = xQueueCreate(4, sizeof(Comando));
    mutexSerial  = xSemaphoreCreateMutex();
    timerAuto    = xTimerCreate("auto", pdMS_TO_TICKS(PERIODO_AUTO_MS),
                                pdTRUE, nullptr, alVencerTimerAuto);
    if (colaComandos == nullptr || mutexSerial == nullptr || timerAuto == nullptr) {
        errorFatal();
    }

    /* Creacion de tareas */
    bool ok =
        xTaskCreate(tareaAnimacion, "anim",    PILA_ANIMACION, nullptr, PRIO_ANIMACION, &hAnimacion) == pdPASS &&
        xTaskCreate(tareaBoton,     "boton",   PILA_BOTON,     nullptr, PRIO_BOTON,     &hBoton)     == pdPASS &&
        xTaskCreate(tareaMonitor,   "monitor", PILA_MONITOR,   nullptr, PRIO_MONITOR,   &hMonitor)   == pdPASS;
    if (!ok) {
        errorFatal();
    }

    xTimerStart(timerAuto, 0);

    Serial.println("A1T4 - FreeRTOS + FastLED en STM32 Blue Pill");
    Serial.println("Iniciando planificador...");

    /* A partir de aqui FreeRTOS toma el control; esta llamada no regresa. */
    vTaskStartScheduler();
    errorFatal();
}

void loop()
{
    /* No se usa: con FreeRTOS todo el trabajo ocurre en las tareas.
       (STM32duino FreeRTOS llama a loop() desde la tarea inactiva.) */
}
