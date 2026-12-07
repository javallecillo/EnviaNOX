#include "mod_reportes.h"
#include "persistencia.h"
#include "ui_ncurses.h"
#include "auth.h"
#include "auditoria.h"
#include <ctype.h>
#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static int fecha_valida(const char *fecha) {
    int i;
    if (!fecha || strlen(fecha) != 10 || fecha[4] != '-' || fecha[7] != '-') return 0;
    for (i = 0; i < 10; i++)
        if (i != 4 && i != 7 && !isdigit((unsigned char)fecha[i])) return 0;
    return 1;
}

int reportes_exportar_cierre_diario(const char *fecha) {
    char ruta[220];
    FILE *f;
    int i, n, procesados = 0, entregados = 0, incidencias = 0;
    float ingresos = 0.0f;
    Liquidacion l;
    Usuario *u;
    if (!fecha_valida(fecha)) return 0;
    snprintf(ruta, sizeof(ruta), "reportes/cierre_%s.txt", fecha);
    f = fopen(ruta, "w");
    if (!f) return 0;
    fprintf(f, "ENVIANOX - Cierre diario %s\n", fecha);
    n = pers_cargar_envios();
    for (i = 0; i < n; i++) {
        Envio e;
        if (pers_leer("data/envios.dat", &e, sizeof(e), i) && e.activo &&
            strncmp(e.fecha_admision, fecha, 10) == 0) {
            procesados++;
            ingresos += e.costo_envio;
            if (e.estado_actual == 4) entregados++;
            if (e.estado_actual == 5 || e.estado_actual == 6) incidencias++;
        }
    }
    fprintf(f, "Guias procesadas: %d\nEntregadas: %d\nIncidencias: %d\nIngresos brutos: L %.2f\n",
            procesados, entregados, incidencias, ingresos);
    if (fclose(f) != 0) return 0;

    memset(&l, 0, sizeof(l));
    strncpy(l.fecha_corte, fecha, sizeof(l.fecha_corte) - 1);
    l.total_envios_procesados = procesados;
    l.total_entregados = entregados;
    l.total_incidencias = incidencias;
    l.ingresos_brutos = ingresos;
    l.ingreso_neto = ingresos;
    u = auth_sesion_actual();
    l.id_usuario_cierre = u->id_usuario;
    l.id_liquidacion = pers_cargar_liquidaciones() + 1;
    strcpy(l.observaciones, "Cierre diario global");
    if (!pers_escribir("data/liquidaciones.dat", &l, sizeof(l))) return 0;
    auditoria_registrar("generar reporte", ruta);
    return 1;
}

static void mostrar_reporte(const char *nombre) {
    char ruta[220], lineas[100][256], buffer[256];
    FILE *f;
    WINDOW *visor;
    int total = 0, inicio = 0, i, tecla;
    snprintf(ruta, sizeof(ruta), "reportes/%s", nombre);
    f = fopen(ruta, "r");
    if (!f) return;
    auditoria_registrar("consultar reporte", ruta);
    while (total < 100 && fgets(buffer, sizeof(buffer), f))
        snprintf(lineas[total++], sizeof(lineas[0]), "%s", buffer);
    fclose(f);
    visor = newwin(LINES - 2, COLS - 2, 1, 1);
    if (!visor) return;
    keypad(visor, TRUE);
    for (;;) {
        int alto = getmaxy(visor);
        werase(visor);
        ui_marco(visor, "VISOR DE REPORTES");
        mvwprintw(visor, 2, 3, "Archivo: %s", ruta);
        for (i = 0; i < alto - 6 && inicio + i < total; i++)
            mvwprintw(visor, 4 + i, 3, "%.*s", getmaxx(visor) - 7, lineas[inicio + i]);
        mvwprintw(visor, alto - 2, 3, "[ARRIBA/ABAJO] Desplazar  [ESC] Volver");
        wrefresh(visor);
        tecla = wgetch(visor);
        if (tecla == 27) break;
        if (tecla == KEY_UP && inicio > 0) inicio--;
        if (tecla == KEY_DOWN && inicio + alto - 6 < total) inicio++;
        if (tecla == KEY_NPAGE && inicio + alto - 6 < total) inicio += alto - 6;
        if (tecla == KEY_PPAGE) { inicio -= alto - 6; if (inicio < 0) inicio = 0; }
    }
    delwin(visor);
}

static void seleccionar_reporte(void) {
    DIR *dir = opendir("reportes");
    struct dirent *entrada;
    char nombres[100][128], tmp[25] = "";
    int total = 0, i, seleccion;
    WINDOW *form = ui_pantalla_formulario("REPORTES DISPONIBLES", "Los cierres se guardan en la carpeta reportes/");
    if (!form) {
        if (dir) closedir(dir);
        return;
    }
    if (!dir) {
        ui_esperar(form, "No se pudo abrir la carpeta reportes.");
        delwin(form);
        return;
    }
    while ((entrada = readdir(dir)) != NULL && total < 100) {
        size_t largo = strlen(entrada->d_name);
        if (largo < sizeof(nombres[0]) &&
            strncmp(entrada->d_name, "cierre_", 7) == 0 &&
            largo > 11 && strcmp(entrada->d_name + largo - 4, ".txt") == 0) {
            memcpy(nombres[total], entrada->d_name, largo + 1);
            total++;
        }
    }
    closedir(dir);
    if (total == 0) {
        ui_esperar(form, "Aun no hay reportes. Genere un cierre diario primero.");
        delwin(form);
        return;
    }
    for (i = 0; i < total && i < getmaxy(form) - 10; i++)
        mvwprintw(form, 5 + i, 3, "%2d. %s", i + 1, nombres[i]);
    mvwprintw(form, getmaxy(form) - 5, 3, "Numero de reporte para abrir (0 cancela):");
    leer_cadena_segura(form, getmaxy(form) - 5, 45, tmp, sizeof(tmp), VAL_NUMERICO);
    seleccion = tmp[0] ? atoi(tmp) : 0;
    delwin(form);
    if (seleccion > 0 && seleccion <= total) mostrar_reporte(nombres[seleccion - 1]);
}

void mod_reportes_menu(void) {
    WINDOW *win = newwin(LINES - 2, COLS - 2, 1, 1);
    if (!win) return;
    keypad(win, TRUE);
    for (;;) {
        werase(win);
        ui_marco(win, "LIQUIDACION Y REPORTES");
        ui_encabezado(win, "Informacion operativa", "Los reportes de cierre quedan disponibles para consulta posterior");
        mvwprintw(win, 4, 3, "[1] Generar cierre diario");
        mvwprintw(win, 5, 3, "[2] Guias por estado");
        mvwprintw(win, 6, 3, "[3] Ranking de clientes");
        mvwprintw(win, 7, 3, "[4] Volumen por sucursal");
        mvwprintw(win, 8, 3, "[5] Abrir reporte generado");
        mvwprintw(win, 10, 3, "[ESC] Volver");
        wrefresh(win);
        {
            int c = wgetch(win);
            if (c == 27) break;
            if (c == '1') {
                WINDOW *form = ui_pantalla_formulario("GENERAR CIERRE DIARIO", "Fecha con formato YYYY-MM-DD");
                if (form) {
                    char fecha[12] = "";
                    char archivo[128] = "";
                    int generado;
                    mvwprintw(form, 7, 3, "Fecha del cierre:");
                    leer_cadena_segura(form, 7, 22, fecha, sizeof(fecha), VAL_ALFANUMERICO);
                    generado = reportes_exportar_cierre_diario(fecha);
                    if (generado) {
                        snprintf(archivo, sizeof(archivo), "reportes/cierre_%s.txt", fecha);
                        mvwprintw(form, 10, 3, "Reporte generado: %s", archivo);
                        ui_esperar(form, "Presione una tecla para abrirlo ahora.");
                    } else ui_esperar(form, "No se genero: use una fecha valida y verifique permisos de escritura.");
                    delwin(form);
                    touchwin(win);
                    if (generado) mostrar_reporte(strrchr(archivo, '/') + 1);
                }
            } else if (c == '2') {
                int estados[7] = {0}, i, n = pers_cargar_envios();
                for (i = 0; i < n; i++) {
                    Envio e;
                    if (pers_leer("data/envios.dat", &e, sizeof(e), i) && e.activo &&
                        e.estado_actual >= 1 && e.estado_actual <= 6) estados[e.estado_actual]++;
                }
                mvwprintw(win, 13, 3, "Almacen: %d | En ruta: %d | Destino: %d | Entregado: %d | Incidencia: %d | Devuelto: %d",
                          estados[1], estados[2], estados[3], estados[4], estados[5], estados[6]);
                ui_esperar(win, "Presione una tecla para continuar.");
            } else if (c == '3') {
                int i, n = pers_cargar_clientes(), fila = 13;
                for (i = 0; i < n && fila < getmaxy(win) - 3; i++) {
                    Cliente cliente;
                    if (pers_leer("data/clientes.dat", &cliente, sizeof(cliente), i) && cliente.activo) {
                        int j, envios = 0, m = pers_cargar_envios();
                        for (j = 0; j < m; j++) {
                            Envio e;
                            if (pers_leer("data/envios.dat", &e, sizeof(e), j) && e.activo &&
                                e.id_remitente == cliente.id_cliente) envios++;
                        }
                        mvwprintw(win, fila++, 3, "%d | %s | %d envios", cliente.id_cliente, cliente.nombre_completo, envios);
                    }
                }
                ui_esperar(win, "Presione una tecla para continuar.");
            } else if (c == '4') {
                int i, n = pers_cargar_sucursales(), fila = 13;
                for (i = 0; i < n && fila < getmaxy(win) - 3; i++) {
                    Sucursal sucursal;
                    if (pers_leer("data/sucursales.dat", &sucursal, sizeof(sucursal), i) && sucursal.activo) {
                        int j, volumen = 0, m = pers_cargar_envios();
                        for (j = 0; j < m; j++) {
                            Envio e;
                            if (pers_leer("data/envios.dat", &e, sizeof(e), j) && e.activo &&
                                (e.id_sucursal_origen == sucursal.id_sucursal ||
                                 e.id_sucursal_destino == sucursal.id_sucursal)) volumen++;
                        }
                        mvwprintw(win, fila++, 3, "%d | %s | %d movimientos",
                                  sucursal.id_sucursal, sucursal.nombre_sucursal, volumen);
                    }
                }
                ui_esperar(win, "Presione una tecla para continuar.");
            } else if (c == '5') seleccionar_reporte();
        }
    }
    delwin(win);
}
