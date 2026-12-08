#include "ui_ncurses.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

static int formulario_cancelado;

void ui_inicializar(void) {
    initscr();
    start_color();
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    curs_set(1);
    init_pair(1, COLOR_CYAN, COLOR_BLACK);
    init_pair(2, COLOR_WHITE, COLOR_BLUE);
    init_pair(3, COLOR_YELLOW, COLOR_BLACK);
    init_pair(4, COLOR_BLACK, COLOR_CYAN);
    init_pair(5, COLOR_GREEN, COLOR_BLACK);
    init_pair(6, COLOR_RED, COLOR_BLACK);
    init_pair(7, COLOR_BLUE, COLOR_BLACK);
}

void ui_finalizar(void) { endwin(); }

int ui_esperar_tamano_minimo(int ancho, int alto) {
    int tecla;
    while (COLS < ancho || LINES < alto) {
        erase();
        attron(COLOR_PAIR(6) | A_BOLD);
        if (LINES > 0) mvprintw(0, 0, "Ventana demasiado pequena");
        attroff(COLOR_PAIR(6) | A_BOLD);
        if (LINES > 1) mvprintw(1, 0, "Expanda la terminal a %dx%d para continuar.", ancho, alto);
        if (LINES > 2) mvprintw(2, 0, "Presione Q para salir.");
        refresh();
        tecla = getch();
        if (tecla == 'q' || tecla == 'Q' || tecla == 27) return 0;
    }
    return 1;
}

void ui_marco(WINDOW *win, const char *titulo) {
    box(win, 0, 0);
    if (titulo && titulo[0]) {
        wattron(win, COLOR_PAIR(2));
        mvwprintw(win, 0, 2, " %s ", titulo);
        wattroff(win, COLOR_PAIR(2));
    }
    wrefresh(win);
}

void ui_mensaje(WINDOW *win, int y, int x, int par, const char *texto) {
    wattron(win, COLOR_PAIR(par));
    mvwprintw(win, y, x, "%s", texto);
    wattroff(win, COLOR_PAIR(par));
    wrefresh(win);
}

void ui_titulo(const char *texto) {
    int y = 0;
    attron(COLOR_PAIR(2));
    mvhline(y, 0, ' ', COLS);
    mvprintw(y, (COLS - (int)strlen(texto)) / 2, "%s", texto);
    attroff(COLOR_PAIR(2));
    refresh();
}

void ui_encabezado(WINDOW *win, const char *titulo, const char *subtitulo) {
    int ancho = getmaxx(win);
    wattron(win, COLOR_PAIR(2) | A_BOLD);
    mvwhline(win, 1, 1, ' ', ancho - 2);
    mvwprintw(win, 1, 3, "%s", titulo);
    wattroff(win, COLOR_PAIR(2) | A_BOLD);
    if (subtitulo) {
        wattron(win, COLOR_PAIR(3));
        mvwprintw(win, 2, 3, "%s", subtitulo);
        wattroff(win, COLOR_PAIR(3));
    }
}

WINDOW *ui_pantalla_formulario(const char *titulo, const char *ayuda) {
    formulario_cancelado = 0;
    WINDOW *form = newwin(LINES - 2, COLS - 2, 1, 1);
    if (!form) return NULL;
    keypad(form, TRUE);
    werase(form);
    ui_marco(form, titulo);
    ui_encabezado(form, titulo, ayuda);
    mvwhline(form, 3, 1, ACS_HLINE, getmaxx(form) - 2);
    wattron(form, COLOR_PAIR(3) | A_BOLD);
    mvwprintw(form, getmaxy(form) - 4, 2, "ENTER avanza | ESC cancela el registro");
    wattroff(form, COLOR_PAIR(3) | A_BOLD);
    return form;
}

int ui_formulario_cancelado(void) { return formulario_cancelado; }
void ui_formulario_reiniciar(void) { formulario_cancelado = 0; }

void ui_esperar(WINDOW *win, const char *mensaje) {
    int y = getmaxy(win) - 2;
    int ancho = getmaxx(win);
    char aviso[1024];
    snprintf(aviso, sizeof(aviso), "%s | Presione una tecla para continuar",
             mensaje ? mensaje : "Operacion finalizada");
    mvwhline(win, y, 1, ' ', ancho - 2);
    wattron(win, COLOR_PAIR(4) | A_BOLD);
    mvwprintw(win, y, 2, "%.*s", ancho - 4, aviso);
    wattroff(win, COLOR_PAIR(4) | A_BOLD);
    wrefresh(win);
    wgetch(win);
}

int ui_confirmar(WINDOW *win, const char *pregunta) {
    int c;
    ui_mensaje(win, 1, 2, 3, pregunta);
    ui_mensaje(win, 2, 2, 3, "[S] Si  [N] No");
    wmove(win, 2, 20);
    wrefresh(win);
    c = wgetch(win);
    return c == 's' || c == 'S';
}

int ui_seleccionar(WINDOW *win, int y, int inicio, int cantidad, int alto) {
    int seleccion = inicio;
    int c;
    (void)alto;
    curs_set(0);
    while (1) {
        box(win, 0, 0);
        mvwprintw(win, y, 2, "[ENTER] Seleccionar  [ESC] Volver");
        wrefresh(win);
        c = wgetch(win);
        if (c == KEY_UP && seleccion > 0) seleccion--;
        else if (c == KEY_DOWN && seleccion + 1 < cantidad) seleccion++;
        else if (c == '\n' || c == KEY_ENTER) break;
        else if (c == 27) { seleccion = -1; break; }
    }
    curs_set(1);
    return seleccion;
}

void leer_cadena_segura(WINDOW *win, int y, int x, char *buffer, int max_len, int tipo_validacion) {
    int pos = (int)strlen(buffer);
    int c;
    if (formulario_cancelado) {
        if (max_len > 0) buffer[0] = '\0';
        return;
    }
    if (pos >= max_len) pos = max_len - 1;
    buffer[pos] = '\0';
    mvwprintw(win, y, x, "%s", buffer);
    wmove(win, y, x + pos);
    wrefresh(win);
    while ((c = wgetch(win)) != '\n' && c != KEY_ENTER) {
        if ((c == KEY_BACKSPACE || c == 127 || c == 8) && pos > 0) {
            pos--;
            buffer[pos] = '\0';
            mvwaddch(win, y, x + pos, ' ');
        } else if (c == 27) {
            buffer[0] = '\0';
            pos = 0;
            formulario_cancelado = 1;
            break;
        } else if (pos < max_len - 1 && c >= 32 && c <= 126) {
            int valido = 1;
            if (tipo_validacion == VAL_NUMERICO)
                valido = isdigit(c);
            else if (tipo_validacion == VAL_DECIMAL)
                valido = isdigit(c) || c == '.';
            else if (tipo_validacion == VAL_PASSWORD)
                valido = isalnum(c) || c == '-' || c == '_';
            else if (tipo_validacion == VAL_ALFANUMERICO)
                valido = isalnum(c) || ispunct(c) || c == ' ';
            if (valido) {
                buffer[pos++] = (char)c;
                buffer[pos] = '\0';
                mvwaddch(win, y, x + pos - 1, tipo_validacion == VAL_PASSWORD ? '*' : c);
            }
        }
        wmove(win, y, x + pos);
        wrefresh(win);
    }
    buffer[pos] = '\0';
}

int leer_cadena_obligatoria(WINDOW *win, int y, int x, char *buffer, int max_len, int tipo_validacion) {
    int aviso_y = getmaxy(win) - 6;
    if (aviso_y <= 3) aviso_y = getmaxy(win) - 3;
    for (;;) {
        int i, presente = 0;
        leer_cadena_segura(win, y, x, buffer, max_len, tipo_validacion);
        if (formulario_cancelado) return 0;
        for (i = 0; buffer[i]; i++) {
            if (!isspace((unsigned char)buffer[i])) {
                presente = 1;
                break;
            }
        }
        if (presente) {
            mvwhline(win, aviso_y, 2, ' ', getmaxx(win) - 4);
            wrefresh(win);
            return 1;
        }
        mvwhline(win, aviso_y, 2, ' ', getmaxx(win) - 4);
        wattron(win, COLOR_PAIR(6) | A_BOLD);
        mvwprintw(win, aviso_y, 2, "Campo obligatorio: complete este dato antes de continuar.");
        wattroff(win, COLOR_PAIR(6) | A_BOLD);
        wrefresh(win);
        buffer[0] = '\0';
    }
}

void ui_leer_enter(int y, int x) {
    mvprintw(y, x, "Presione ENTER...");
    refresh();
    while (getch() != '\n');
}

int ui_contiene_texto(const char *texto, const char *filtro) {
    size_t i, j, largo;
    if (!texto || !filtro) return 0;
    largo = strlen(filtro);
    if (!largo) return 1;
    for (i = 0; texto[i]; i++) {
        for (j = 0; j < largo && texto[i + j] &&
             tolower((unsigned char)texto[i + j]) == tolower((unsigned char)filtro[j]); j++) {}
        if (j == largo) return 1;
    }
    return 0;
}

void ui_busqueda_tecla(char *filtro, int max_len, int tecla, int *activa) {
    size_t largo;
    if (!filtro || !activa || max_len < 1) return;
    largo = strlen(filtro);
    if (tecla == 27) {
        filtro[0] = '\0';
        *activa = 0;
    } else if (tecla == '\n' || tecla == KEY_ENTER) {
        *activa = 0;
    } else if ((tecla == KEY_BACKSPACE || tecla == 127 || tecla == 8) && largo > 0) {
        filtro[largo - 1] = '\0';
    } else if (tecla >= 32 && tecla <= 126 && largo + 1 < (size_t)max_len) {
        filtro[largo] = (char)tecla;
        filtro[largo + 1] = '\0';
    }
}

int ui_seleccionar_opcion(const char *titulo, const char *const opciones[], const int valores[], int cantidad) {
    int ancho, alto, visibles, seleccionado = 0, inicio = 0, tecla, resultado = -1;
    WINDOW *lista;
    if (formulario_cancelado || !opciones || !valores) return -1;
    if (cantidad <= 0) {
        WINDOW *aviso = newwin(7, 50, (LINES - 7) / 2, (COLS - 50) / 2);
        if (aviso) {
            ui_marco(aviso, "SIN OPCIONES DISPONIBLES");
            ui_esperar(aviso, "No hay registros activos para seleccionar.");
            delwin(aviso);
        }
        formulario_cancelado = 1;
        return -1;
    }
    ancho = COLS - 4;
    if (ancho > 72) ancho = 72;
    alto = LINES - 4;
    if (alto > 14) alto = 14;
    if (ancho < 24 || alto < 6) return -1;
    lista = newwin(alto, ancho, (LINES - alto) / 2, (COLS - ancho) / 2);
    if (!lista) return -1;
    keypad(lista, TRUE);
    visibles = alto - 4;
    for (;;) {
        int i;
        werase(lista);
        box(lista, 0, 0);
        wattron(lista, COLOR_PAIR(2) | A_BOLD);
        mvwprintw(lista, 1, 2, "%.*s", ancho - 4, titulo ? titulo : "SELECCIONAR");
        wattroff(lista, COLOR_PAIR(2) | A_BOLD);
        for (i = 0; i < visibles && inicio + i < cantidad; i++) {
            int indice = inicio + i;
            if (indice == seleccionado) wattron(lista, COLOR_PAIR(4) | A_BOLD);
            mvwhline(lista, 2 + i, 1, ' ', ancho - 2);
            mvwprintw(lista, 2 + i, 2, "%.*s", ancho - 4, opciones[indice]);
            if (indice == seleccionado) wattroff(lista, COLOR_PAIR(4) | A_BOLD);
        }
        wattron(lista, COLOR_PAIR(3));
        mvwprintw(lista, alto - 2, 2, "Flechas elegir | ENTER aceptar | ESC cancelar");
        wattroff(lista, COLOR_PAIR(3));
        wrefresh(lista);
        tecla = wgetch(lista);
        if (tecla == KEY_UP && seleccionado > 0) seleccionado--;
        else if (tecla == KEY_DOWN && seleccionado + 1 < cantidad) seleccionado++;
        else if (tecla == KEY_NPAGE && seleccionado + visibles < cantidad) seleccionado += visibles;
        else if (tecla == KEY_PPAGE && seleccionado > 0) seleccionado -= visibles;
        else if (tecla == '\n' || tecla == KEY_ENTER) { resultado = valores[seleccionado]; break; }
        else if (tecla == 27) { formulario_cancelado = 1; break; }
        if (seleccionado < inicio) inicio = seleccionado;
        if (seleccionado >= inicio + visibles) inicio = seleccionado - visibles + 1;
    }
    delwin(lista);
    return resultado;
}

void ui_tabla_separadores(WINDOW *win, int y_encabezado, int y_final, int x_inicio, int x_final,
                          const int separadores[], int cantidad_separadores) {
    int y, i, y_superior = y_encabezado - 1, y_regla = y_encabezado + 1;
    if (!win || y_superior < 0 || y_final >= getmaxy(win) || x_inicio < 0 ||
        x_final >= getmaxx(win) || x_inicio >= x_final || y_final <= y_regla) return;
    for (i = x_inicio + 1; i < x_final; i++) mvwaddch(win, y_superior, i, ACS_HLINE);
    mvwaddch(win, y_superior, x_inicio, ACS_ULCORNER);
    mvwaddch(win, y_superior, x_final, ACS_URCORNER);
    for (i = x_inicio + 1; i < x_final; i++) mvwaddch(win, y_regla, i, ACS_HLINE);
    mvwaddch(win, y_regla, x_inicio, ACS_LTEE);
    mvwaddch(win, y_regla, x_final, ACS_RTEE);
    for (i = 0; i < cantidad_separadores; i++) {
        int x = separadores[i];
        if (x > x_inicio && x < x_final) {
            mvwaddch(win, y_superior, x, ACS_TTEE);
            mvwaddch(win, y_regla, x, ACS_PLUS);
        }
    }
    for (y = y_superior + 1; y < y_final; y++) {
        mvwaddch(win, y, x_inicio, ACS_VLINE);
        mvwaddch(win, y, x_final, ACS_VLINE);
        for (i = 0; i < cantidad_separadores; i++) {
            int x = separadores[i];
            if (x > x_inicio && x < x_final) mvwaddch(win, y, x, ACS_VLINE);
        }
    }
    for (i = x_inicio + 1; i < x_final; i++) mvwaddch(win, y_final, i, ACS_HLINE);
    mvwaddch(win, y_final, x_inicio, ACS_LLCORNER);
    mvwaddch(win, y_final, x_final, ACS_LRCORNER);
    for (i = 0; i < cantidad_separadores; i++) {
        int x = separadores[i];
        if (x > x_inicio && x < x_final) mvwaddch(win, y_final, x, ACS_BTEE);
    }
}
