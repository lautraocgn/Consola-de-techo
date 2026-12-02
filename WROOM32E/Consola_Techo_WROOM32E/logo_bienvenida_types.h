#pragma once
#include <stdint.h>

// Tipos compartidos declarados en un header para que el preprocesador
// de Arduino los conozca antes de generar prototipos automáticos.
struct PuntoLogo {
  int16_t x;
  int16_t y;
};

enum TemaPantalla { TEMA_DIA, TEMA_NOCHE };

struct Paleta {
  uint16_t texto;
  uint16_t humedad;
  uint16_t aguja;
  uint16_t agujaSecundaria;
};
