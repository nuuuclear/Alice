/* alice_chroma.h - a simple colour math library

In exactly ONE source file:
    #define ALICE_CHROMA_IMPLEMENTATION
    #include "alice_chroma.h"

This header can be used standalone
*/
#ifndef ALICE_CHROMA_H_INCLUDED
#define ALICE_CHROMA_H_INCLUDED

#include <stdint.h>

#ifndef ALICE_CHROMA_API
    #ifdef ALICE_CHROMA_STATIC
        #define ALICE_CHROMA_API static
    #else
        #define ALICE_CHROMA_API extern
    #endif
#endif

#ifdef __cplusplus
extern "C" {
#endif

// for constants (like in static tables, etc..)
#define ALICE_RGB(r, g, b) (0xFF000000u | (((uint32_t)(r) & 0xFFu) << 16) | (((uint32_t)(g) & 0xFFu) << 8) | ((uint32_t)(b) & 0xFFu))
#define ALICE_RGBA(r, g, b, a) ((((uint32_t)(a) & 0xFFu) << 24) | (((uint32_t)(r) & 0xFFu) << 16) | (((uint32_t)(g) & 0xFFu) << 8) | ((uint32_t)(b) & 0xFFu))

ALICE_CHROMA_API uint32_t alice_rgb(int r, int g, int b);
ALICE_CHROMA_API uint32_t alice_rgba(int r, int g, int b, int a);
ALICE_CHROMA_API int alice_color_a(uint32_t color);
ALICE_CHROMA_API int alice_color_r(uint32_t color);
ALICE_CHROMA_API int alice_color_g(uint32_t color);
ALICE_CHROMA_API int alice_color_b(uint32_t color);

ALICE_CHROMA_API uint32_t alice_hue(float hue);
ALICE_CHROMA_API uint32_t alice_hsv(float hue, float saturation, float value);
ALICE_CHROMA_API uint32_t alice_hsl(float hue, float saturation, float lightness);

ALICE_CHROMA_API void alice_to_hsv(uint32_t color, float *hue, float *saturation, float *value);
ALICE_CHROMA_API void alice_to_hsl(uint32_t color, float *hue, float *saturation, float *lightness);

ALICE_CHROMA_API uint32_t alice_mix(uint32_t a, uint32_t b, float t);

ALICE_CHROMA_API uint32_t alice_lighten(uint32_t color, float amount);
ALICE_CHROMA_API uint32_t alice_darken(uint32_t color, float amount);
ALICE_CHROMA_API uint32_t alice_saturate(uint32_t color, float amount);
ALICE_CHROMA_API uint32_t alice_desaturate(uint32_t color, float amount);

ALICE_CHROMA_API uint32_t alice_rotate_hue(uint32_t color, float degrees);
ALICE_CHROMA_API uint32_t alice_invert(uint32_t color);

ALICE_CHROMA_API int alice_luma(uint32_t color);
ALICE_CHROMA_API uint32_t alice_grayscale(uint32_t color);

#ifdef __cplusplus
}
#endif

#endif /* ALICE_CHROMA_H_INCLUDED */

////////////////////////////////////////////////////////////
//   Implementation   //////////////////////////////
////////////////////////////////////////////

#ifdef ALICE_CHROMA_IMPLEMENTATION
#ifndef ALICE_CHROMA_IMPLEMENTATION_ONCE
#define ALICE_CHROMA_IMPLEMENTATION_ONCE

#include <stdlib.h>

#ifndef ALICE_CHROMA_MALLOC
    #define ALICE_CHROMA_MALLOC(size)        malloc(size)
    #define ALICE_CHROMA_CALLOC(count, size) calloc((count), (size))
    #define ALICE_CHROMA_FREE(ptr)           free(ptr)
#endif

static float alice_clamp01(float value) {
    if (!(value > 0.0f))
        return 0.0f;
    if (value > 1.0f)
        return 1.0f;
    return value;
}

static uint32_t alice_to_byte(float value) {
    return (uint32_t)(alice_clamp01(value) * 255.0f + 0.5f);
}

static uint32_t alice_pack_rgb(float r, float g, float b) {
    return 0xFF000000u
        | ( alice_to_byte(r) << 16)
        | ( alice_to_byte(g) << 8)
        |   alice_to_byte(b);
}

static float alice_wrap_hue(float hue) {
    if (!(hue > -1.0e7f && hue < 1.0e7f))
        return 0.0f;
    hue -= 360.0f * (float)(int)(hue / 360.0f);
    if (hue < 0.0f)
        hue += 360.0f;
    if (hue >= 360.0f)
        hue = 0.0f;
    return hue;
}

uint32_t alice_rgb(int r, int g, int b) {
    r = r < 0 ? 0 : r > 255 ? 255 : r;
    g = g < 0 ? 0 : g > 255 ? 255 : g;
    b = b < 0 ? 0 : b > 255 ? 255 : b;
    return 0xFF000000u | ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
}

uint32_t alice_rgba(int r, int g, int b, int a) {
    r = r < 0 ? 0 : r > 255 ? 255 : r;
    g = g < 0 ? 0 : g > 255 ? 255 : g;
    b = b < 0 ? 0 : b > 255 ? 255 : b;
    a = a < 0 ? 0 : a > 255 ? 255 : a;
    return ((uint32_t)a << 24) | ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
}

int alice_color_a(uint32_t color) {
    return (int)(color >> 24);
}

int alice_color_r(uint32_t color) {
    return (int)((color >> 16) & 0xFFu);
}

int alice_color_g(uint32_t color) {
    return (int)((color >> 8) & 0xFFu);
}

int alice_color_b(uint32_t color) {
    return (int)(color & 0xFFu);
}

uint32_t alice_hsv(float hue, float saturation, float value) {
    float s = alice_clamp01(saturation);
    float v = alice_clamp01(value);
    float h = alice_wrap_hue(hue) / 60.0f;
    int sector = (int)h;
    float f;
    float p, q, t;

    if (sector > 5) sector = 0, h = 0.0f;
    f = h - (float)sector;
    p = v * (1.0f - s);
    q = v * (1.0f - s * f);
    t = v * (1.0f - s * (1.0f - f));

    switch (sector) {
    case 0:  return alice_pack_rgb(v, t, p);
    case 1:  return alice_pack_rgb(q, v, p);
    case 2:  return alice_pack_rgb(p, v, t);
    case 3:  return alice_pack_rgb(p, q, v);
    case 4:  return alice_pack_rgb(t, p, v);
    default: return alice_pack_rgb(v, p, q);
    }
}

uint32_t alice_hue(float hue) {
    return alice_hsv(hue, 1.0f, 1.0f);
}

uint32_t alice_hsl(float hue, float saturation, float lightness) {
    float s = alice_clamp01(saturation);
    float l = alice_clamp01(lightness);
    float v = l + s * (l < 0.5f ? l : 1.0f - l);
    float sv = v > 0.0f ? 2.0f * (1.0f - l / v) : 0.0f;

    return alice_hsv(hue, sv, v);
}

static void alice_analyse(uint32_t color, float *max_out, float *min_out, float *hue_out) {
    float r = (float)((color >> 16) & 0xFFu) / 255.0f;
    float g = (float)((color >> 8) & 0xFFu) / 255.0f;
    float b = (float)(color & 0xFFu) / 255.0f;
    float max = r > g ? (r > b ? r : b) : (g > b ? g : b);
    float min = r < g ? (r < b ? r : b) : (g < b ? g : b);
    float delta = max - min;
    float hue = 0.0f;

    if (delta > 0.0f) {
        if (max == r)
            hue = (g - b) / delta;
        else if (max == g)
            hue = 2.0f + (b - r) / delta;
        else
            hue = 4.0f + (r - g) / delta;
        hue *= 60.0f;
        if (hue < 0.0f)
            hue += 360.0f;
    }
    *max_out = max;
    *min_out = min;
    *hue_out = hue;
}

void alice_to_hsv(uint32_t color, float *hue, float *saturation, float *value) {
    float max, min, h;
    alice_analyse(color, &max, &min, &h);
    if (hue)        *hue = h;
    if (saturation) *saturation = max > 0.0f ? (max - min) / max : 0.0f;
    if (value)      *value = max;
}

void alice_to_hsl(uint32_t color, float *hue, float *saturation, float *lightness) {
    float max, min, h, l, d, s = 0.0f;
    alice_analyse(color, &max, &min, &h);
    l = (max + min) * 0.5f;
    d = 2.0f * l - 1.0f;
    if (d < 0.0f)
        d = -d;
    if (max > min)
        s = (max - min) / (1.0f - d);
    if (hue)        *hue = h;
    if (saturation) *saturation = s;
    if (lightness)  *lightness = l;
}

uint32_t alice_mix(uint32_t a, uint32_t b, float t) {
    uint32_t out = 0;
    int shift;

    t = alice_clamp01(t);

    for (shift = 24; shift >= 0; shift -= 8) {
        float from = (float)((a >> shift) & 0xFFu);
        float to = (float)((b >> shift) & 0xFFu);
        out |= (uint32_t)(from + (to - from) * t + 0.5f) << shift;
    }

    return out;
}

uint32_t alice_lighten(uint32_t color, float amount) {
    return alice_mix(color, (color & 0xFF000000u) | 0x00FFFFFFu, amount);
}

uint32_t alice_darken(uint32_t color, float amount) {
    return alice_mix(color, color & 0xFF000000u, amount);
}

uint32_t alice_saturate(uint32_t color, float amount) {
    float hue, saturation, lightness;
    alice_to_hsl(color, &hue, &saturation, &lightness);

    if (saturation <= 0.0f)
        return color;

    return (color & 0xFF000000u)
        |   (alice_hsl(hue, saturation + (1.0f - saturation) 
        *   alice_clamp01(amount), lightness) & 0x00FFFFFFu);
}

uint32_t alice_desaturate(uint32_t color, float amount) {
    float hue, saturation, lightness;
    alice_to_hsl(color, &hue, &saturation, &lightness);

    return (color & 0xFF000000u)
        |   (alice_hsl(hue, saturation
        *   (1.0f - alice_clamp01(amount)), lightness) & 0x00FFFFFFu);
}

uint32_t alice_rotate_hue(uint32_t color, float degrees) {
    float hue, saturation, value;
    alice_to_hsv(color, &hue, &saturation, &value);

    return (color & 0xFF000000u)
        | (alice_hsv(hue + alice_wrap_hue(degrees), saturation, value) & 0x00FFFFFFu);
}

uint32_t alice_invert(uint32_t color) {
    return (color & 0xFF000000u) | (~color & 0x00FFFFFFu);
}

int alice_luma(uint32_t color) {
    return (int)
        ((  54u  * ((color >> 16)   & 0xFFu)
        +   183u * ((color >> 8)    & 0xFFu)
        +   19u  * ( color & 0xFFu) + 128u ) >> 8);
}

uint32_t alice_grayscale(uint32_t color) {
    uint32_t luminance = (uint32_t)alice_luma(color);

    return (color & 0xFF000000u) | (luminance << 16) | (luminance << 8) | luminance;
}

#endif /* ALICE_CHROMA_IMPLEMENTATION_ONCE */
#endif /* ALICE_CHROMA_IMPLEMENTATION */