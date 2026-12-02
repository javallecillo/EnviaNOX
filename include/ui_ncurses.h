#ifndef UI_NCURSES_H
#define UI_NCURSES_H

#include <ncurses.h>

#define VAL_ALFANUMERICO 1
#define VAL_NUMERICO 2
#define VAL_DECIMAL 3
#define VAL_PASSWORD 4
#define VAL_ANY 0

void ui_inicializar(void);
void ui_finalizar(void);
void ui_marco(WINDOW *win, const char *titulo);
void ui_mensaje(WINDOW *win, int y, int x, int par, const char *texto);
void ui_titulo(const char *texto);
void ui_encabezado(WINDOW *win, const char *titulo, const char *subtitulo);
WINDOW *ui_pantalla_formulario(const char *titulo, const char *ayuda);
void ui_esperar(WINDOW *win, const char *mensaje);
int ui_confirmar(WINDOW *win, const char *pregunta);
int ui_seleccionar(WINDOW *win, int y, int inicio, int cantidad, int alto);
void leer_cadena_segura(WINDOW *win, int y, int x, char *buffer, int max_len, int tipo_validacion);
void ui_leer_enter(int y, int x);

#endif
