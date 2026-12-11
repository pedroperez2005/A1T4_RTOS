/**
 * @file    config.h
 * @brief   Configuracion de hardware y parametros del sistema.
 *
 * Practica A1T4 - Ambientes de programacion usando un RTOS.
 * Placa: STM32F103C8T6 ("Blue Pill") con el nucleo Arduino STM32duino.
 *
 * Todos los valores que dependen del montaje fisico se concentran aqui
 * para poder adaptar el programa a otra tira o a otros pines sin tocar
 * la logica de las tareas.
 */
#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

/* ------------------------------------------------------------------ */
/* Pines                                                               */
/* ------------------------------------------------------------------ */
#define PIN_TIRA_LED   PA7    /* Linea de datos (DIN) de la tira WS2812B      */
#define PIN_BOTON      PB12   /* Boton a GND, se usa la resistencia pull-up    */
#define PIN_LED_PLACA  PC13   /* LED integrado de la Blue Pill (activo en bajo) */

/* ------------------------------------------------------------------ */
/* Tira de LEDs                                                        */
/* ------------------------------------------------------------------ */
#define NUM_LEDS       30     /* Numero de LEDs de la tira                     */
#define TIPO_LED       WS2812B
#define ORDEN_COLOR    GRB    /* Los WS2812B reciben los colores en orden GRB  */
#define BRILLO_MAXIMO  64     /* 0-255. 64 (25 %) limita el consumo por USB    */
#define LIMITE_MA      500    /* Limite de corriente para FastLED (mA a 5 V)   */

/* ------------------------------------------------------------------ */
/* Tiempos (milisegundos)                                              */
/* ------------------------------------------------------------------ */
#define PERIODO_CUADRO_MS    20    /* 50 cuadros por segundo                    */
#define PERIODO_BOTON_MS     10    /* Muestreo del boton                        */
#define ANTIRREBOTE_MS       50    /* Tiempo estable para aceptar una pulsacion */
#define PERIODO_MONITOR_MS   1000  /* Reporte por puerto serie y latido del LED */
#define PERIODO_AUTO_MS      8000  /* Cambio automatico de animacion            */

/* ------------------------------------------------------------------ */
/* FreeRTOS: prioridades (mayor numero = mayor prioridad)              */
/* ------------------------------------------------------------------ */
#define PRIO_ANIMACION  3
#define PRIO_BOTON      2
#define PRIO_MONITOR    1

/* Tamanos de pila en palabras de 32 bits (no en bytes) */
#define PILA_ANIMACION  256
#define PILA_BOTON      160
#define PILA_MONITOR    256

#endif /* CONFIG_H */
