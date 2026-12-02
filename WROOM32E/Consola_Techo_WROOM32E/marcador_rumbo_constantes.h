// Brújula con marcador de rumbo - constantes de geometría y color (bitmaps v2, 428x142)
// Coordenadas en índices de píxel: el centro del píxel (x, y) está en (x, y).
#pragma once
#include <stdint.h>

// --- Brújula: redonda, 122 px de diámetro, centrada en la pantalla ---
static const float    BR_CX = 213.5f, BR_CY = 70.5f;   // centro
static const float    BR_RADIO = 61.0f;                // radio del borde exterior
static const int16_t  BOX_X = 153, BOX_Y = 10, BOX_W = 122, BOX_H = 122;  // caja del disco (x 153-274, y 10-131)

// --- Marcador de rumbo (triángulo sobre el aro, vértice hacia el centro) ---
static const float MK_R_VERTICE = 45.0f;   // vértice, a 45 px del centro
static const float MK_R_BASE    = 59.0f;   // base, a 59 px del centro
static const float MK_SEMIANCHO = 7.0f;    // semiancho de la base
// Colores RGB565: [0] faceta clara (lado -perpendicular), [1] faceta oscura, [2] contorno
static const uint16_t MK_DIA[3]   = { 0xF344, 0xC201, 0xFFFF };
static const uint16_t MK_NOCHE[3] = { 0xFD8B, 0xDC05, 0x10E4 };

// --- Hueco de la altitud (transparente en el bitmap): 65 x 22 px ---
static const int16_t ALT_X0 = 182, ALT_X1 = 246, ALT_Y0 = 60, ALT_Y1 = 81;
static const float   ALT_CX = 214.0f, ALT_CY = 70.5f;  // centro del hueco

// --- Cápsulas de humedad (83 x 29 px). Interior transparente de 79 x 23 px ---
static const int16_t HUM_L_X0 = 47,  HUM_L_X1 = 129;   // izquierda (EXTERIOR)
static const int16_t HUM_R_X0 = 298, HUM_R_X1 = 380;   // derecha (INTERIOR)
static const int16_t HUM_Y0 = 106, HUM_Y1 = 134;       // y de ambas
static const int16_t HUM_INT_Y0 = 109, HUM_INT_Y1 = 131; // interior (23 filas)
static const float   HUM_CY = 117.0f;                  // línea central para el texto
// La gota queda a la izquierda de cada cápsula (aprox. x 57-72 y 308-323): el texto va a su derecha.

// --- Termómetros (26 px de alto, 13 de ancho) ---
static const int16_t TERMO_L_X0 = 83,  TERMO_L_X1 = 95;
static const int16_t TERMO_R_X0 = 332, TERMO_R_X1 = 344;
static const int16_t TERMO_Y0 = 44,    TERMO_Y1 = 69;

// Uso del marcador (rumbo en grados, 0 = N, sentido horario; la brújula es circular):
//   a  = rumbo * DEG_TO_RAD;  ux = sin(a); uy = -cos(a);  vx = cos(a); vy = sin(a);
//   V  = (BR_CX + MK_R_VERTICE*ux,              BR_CY + MK_R_VERTICE*uy)
//   B1 = (BR_CX + MK_R_BASE*ux - MK_SEMIANCHO*vx, BR_CY + MK_R_BASE*uy - MK_SEMIANCHO*vy)
//   B2 = (BR_CX + MK_R_BASE*ux + MK_SEMIANCHO*vx, BR_CY + MK_R_BASE*uy + MK_SEMIANCHO*vy)
//   M  = (BR_CX + MK_R_BASE*ux,                 BR_CY + MK_R_BASE*uy)
//   fillTriangle(V,B1,B2, oscura); fillTriangle(V,B1,M, clara); contorno V-B1-B2.
// Orden de dibujado: bitmap estático -> marcador -> texto (altitud y números de las cápsulas).
