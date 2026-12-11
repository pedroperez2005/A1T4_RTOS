/**
 * @file    animaciones.h
 * @brief   Jerarquia de clases con las animaciones de la tira de LEDs.
 *
 * Cada animacion hereda de la clase abstracta Animacion e implementa
 * el metodo paso(), que dibuja UN cuadro en el arreglo de LEDs. La tarea
 * de animacion de FreeRTOS llama a paso() periodicamente y despues envia
 * el arreglo a la tira con FastLED.show().
 *
 * Ventaja de este diseno (polimorfismo): la tarea no necesita saber que
 * animacion esta dibujando; agregar una nueva solo requiere crear otra
 * clase derivada y registrarla en la lista de animaciones.
 */
#ifndef ANIMACIONES_H
#define ANIMACIONES_H

#include <FastLED.h>

/** Clase base abstracta. */
class Animacion {
public:
    virtual ~Animacion() = default;

    /** Nombre legible, usado en los mensajes del puerto serie. */
    virtual const char *nombre() const = 0;

    /** Se llama una vez al activar la animacion (limpia su estado). */
    virtual void iniciar(CRGB *leds, uint16_t n) { fill_solid(leds, n, CRGB::Black); }

    /** Dibuja el siguiente cuadro de la animacion. */
    virtual void paso(CRGB *leds, uint16_t n) = 0;
};

/** Arcoiris que se desplaza a lo largo de la tira. */
class ArcoIris : public Animacion {
public:
    const char *nombre() const override { return "Arcoiris"; }
    void paso(CRGB *leds, uint16_t n) override;
private:
    uint8_t tono_ = 0;
};

/** Punto brillante que rebota de un extremo a otro dejando una estela. */
class Cometa : public Animacion {
public:
    const char *nombre() const override { return "Cometa"; }
    void iniciar(CRGB *leds, uint16_t n) override;
    void paso(CRGB *leds, uint16_t n) override;
private:
    int16_t pos_ = 0;
    int8_t  dir_ = 1;
    uint8_t tono_ = 0;
};

/** Toda la tira "respira": el brillo sube y baja de forma senoidal. */
class Respiracion : public Animacion {
public:
    const char *nombre() const override { return "Respiracion"; }
    void paso(CRGB *leds, uint16_t n) override;
private:
    uint8_t tono_ = 160;        /* azul */
    bool    cambiado_ = false;  /* evita cambiar el tono varias veces */
};

/** Destellos de colores en posiciones aleatorias ("confeti"). */
class Chispas : public Animacion {
public:
    const char *nombre() const override { return "Chispas"; }
    void paso(CRGB *leds, uint16_t n) override;
private:
    uint8_t tono_ = 0;
};

/** Simulacion de fuego (basada en el algoritmo Fire2012 de FastLED). */
class Fuego : public Animacion {
public:
    static constexpr uint16_t MAX_LEDS = 300;
    const char *nombre() const override { return "Fuego"; }
    void iniciar(CRGB *leds, uint16_t n) override;
    void paso(CRGB *leds, uint16_t n) override;
private:
    uint8_t calor_[MAX_LEDS] = {0};
};

#endif /* ANIMACIONES_H */
