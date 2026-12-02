#include "ui_ncurses.h"
#include <ctype.h>
#include <string.h>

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
    WINDOW *form = newwin(LINES - 2, COLS - 2, 1, 1);
    if (!form) return NULL;
    keypad(form, TRUE);
    werase(form);
    ui_marco(form, titulo);
    if (ayuda) {
        wattron(form, COLOR_PAIR(3));
        mvwprintw(form, LINES - 5, 2, "%s", ayuda);
        wattroff(form, COLOR_PAIR(3));
    }
    return form;
}

void ui_esperar(WINDOW *win, const char *mensaje) {
    int y = getmaxy(win) - 2;
    mvwhline(win, y, 1, ' ', getmaxx(win) - 2);
    wattron(win, COLOR_PAIR(3));
    mvwprintw(win, y, 2, "%s", mensaje ? mensaje : "Presione una tecla para continuar");
    wattroff(win, COLOR_PAIR(3));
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

void ui_leer_enter(int y, int x) {
    mvprintw(y, x, "Presione ENTER...");
    refresh();
    while (getch() != '\n');
}
