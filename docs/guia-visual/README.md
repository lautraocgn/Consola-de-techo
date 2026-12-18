# Guía visual común del sistema LTR

Referencia para que **todas las pantallas de los módulos** (crucero, control, confort…) y la app **LTR Connect** se vean
como una misma familia. Extraída del firmware NAV v0.9.9 (`Consola_Techo_WROOM32E`) y de la app v1.7.2 (`app/LTRConnect/`).

Las pantallas nuevas no tienen que copiar la consola píxel a píxel (otros tamaños, otras placas), pero sí seguir
estas reglas. Si un módulo necesita algo que aquí no está, se propone, el usuario lo aprueba y se añade aquí.

## 1. Principios

1. **Dos temas siempre: DÍA y NOCHE.** Día = fondo azul muy claro, texto azul marino. Noche = fondo negro puro, texto casi blanco. El cambio día/noche lo decide el LDR (o el módulo que lo comparta por CAN).
2. **Fondo liso + marcos de línea fina redondeados.** Nada de degradados de fondo ni sombras. Los bloques son cápsulas o rectángulos redondeados con borde de 1–2 px.
3. **Etiquetas en MAYÚSCULAS** (EXTERIOR, INTERIOR, ALERTA DE INCLINACION), centradas, dentro de una cápsula o encima del dato.
4. **El número es el protagonista:** valor grande en negrita en el centro de su zona; unidades y datos secundarios más pequeños.
5. **Rojo solo para lo que importa:** marcador norte, aguja/marcador y alarmas. Verde para "bien / activo". Naranja solo en el modo desarrollador de la app.
6. **Un color de acento azul** para etiquetas e iconos.
7. Se repinta solo lo que cambia (cajas de borrado con el color de fondo), sin parpadeos.

## 2. Pantalla de la consola (NAV) — referencia

Pantalla NV3007 de 428 × 142 px. Tres zonas: **EXTERIOR** (izquierda) · **brújula / rumbo** (centro) · **INTERIOR** (derecha).
Cada zona lateral: etiqueta en cápsula arriba, termómetro + temperatura grande al medio, cápsula con gota + humedad abajo.
En el centro, el disco de la brújula con la altitud en el hueco central.

| Día | Noche |
|---|---|
| ![NAV día](nav_estilo1_dia.png) | ![NAV noche](nav_estilo1_noche.png) |

(Fondos fijos del Estilo 1, ampliados ×2. Los números se dibujan encima por código.)

### 2.1 Colores de la pantalla (RGB565 → hex aproximado)

| Uso | Día | Noche |
|---|---|---|
| Fondo | `0xDF5E` #DEEAF6 | `0x0000` #000000 |
| Texto principal | `0x010D` #00206A (azul marino) | `0xF7DE` #F6FAF6 (casi blanco) |
| Humedad / acento claro | `0x010D` #00206A | `0x9EBE` #9CD6F6 (celeste) |
| Secundario (aguja secundaria, guiones) | `0x7BEF` #7B7D7B | `0x8D16` #8BA1B4 |
| Rojo (norte, aguja, alarma) | `0xF800` #FF0000 | `0xF800` #FF0000 |
| Marcador de rumbo (faceta clara / oscura / contorno) | `0xF344` / `0xC201` / `0xFFFF` | `0xFD8B` / `0xDC05` / `0x10E4` |

Estilo 2 (dibujado por código, alternativo): fondo día `0xF7DF`, bordes `0x636F` (día) / `0x6B8D` (noche), acento azul `0x6D5F` (#6AAAFF), verde `0x3691` (#31D28B), azul agua `0xB69E`.

### 2.2 Tipografía (Adafruit GFX)

| Uso | Fuente |
|---|---|
| Temperatura (dato principal) | `FreeSansBold24pt7b` |
| Rumbo actual / títulos de alarma grandes | `FreeSansBold18pt7b` |
| Humedad, títulos de aviso | `FreeSansBold12pt7b` |
| Etiquetas (EXTERIOR…), rumbos anterior/siguiente, altitud, textos de ayuda | `FreeSansBold9pt7b` |
| Versión y diagnósticos | fuente clásica 5×7 |

Siempre **Sans Bold**. Texto centrado con `getTextBounds`.

### 2.3 Avisos y alarmas en pantalla

Pantalla completa: título en 12 pt arriba ("ALERTA DE INCLINACION"), dato grande en 24 pt al centro, instrucción en 9 pt abajo
("PULSE UN BOTON PARA CERRAR"), todo centrado, en mayúsculas y en el color de tinta de alarma.

## 3. App LTR Connect

Tema oscuro por defecto (Material 3, sin barra de acción, fuente `sans`), con variante clara.

| Uso | Oscuro | Claro |
|---|---|---|
| Fondo | #080D13 | #DBE9F4 |
| Tarjetas / superficies | #101722 | #F5FDFF |
| Texto | #FFFFFF | #10396D |
| Azul (acento) | #6399FF | #0755F5 |
| Verde (activo / OK) | #31D28C | #168579 |
| Gris / bordes de tarjeta | #6B7296 | #9AAEC4 (borde) · #52698E (gris) |
| Elemento seleccionado | #172B49 | #D7E7FA |
| Naranja (solo modo DEV) | #FF9F1C | #C25E00 |

- Tarjetas con **esquinas redondeadas de 13 dp y borde de 2 dp** en gris; el borde pasa a **rojo con alarma activa**.
- Barras de estado y navegación en #080D13.
- Una página por módulo (deslizar a izquierda/derecha), indicador inferior con casita + puntos; punto rojo parpadeante si otro módulo tiene alarma.
- Cada módulo tiene su icono (`res/drawable/ic_menu_*.xml`), usado en el menú y en el cartel con el nombre de la página.

Fíjate en que los colores de la app y de la pantalla son de la misma familia (verde #31D28C ≈ `0x3691`, azul #6399FF ≈ `0x6D5F`).
**Para un módulo nuevo, usar estos mismos verdes y azules.**

## 4. Para una pantalla nueva (crucero, control…)

1. Misma paleta día/noche de la sección 2.1, convertida a RGB565 si la pantalla lo usa.
2. Fuentes FreeSansBold en los mismos papeles (24 pt dato principal, 9 pt etiquetas). En pantallas más altas (p. ej. 240×320) se puede subir un escalón, manteniendo la jerarquía.
3. Etiquetas en cápsula y en mayúsculas; marco fino redondeado.
4. Rojo solo para alarma; verde para "activo" (por ejemplo, crucero ACTIVO), gris secundario para "LISTO / SUSPENDIDO".
5. Si el módulo aparece en la app: su página sigue la sección 3 (tarjetas, colores, icono propio).

Código de referencia: `WROOM32E/Consola_Techo_WROOM32E/` (funciones `dibujarPerfilEstilo2`, `dibujarTextoCentrado`,
`marcador_rumbo_constantes.h`) y `app/LTRConnect/app/src/main/java/com/ltrworks/connect/MainActivity.kt` (líneas ~150–160: paleta).
