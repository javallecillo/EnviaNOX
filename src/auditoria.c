#include "auditoria.h"
#include "auth.h"
#include "ui_ncurses.h"
#include <ctype.h>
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

static int contiene_sin_distinguir_mayusculas(const char *texto, const char *filtro) {
    size_t i, j, largo = strlen(filtro);
    if (!largo) return 1;
    for (i = 0; texto[i]; i++) {
        for (j = 0; j < largo && texto[i + j] &&
             tolower((unsigned char)texto[i + j]) == tolower((unsigned char)filtro[j]); j++) {}
        if (j == largo) return 1;
    }
    return 0;
}

static int auditoria_coincide(const char *linea, const char *filtro, const char *desde, const char *hasta) {
    if (!contiene_sin_distinguir_mayusculas(linea, filtro)) return 0;
    if (desde[0] && strncmp(linea, desde, 10) < 0) return 0;
    if (hasta[0] && strncmp(linea, hasta, 10) > 0) return 0;
    return 1;
}

static int fecha_filtro_valida(const char *fecha) {
    int i;
    if (!fecha[0]) return 1;
    if (strlen(fecha) != 10 || fecha[4] != '-' || fecha[7] != '-') return 0;
    for (i = 0; i < 10; i++)
        if (i != 4 && i != 7 && !isdigit((unsigned char)fecha[i])) return 0;
    return 1;
}

static void auditoria_fecha_formulario(char *desde, char *hasta) {
    WINDOW *form = ui_pantalla_formulario("FILTRAR POR PERIODO", "Use YYYY-MM-DD; deje vacio un limite abierto");
    char inicio[12] = "", fin[12] = "";
    if (!form) return;
    mvwprintw(form, 6, 3, "Desde:");
    leer_cadena_segura(form, 6, 13, inicio, sizeof(inicio), VAL_ALFANUMERICO);
    mvwprintw(form, 8, 3, "Hasta:");
    leer_cadena_segura(form, 8, 13, fin, sizeof(fin), VAL_ALFANUMERICO);
    if (ui_formulario_cancelado()) {
        ui_esperar(form, "Filtro cancelado.");
    } else if (!fecha_filtro_valida(inicio) || !fecha_filtro_valida(fin) ||
               (inicio[0] && fin[0] && strcmp(inicio, fin) > 0)) {
        ui_esperar(form, "Fechas invalidas: use YYYY-MM-DD y un rango ascendente.");
    } else {
        memcpy(desde, inicio, 11);
        memcpy(hasta, fin, 11);
    }
    delwin(form);
}

static int auditoria_exportar(char **lineas, int total, const char *filtro,
                              const char *desde, const char *hasta, char *ruta, size_t capacidad) {
    time_t ahora = time(NULL);
    struct tm *local = localtime(&ahora);
    FILE *salida;
    int i, escritos = 0;
    if (!local) return 0;
    snprintf(ruta, capacidad, "reportes/auditoria_%04d%02d%02d_%02d%02d%02d.txt",
             local->tm_year + 1900, local->tm_mon + 1, local->tm_mday,
             local->tm_hour, local->tm_min, local->tm_sec);
    salida = fopen(ruta, "w");
    if (!salida) return 0;
    fprintf(salida, "ENVIANOX - Auditoria filtrada\nTexto: %s\nDesde: %s\nHasta: %s\n\n",
            filtro[0] ? filtro : "(sin filtro)", desde[0] ? desde : "(sin limite)", hasta[0] ? hasta : "(sin limite)");
    for (i = 0; i < total; i++) {
        if (auditoria_coincide(lineas[i], filtro, desde, hasta)) {
            fprintf(salida, "%s\n", lineas[i]);
            escritos++;
        }
    }
    if (fclose(salida) != 0) return 0;
    return escritos + 1;
}

void mod_auditoria_menu(void) {
    WINDOW *win = newwin(LINES - 2, COLS - 2, 1, 1);
    FILE *f;
    char **lineas;
    char buffer[512];
    char filtro[100] = "", desde[11] = "", hasta[11] = "";
    int total = 0, inicio = 0, i, tecla, buscando = 0;
    const int limite = 5000;
    if (!win) return;
    if (!auth_es_admin()) {
        ui_esperar(win, "Solo un administrador puede consultar auditoria.");
        delwin(win);
        return;
    }
    keypad(win, TRUE);
    lineas = (char **)calloc((size_t)limite, sizeof(char *));
    if (!lineas) {
        delwin(win);
        return;
    }
    f = fopen("data/auditoria.log", "r");
    if (f) {
        while (fgets(buffer, sizeof(buffer), f)) {
            if (total == limite) {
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
        int alto = getmaxy(win), pagina = alto - 10, visibles = 0;
        werase(win);
        ui_marco(win, "AUDITORIA DE ACTIVIDAD");
        ui_encabezado(win, "Navegacion y acciones recientes", "Filtra el registro y exporta el resultado visible");
        mvwprintw(win, 4, 3, "Texto: %-42.42s  Periodo: %s a %s%s", filtro,
                  desde[0] ? desde : "inicio", hasta[0] ? hasta : "hoy",
                  buscando ? "  (escriba; ENTER termina, ESC limpia)" : "");
        for (i = 0; i < total; i++)
            if (auditoria_coincide(lineas[i], filtro, desde, hasta)) visibles++;
        if (visibles == 0) mvwprintw(win, 6, 3, "No hay eventos que coincidan con los filtros.");
        if (pagina < 1) pagina = 1;
        if (inicio > visibles - pagina) inicio = visibles > pagina ? visibles - pagina : 0;
        {
            int saltados = 0, fila = 6;
            for (i = 0; i < total && fila < 6 + pagina; i++) {
                if (!auditoria_coincide(lineas[i], filtro, desde, hasta)) continue;
                if (saltados++ < inicio) continue;
                mvwprintw(win, fila++, 3, "%.*s", getmaxx(win) - 7, lineas[i]);
            }
        }
        mvwprintw(win, alto - 3, 3, "[%c] Texto  [D] Periodo  [R] Exportar  [ARRIBA/ABAJO] Desplazar  [ESC] Volver",
                  buscando ? ' ' : '/');
        wrefresh(win);
        tecla = wgetch(win);
        if (buscando) {
            size_t largo = strlen(filtro);
            if (tecla == 27) { filtro[0] = '\0'; buscando = 0; }
            else if (tecla == '\n' || tecla == KEY_ENTER) buscando = 0;
            else if ((tecla == KEY_BACKSPACE || tecla == 127 || tecla == 8) && largo > 0) filtro[largo - 1] = '\0';
            else if (tecla >= 32 && tecla <= 126 && largo + 1 < sizeof(filtro)) {
                filtro[largo] = (char)tecla;
                filtro[largo + 1] = '\0';
            }
            inicio = 0;
            continue;
        }
        if (tecla == 27) break;
        if (tecla == '/' || tecla == 'f' || tecla == 'F') { buscando = 1; filtro[0] = '\0'; inicio = 0; }
        else if (tecla == 'd' || tecla == 'D') { auditoria_fecha_formulario(desde, hasta); inicio = 0; }
        else if (tecla == 'r' || tecla == 'R') {
            char ruta[160];
            if (auditoria_exportar(lineas, total, filtro, desde, hasta, ruta, sizeof(ruta))) {
                auditoria_registrar("exportar auditoria", ruta);
                ui_esperar(win, "Reporte de auditoria exportado en reportes/.");
            } else ui_esperar(win, "No se pudo exportar la auditoria.");
        }
        else if (tecla == KEY_UP && inicio > 0) inicio--;
        else if (tecla == KEY_DOWN && inicio + pagina < visibles) inicio++;
        else if (tecla == KEY_NPAGE && inicio + pagina < visibles) inicio += pagina;
        else if (tecla == KEY_PPAGE) { inicio -= pagina; if (inicio < 0) inicio = 0; }
    }
    for (i = 0; i < total; i++) free(lineas[i]);
    free(lineas);
    delwin(win);
}
