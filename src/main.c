#include "ui_ncurses.h"
#include "auth.h"
#include "persistencia.h"
#include "mod_clientes.h"
#include "mod_envios.h"
#include "mod_flota.h"
#include "mod_despachos.h"
#include "mod_trazabilidad.h"
#include "mod_sucursales.h"
#include "mod_reportes.h"
#include "mod_usuarios.h"
#include "auditoria.h"
#include <stdio.h>

static void mostrar_ayuda(void) {
    WINDOW *ayuda = newwin(15, 64, (LINES - 15) / 2, (COLS - 64) / 2);
    if (!ayuda) return;
    ui_marco(ayuda, "AYUDA RAPIDA");
    mvwprintw(ayuda, 2, 3, "Use flechas y ENTER para navegar, o numeros para abrir.");
    mvwprintw(ayuda, 4, 3, "Dentro de un modulo, N crea un registro y ESC vuelve.");
    mvwprintw(ayuda, 6, 3, "Los formularios aparecen en una pantalla independiente.");
    mvwprintw(ayuda, 8, 3, "Las acciones de cuenta y navegacion quedan auditadas.");
    mvwprintw(ayuda, 10, 3, "Los reportes se guardan echn reportes/ y se pueden consultar");
    mvwprintw(ayuda, 11, 3, "desde el modulo de reportes.");
    mvwprintw(ayuda, 13, 3, "Presione una tecla para regresar.");
    wrefresh(ayuda);
    wgetch(ayuda);
    delwin(ayuda);
}

int main(void) {
    int seleccion = 0;
    ui_inicializar();
    auth_inicializar();
    if (!ui_esperar_tamano_minimo(80, 31)) {
        ui_finalizar();
        return 0;
    }

    Usuario sesion;
    if (!auth_login(&sesion)) {
        ui_finalizar();
        return 0;
    }

    for (;;) {
        int c;
        int cantidad_opciones = auth_es_admin() ? 9 : 7;
        int alto_panel;
        WINDOW *panel;
        if (!ui_esperar_tamano_minimo(80, 31)) break;
        clear();
        ui_titulo("ENVIANOX  |  GESTION LOGISTICA");
        alto_panel = LINES - 8;
        panel = newwin(alto_panel, COLS - 6, 4, 3);
        if (!panel) {
            endwin();
            fprintf(stderr, "No se pudo crear el panel principal.\n");
            return 1;
        }
        keypad(panel, TRUE);
        ui_marco(panel, "CENTRO DE OPERACIONES");
        ui_encabezado(panel, "Panel de gestion", "ARRIBA/ABAJO + ENTER para navegar. Use ? para ayuda.");
        mvwprintw(panel, 4, 3, "Usuario: %-28.28s Rol: %s", sesion.nombre_completo,
                      auth_es_admin() ? "Administrador" : "Usuario");
        {
            const char *opciones[] = {"Clientes", "Admision de envios", "Flota y repartidores",
                "Asignacion y rutas", "Trazabilidad", "Sucursales", "Reportes y liquidacion",
                "Administrar usuarios", "Auditoria"};
            int i, ancho_menu = 30, inicio_menu = 6;
            mvwvline(panel, inicio_menu - 1, ancho_menu, ACS_VLINE, alto_panel - inicio_menu - 3);
            wattron(panel, COLOR_PAIR(3) | A_BOLD);
            mvwprintw(panel, inicio_menu - 1, 3, "MODULOS");
            wattroff(panel, COLOR_PAIR(3) | A_BOLD);
            for (i = 0; i < cantidad_opciones; i++) {
                if (seleccion == i) wattron(panel, COLOR_PAIR(4) | A_BOLD);
                mvwhline(panel, inicio_menu + i, 2, ' ', ancho_menu - 4);
                mvwprintw(panel, inicio_menu + i, 3, "> [%d] %s", i + 1, opciones[i]);
                if (seleccion == i) wattroff(panel, COLOR_PAIR(4) | A_BOLD);
            }
            wattron(panel, COLOR_PAIR(3) | A_BOLD);
            mvwprintw(panel, inicio_menu, ancho_menu + 4, "RESUMEN OPERATIVO");
            wattroff(panel, COLOR_PAIR(3) | A_BOLD);
            mvwprintw(panel, inicio_menu + 2, ancho_menu + 4, "Envios registrados");
            wattron(panel, COLOR_PAIR(5) | A_BOLD);
            mvwprintw(panel, inicio_menu + 3, ancho_menu + 4, "%d", pers_cargar_envios());
            wattroff(panel, COLOR_PAIR(5) | A_BOLD);
            mvwprintw(panel, inicio_menu + 5, ancho_menu + 4, "Clientes registrados");
            wattron(panel, COLOR_PAIR(5) | A_BOLD);
            mvwprintw(panel, inicio_menu + 6, ancho_menu + 4, "%d", pers_cargar_clientes());
            wattroff(panel, COLOR_PAIR(5) | A_BOLD);
            mvwprintw(panel, inicio_menu + 8, ancho_menu + 4, "Sucursales activas");
            wattron(panel, COLOR_PAIR(5) | A_BOLD);
            mvwprintw(panel, inicio_menu + 9, ancho_menu + 4, "%d", pers_cargar_sucursales());
            wattroff(panel, COLOR_PAIR(5) | A_BOLD);
            mvwprintw(panel, inicio_menu + 12, ancho_menu + 4, "Modulo seleccionado");
            mvwprintw(panel, inicio_menu + 13, ancho_menu + 4, "%s", opciones[seleccion]);
        }
        mvprintw(LINES - 3, 3, "Ayuda [?]   |   Cerrar sesion [0 / ESC]");
        wrefresh(panel);
        refresh();
        c = wgetch(panel);
        delwin(panel);
        if (c == KEY_UP) {
            if (seleccion > 0) seleccion--;
            continue;
        }
        if (c == KEY_DOWN) {
            if (seleccion + 1 < cantidad_opciones) seleccion++;
            continue;
        }
        if (c == '\n' || c == KEY_ENTER) c = '1' + seleccion;
        if (c >= '1' && c <= '7' && !auth_tiene_permiso(PERM_VER)) {
            ui_esperar(stdscr, "Su rol no tiene permiso para consultar modulos.");
            continue;
        }
        if (c == '1') { auditoria_registrar("navegacion", "clientes"); mod_clientes_menu(); }
        else if (c == '2') { auditoria_registrar("navegacion", "admision de envios"); mod_envios_menu(); }
        else if (c == '3') { auditoria_registrar("navegacion", "flota y repartidores"); mod_flota_menu(); }
        else if (c == '4') { auditoria_registrar("navegacion", "asignacion y enrutamiento"); mod_despachos_menu(); }
        else if (c == '5') { auditoria_registrar("navegacion", "trazabilidad"); mod_trazabilidad_menu(); }
        else if (c == '6') { auditoria_registrar("navegacion", "sucursales"); mod_sucursales_menu(); }
        else if (c == '7') { auditoria_registrar("navegacion", "reportes y liquidacion"); mod_reportes_menu(); }
        else if (c == '8' && auth_es_admin()) { auditoria_registrar("navegacion", "administracion de usuarios"); mod_usuarios_menu(); }
        else if (c == '9' && auth_es_admin()) { auditoria_registrar("navegacion", "auditoria"); mod_auditoria_menu(); }
        else if (c == '?') mostrar_ayuda();
        else if (c == '0' || c == 27) {
            auditoria_registrar("cierre de sesion", "salida solicitada");
            ui_esperar(stdscr, "Sesion cerrada. Presione una tecla para iniciar sesion nuevamente.");
            // Limpiar pantalla de fondo y volver a login
            clear();
            refresh();
            if (!auth_login(&sesion)) break;
            seleccion = 0;
        }
    }
    ui_finalizar();
    return 0;
}
