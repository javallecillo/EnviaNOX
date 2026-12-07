#include "auditoria.h"
#include "auth.h"
#include "ui_ncurses.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

void auditoria_registrar(const char *evento, const char *detalle) {
    FILE *f = fopen("data/auditoria.log", "a");
    Usuario *u = auth_sesion_actual();
    time_t ahora;
    struct tm *local;
    char marca[20] = "fecha-desconocida";
    if (!f) return;
    ahora = time(NULL);
    local = localtime(&ahora);
    if (local) strftime(marca, sizeof(marca), "%Y-%m-%d %H:%M:%S", local);
    fprintf(f, "%s | usuario=%d:%s | %s | %s\n", marca,
            u ? u->id_usuario : 0, u ? u->username : "sistema",
            evento ? evento : "actividad", detalle ? detalle : "");
    fclose(f);
}

void mod_auditoria_menu(void) {
    WINDOW *win = newwin(LINES - 2, COLS - 2, 1, 1);
    FILE *f;
    char **lineas;
    char buffer[512];
    int total = 0, inicio = 0, i, tecla;
    if (!win) return;
    keypad(win, TRUE);
    lineas = (char **)calloc(200, sizeof(char *));
    if (!lineas) {
        delwin(win);
        return;
    }
    f = fopen("data/auditoria.log", "r");
    if (f) {
        while (fgets(buffer, sizeof(buffer), f)) {
            if (total == 200) {
                free(lineas[0]);
                for (i = 1; i < total; i++) lineas[i - 1] = lineas[i];
                total--;
            }
            lineas[total] = (char *)malloc(512);
            if (!lineas[total]) break;
            buffer[strcspn(buffer, "\r\n")] = '\0';
            snprintf(lineas[total++], 512, "%s", buffer);
        }
        fclose(f);
    }
    for (;;) {
        int alto = getmaxy(win);
        werase(win);
        ui_marco(win, "AUDITORIA DE ACTIVIDAD");
        ui_encabezado(win, "Navegacion y acciones recientes", "Registro local en data/auditoria.log");
        if (total == 0) mvwprintw(win, 5, 3, "Aun no hay actividad registrada.");
        for (i = 0; i < alto - 8 && inicio + i < total; i++)
            mvwprintw(win, 5 + i, 3, "%.*s", getmaxx(win) - 7, lineas[inicio + i]);
        mvwprintw(win, alto - 3, 3, "[ARRIBA/ABAJO] Desplazar  [ESC] Volver");
        wrefresh(win);
        tecla = wgetch(win);
        if (tecla == 27) break;
        if (tecla == KEY_UP && inicio > 0) inicio--;
        if (tecla == KEY_DOWN && inicio + alto - 8 < total) inicio++;
        if (tecla == KEY_NPAGE && inicio + alto - 8 < total) inicio += alto - 8;
        if (tecla == KEY_PPAGE) { inicio -= alto - 8; if (inicio < 0) inicio = 0; }
    }
    for (i = 0; i < total; i++) free(lineas[i]);
    free(lineas);
    delwin(win);
}
