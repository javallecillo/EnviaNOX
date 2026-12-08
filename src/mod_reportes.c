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
#include <time.h>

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

static const char *estado_envio_nombre(int estado) {
    static const char *nombres[] = {"Desconocido", "Almacen", "En ruta", "Destino", "Entregado", "Incidencia", "Devuelto"};
    return estado >= 1 && estado <= 6 ? nombres[estado] : nombres[0];
}

static int envio_coincide_filtros(const Envio *envio, int estado, const char *desde, const char *hasta) {
    if (!envio->activo || (estado && envio->estado_actual != estado)) return 0;
    if (desde[0] && strncmp(envio->fecha_admision, desde, 10) < 0) return 0;
    if (hasta[0] && strncmp(envio->fecha_admision, hasta, 10) > 0) return 0;
    return 1;
}

static void envio_nombre_cliente(int id, char *nombre, size_t capacidad) {
    Cliente cliente;
    if (pers_buscar_cliente_id(id, &cliente)) snprintf(nombre, capacidad, "%s", cliente.nombre_completo);
    else snprintf(nombre, capacidad, "Cliente %d", id);
}

static int reporte_envios_exportar(int estado, const char *desde, const char *hasta) {
    time_t ahora = time(NULL);
    struct tm *local = localtime(&ahora);
    char ruta[180];
    FILE *f;
    int i, n = pers_cargar_envios(), coincidencias = 0;
    float total_costos = 0;
    if (!local) return 0;
    snprintf(ruta, sizeof(ruta), "reportes/guias_%04d%02d%02d_%02d%02d%02d.txt",
             local->tm_year + 1900, local->tm_mon + 1, local->tm_mday,
             local->tm_hour, local->tm_min, local->tm_sec);
    f = fopen(ruta, "w");
    if (!f) return 0;
    fprintf(f, "GUIAS POR ESTADO Y PERIODO\nEstado: %s\nDesde: %s\nHasta: %s\n\n",
            estado ? estado_envio_nombre(estado) : "Todos",
            desde[0] ? desde : "inicio", hasta[0] ? hasta : "hoy");
    fprintf(f, "GUIA              FECHA ADMISION      ESTADO       COSTO     REMITENTE -> DESTINATARIO\n");
    for (i = 0; i < n; i++) {
        Envio envio;
        if (pers_leer("data/envios.dat", &envio, sizeof(envio), i) &&
            envio_coincide_filtros(&envio, estado, desde, hasta)) {
            char remitente[70], destinatario[70];
            envio_nombre_cliente(envio.id_remitente, remitente, sizeof(remitente));
            envio_nombre_cliente(envio.id_destinatario, destinatario, sizeof(destinatario));
            fprintf(f, "%-17.17s %-19.19s %-12s L %8.2f %s -> %s\n", envio.codigo_guia,
                    envio.fecha_admision, estado_envio_nombre(envio.estado_actual), envio.costo_envio,
                    remitente, destinatario);
            coincidencias++;
            total_costos += envio.costo_envio;
        }
    }
    fprintf(f, "\nGuias: %d\nCostos acumulados: L %.2f\n", coincidencias, total_costos);
    if (fclose(f) != 0) return 0;
    auditoria_registrar("exportar reporte de guias", ruta);
    return 1;
}

static void reporte_envios_filtrado(void) {
    WINDOW *form = ui_pantalla_formulario("GUIAS POR ESTADO Y PERIODO", "Consulte guias, remitentes, destinatarios y costos");
    char tmp[25] = "", desde[12] = "", hasta[12] = "", exportar[4] = "";
    int estado, i, n, coincidencias = 0, inicio = 0, tecla;
    float total_costos = 0;
    WINDOW *vista;
    if (!form) return;
    mvwprintw(form, 6, 3, "Estado (0 todos, 1-6 por estado):");
    leer_cadena_segura(form, 6, 38, tmp, sizeof(tmp), VAL_NUMERICO);
    mvwprintw(form, 7, 3, "1 Almacen  2 En ruta  3 Destino  4 Entregado  5 Incidencia  6 Devuelto");
    mvwprintw(form, 8, 3, "Desde YYYY-MM-DD (vacio sin limite):");
    leer_cadena_segura(form, 8, 41, desde, sizeof(desde), VAL_ALFANUMERICO);
    mvwprintw(form, 10, 3, "Hasta YYYY-MM-DD (vacio sin limite):");
    leer_cadena_segura(form, 10, 41, hasta, sizeof(hasta), VAL_ALFANUMERICO);
    mvwprintw(form, 12, 3, "Guardar reporte (1 si / 0 no):");
    leer_cadena_segura(form, 12, 34, exportar, sizeof(exportar), VAL_NUMERICO);
    estado = tmp[0] ? atoi(tmp) : 0;
    if (ui_formulario_cancelado()) {
        ui_esperar(form, "Consulta cancelada.");
        delwin(form);
        return;
    }
    if (estado < 0 || estado > 6 || (desde[0] && !fecha_valida(desde)) ||
        (hasta[0] && !fecha_valida(hasta)) || (desde[0] && hasta[0] && strcmp(desde, hasta) > 0) ||
        (exportar[0] && ((exportar[0] != '0' && exportar[0] != '1') || exportar[1]))) {
        ui_esperar(form, "Revise estado, fechas y opcion de exportacion.");
        delwin(form);
        return;
    }
    if (exportar[0] == '1' && !reporte_envios_exportar(estado, desde, hasta)) {
        ui_esperar(form, "No se pudo exportar la consulta.");
        delwin(form);
        return;
    }
    if (exportar[0] == '1') ui_esperar(form, "Consulta exportada en la carpeta reportes/.");
    delwin(form);
    vista = newwin(LINES - 2, COLS - 2, 1, 1);
    if (!vista) return;
    keypad(vista, TRUE);
    n = pers_cargar_envios();
    for (i = 0; i < n; i++) {
        Envio envio;
        if (pers_leer("data/envios.dat", &envio, sizeof(envio), i) && envio_coincide_filtros(&envio, estado, desde, hasta)) {
            coincidencias++;
            total_costos += envio.costo_envio;
        }
    }
    for (;;) {
        int alto = getmaxy(vista), visibles = 0, omitidos = 0, fila = 7;
        werase(vista);
        ui_marco(vista, "RESULTADO DE CONSULTA DE ENVIOS");
        mvwprintw(vista, 2, 3, "Estado: %s | Periodo: %s a %s", estado ? estado_envio_nombre(estado) : "Todos",
                  desde[0] ? desde : "inicio", hasta[0] ? hasta : "hoy");
        mvwprintw(vista, 3, 3, "Guias: %d | Costos acumulados: L %.2f", coincidencias, total_costos);
        mvwprintw(vista, 5, 3, "GUIA");mvwprintw(vista, 5, 20, "FECHA");
        mvwprintw(vista, 5, 32, "ESTADO");mvwprintw(vista, 5, 43, "REMITENTE");
        mvwprintw(vista, 5, 55, "DESTINO");mvwprintw(vista, 5, 67, "COSTO L");
        for (i = 0; i < n && fila < alto - 3; i++) {
            Envio envio;
            if (!pers_leer("data/envios.dat", &envio, sizeof(envio), i) || !envio_coincide_filtros(&envio, estado, desde, hasta)) continue;
            if (omitidos++ < inicio) continue;
            {
                char remitente[70], destinatario[70];
                envio_nombre_cliente(envio.id_remitente, remitente, sizeof(remitente));
                envio_nombre_cliente(envio.id_destinatario, destinatario, sizeof(destinatario));
                mvwprintw(vista, fila, 3, "%-15.15s", envio.codigo_guia);
                mvwprintw(vista, fila, 20, "%-10.10s", envio.fecha_admision);
                mvwprintw(vista, fila, 32, "%-9.9s", estado_envio_nombre(envio.estado_actual));
                mvwprintw(vista, fila, 43, "%-10.10s", remitente);
                mvwprintw(vista, fila, 55, "%-10.10s", destinatario);
                mvwprintw(vista, fila, 67, "%7.2f", envio.costo_envio);
                fila++;
            }
            visibles++;
        }
            {const int separadores[]={19,31,42,54,66};ui_tabla_separadores(vista,5,alto-3,2,getmaxx(vista)-3,separadores,5);}
        if (!coincidencias) mvwprintw(vista, 7, 3, "No hay guias para los filtros seleccionados.");
        mvwprintw(vista, alto - 2, 3, "[ARRIBA/ABAJO] Desplazar  [ESC] Volver");
        wrefresh(vista);
        tecla = wgetch(vista);
        if (tecla == 27) break;
        if (tecla == KEY_UP && inicio > 0) inicio--;
        if (tecla == KEY_DOWN && inicio + visibles < coincidencias) inicio++;
        if (tecla == KEY_NPAGE && inicio + visibles < coincidencias) inicio += visibles;
        if (tecla == KEY_PPAGE) { inicio -= visibles; if (inicio < 0) inicio = 0; }
    }
    delwin(vista);
}

void mod_reportes_menu(void) {
    WINDOW *win = newwin(LINES - 2, COLS - 2, 1, 1);
    if (!win) return;
    keypad(win, TRUE);
    if (!auth_tiene_permiso(PERM_REPORTES)) {
        ui_esperar(win, "Su rol no tiene permiso para consultar reportes.");
        delwin(win);
        return;
    }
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
                    leer_cadena_obligatoria(form, 7, 22, fecha, sizeof(fecha), VAL_ALFANUMERICO);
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
                reporte_envios_filtrado();
                touchwin(win);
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
