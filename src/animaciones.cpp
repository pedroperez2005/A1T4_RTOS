/**
 * @file    animaciones.cpp
 * @brief   Implementacion de las animaciones de la tira WS2812B.
 *
 * Ninguna funcion de este archivo usa delay(): cada paso() dibuja un
 * cuadro y regresa de inmediato. El ritmo lo marca la tarea de FreeRTOS
 * que las invoca, de modo que el CPU queda libre entre cuadros.
 */
#include "animaciones.h"

/* ------------------------------------------------------------------ */
/* ArcoIris                                                            */
/* ------------------------------------------------------------------ */
void ArcoIris::paso(CRGB *leds, uint16_t n)
{
    /* fill_rainbow pinta un degradado de tono; el tono inicial avanza
       en cada cuadro, por lo que el arcoiris parece desplazarse. */
    fill_rainbow(leds, n, tono_, 255 / n + 1);
    tono_ += 2;
}

/* ------------------------------------------------------------------ */
/* Cometa                                                              */
/* ------------------------------------------------------------------ */
void Cometa::iniciar(CRGB *leds, uint16_t n)
{
    Animacion::iniciar(leds, n);
    pos_ = 0;
    dir_ = 1;
}

void Cometa::paso(CRGB *leds, uint16_t n)
{
    fadeToBlackBy(leds, n, 64);              /* la estela se desvanece  */
    leds[pos_] = CHSV(tono_, 255, 255);      /* cabeza del cometa       */

    pos_ += dir_;
    if (pos_ <= 0 || pos_ >= static_cast<int16_t>(n) - 1) {
        dir_ = -dir_;                        /* rebota en los extremos  */
        tono_ += 32;                         /* y cambia de color       */
    }
}

/* ------------------------------------------------------------------ */
/* Respiracion                                                         */
/* ------------------------------------------------------------------ */
void Respiracion::paso(CRGB *leds, uint16_t n)
{
    /* beatsin8(bpm, min, max) genera una senoidal de 8 bits a partir de
       millis(); 12 "latidos" por minuto = un ciclo cada 5 s. */
    uint8_t valor = beatsin8(12, 8, 255);
    fill_solid(leds, n, CHSV(tono_, 255, valor));
    if (valor < 16 && !cambiado_) {
        tono_ += 40;                         /* nuevo color al exhalar  */
        cambiado_ = true;
    } else if (valor > 128) {
        cambiado_ = false;
    }
}

/* ------------------------------------------------------------------ */
/* Chispas                                                             */
/* ------------------------------------------------------------------ */
void Chispas::paso(CRGB *leds, uint16_t n)
{
    fadeToBlackBy(leds, n, 12);
    uint16_t i = random16(n);
    leds[i] += CHSV(tono_ + random8(64), 200, 255);
    tono_++;
}

/* ------------------------------------------------------------------ */
/* Fuego (Fire2012, Mark Kriegsman, ejemplo incluido en FastLED)       */
/* ------------------------------------------------------------------ */
static constexpr uint8_t ENFRIAMIENTO = 55;   /* mayor = llamas mas cortas */
static constexpr uint8_t CHISPEO      = 120;  /* mayor = fuego mas activo  */

void Fuego::iniciar(CRGB *leds, uint16_t n)
{
    Animacion::iniciar(leds, n);
    memset(calor_, 0, sizeof(calor_));
}

void Fuego::paso(CRGB *leds, uint16_t n)
{
    if (n > MAX_LEDS) {
        n = MAX_LEDS;
    }

    /* 1. Cada celda se enfria un poco. */
    for (uint16_t i = 0; i < n; i++) {
        calor_[i] = qsub8(calor_[i], random8(0, ((ENFRIAMIENTO * 10) / n) + 2));
    }
    /* 2. El calor sube y se difunde hacia arriba. */
    for (uint16_t k = n - 1; k >= 2; k--) {
        calor_[k] = (calor_[k - 1] + calor_[k - 2] + calor_[k - 2]) / 3;
    }
    /* 3. De vez en cuando aparece una chispa nueva cerca de la base. */
    if (random8() < CHISPEO) {
        uint8_t y = random8(7);
        calor_[y] = qadd8(calor_[y], random8(160, 255));
    }
    /* 4. Convertir temperatura en color (negro-rojo-amarillo-blanco). */
    for (uint16_t j = 0; j < n; j++) {
        leds[j] = HeatColor(calor_[j]);
    }
}
