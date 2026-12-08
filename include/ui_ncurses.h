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
int ui_esperar_tamano_minimo(int ancho, int alto);
void ui_marco(WINDOW *win, const char *titulo);
void ui_mensaje(WINDOW *win, int y, int x, int par, const char *texto);
void ui_titulo(const char *texto);
void ui_encabezado(WINDOW *win, const char *titulo, const char *subtitulo);
WINDOW *ui_pantalla_formulario(const char *titulo, const char *ayuda);
int ui_formulario_cancelado(void);
void ui_formulario_reiniciar(void);
void ui_esperar(WINDOW *win, const char *mensaje);
int ui_confirmar(WINDOW *win, const char *pregunta);
int ui_seleccionar(WINDOW *win, int y, int inicio, int cantidad, int alto);
void leer_cadena_segura(WINDOW *win, int y, int x, char *buffer, int max_len, int tipo_validacion);
int leer_cadena_obligatoria(WINDOW *win, int y, int x, char *buffer, int max_len, int tipo_validacion);
void ui_leer_enter(int y, int x);
int ui_contiene_texto(const char *texto, const char *filtro);
void ui_busqueda_tecla(char *filtro, int max_len, int tecla, int *activa);
int ui_seleccionar_opcion(const char *titulo, const char *const opciones[], const int valores[], int cantidad);
void ui_tabla_separadores(WINDOW *win, int y_encabezado, int y_final, int x_inicio, int x_final,
						  const int separadores[], int cantidad_separadores);

#endif
