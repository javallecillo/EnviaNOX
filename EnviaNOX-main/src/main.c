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
    mvwprintw(ayuda, 10, 3, "Los reportes se guardan en reportes/ y se pueden consultar");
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
    if (LINES < 31 || COLS < 80) {
        endwin();
        fprintf(stderr, "EnviaNOX requiere una terminal de al menos 80x31.\n");
        return 1;
    }

    Usuario sesion;
    if (!auth_login(&sesion)) {
        ui_finalizar();
        return 0;
    }

    for (;;) {
        int c;
        int menu_x = COLS / 2 - 3;
        WINDOW *panel;
        clear();
        ui_titulo("ENVIANOX  |  GESTION LOGISTICA");
        panel = newwin(LINES - 8, COLS - 6, 4, 3);
        if (!panel) {
            endwin();
            fprintf(stderr, "No se pudo crear el panel principal.\n");
            return 1;
        }
        keypad(panel, TRUE);
        ui_marco(panel, "CENTRO DE OPERACIONES");
        ui_encabezado(panel, "Panel de gestion", "Flechas + ENTER o numero directo. Use ? para ayuda.");
        mvwprintw(panel, 4, 3, "Usuario: %-28.28s Rol: %s", sesion.nombre_completo,
                  sesion.rol == 1 ? "Administrador" : "Operador");
        wattron(panel, COLOR_PAIR(3) | A_BOLD);
        mvwprintw(panel, 6, 3, "OPERACIONES");
        wattroff(panel, COLOR_PAIR(3) | A_BOLD);
        if (seleccion == 0) wattron(panel, COLOR_PAIR(4) | A_BOLD);
        mvwprintw(panel, 7, 4, "[1] Clientes");
        if (seleccion == 0) wattroff(panel, COLOR_PAIR(4) | A_BOLD);
        if (seleccion == 1) wattron(panel, COLOR_PAIR(4) | A_BOLD);
        mvwprintw(panel, 8, 4, "[2] Admision de envios");
        if (seleccion == 1) wattroff(panel, COLOR_PAIR(4) | A_BOLD);
        if (seleccion == 2) wattron(panel, COLOR_PAIR(4) | A_BOLD);
        mvwprintw(panel, 9, 4, "[3] Flota y repartidores");
        if (seleccion == 2) wattroff(panel, COLOR_PAIR(4) | A_BOLD);
        if (seleccion == 3) wattron(panel, COLOR_PAIR(4) | A_BOLD);
        mvwprintw(panel, 10, 4, "[4] Asignacion y rutas");
        if (seleccion == 3) wattroff(panel, COLOR_PAIR(4) | A_BOLD);
        if (seleccion == 4) wattron(panel, COLOR_PAIR(4) | A_BOLD);
        mvwprintw(panel, 11, 4, "[5] Trazabilidad");
        if (seleccion == 4) wattroff(panel, COLOR_PAIR(4) | A_BOLD);
        if (seleccion == 5) wattron(panel, COLOR_PAIR(4) | A_BOLD);
        mvwprintw(panel, 12, 4, "[6] Sucursales");
        if (seleccion == 5) wattroff(panel, COLOR_PAIR(4) | A_BOLD);
        if (seleccion == 6) wattron(panel, COLOR_PAIR(4) | A_BOLD);
        mvwprintw(panel, 13, 4, "[7] Reportes y liquidacion");
        if (seleccion == 6) wattroff(panel, COLOR_PAIR(4) | A_BOLD);
        if (sesion.rol == 1) {
            wattron(panel, COLOR_PAIR(3) | A_BOLD);
            mvwprintw(panel, 6, menu_x, "ADMINISTRACION");
            wattroff(panel, COLOR_PAIR(3) | A_BOLD);
            if (seleccion == 7) wattron(panel, COLOR_PAIR(4) | A_BOLD);
            mvwprintw(panel, 7, menu_x + 1, "[8] Administrar usuarios");
            if (seleccion == 7) wattroff(panel, COLOR_PAIR(4) | A_BOLD);
            if (seleccion == 8) wattron(panel, COLOR_PAIR(4) | A_BOLD);
            mvwprintw(panel, 8, menu_x + 1, "[9] Auditoria");
            if (seleccion == 8) wattroff(panel, COLOR_PAIR(4) | A_BOLD);
        }
        wattron(panel, COLOR_PAIR(7));
        mvwprintw(panel, getmaxy(panel) - 3, 3, "Resumen   Envios: %d   Clientes: %d   Sucursales: %d",
                 pers_cargar_envios(), pers_cargar_clientes(), pers_cargar_sucursales());
        wattroff(panel, COLOR_PAIR(7));
        mvprintw(LINES - 3, 3, "Ayuda [?]   |   Cerrar sesion [0 / ESC]");
        wrefresh(panel);
        refresh();
        c = wgetch(panel);
        delwin(panel);
        if (c == KEY_UP) {
            if (seleccion < 7 && seleccion > 0) seleccion--;
            else if (seleccion == 8) seleccion = 7;
            continue;
        }
        if (c == KEY_DOWN) {
            if (seleccion < 6) seleccion++;
            else if (seleccion == 7) seleccion = 8;
            continue;
        }
        if (c == KEY_LEFT && sesion.rol == 1 && seleccion >= 7) {
            seleccion = seleccion == 7 ? 0 : 1;
            continue;
        }
        if (c == KEY_RIGHT && sesion.rol == 1 && seleccion <= 1) {
            seleccion = seleccion == 0 ? 7 : 8;
            continue;
        }
        if (c == '\n' || c == KEY_ENTER) c = '1' + seleccion;
        if (c == '1') { auditoria_registrar("navegacion", "clientes"); mod_clientes_menu(); }
        else if (c == '2') { auditoria_registrar("navegacion", "admision de envios"); mod_envios_menu(); }
        else if (c == '3') { auditoria_registrar("navegacion", "flota y repartidores"); mod_flota_menu(); }
        else if (c == '4') { auditoria_registrar("navegacion", "asignacion y enrutamiento"); mod_despachos_menu(); }
        else if (c == '5') { auditoria_registrar("navegacion", "trazabilidad"); mod_trazabilidad_menu(); }
        else if (c == '6') { auditoria_registrar("navegacion", "sucursales"); mod_sucursales_menu(); }
        else if (c == '7') { auditoria_registrar("navegacion", "reportes y liquidacion"); mod_reportes_menu(); }
        else if (c == '8' && sesion.rol == 1) { auditoria_registrar("navegacion", "administracion de usuarios"); mod_usuarios_menu(); }
        else if (c == '9' && sesion.rol == 1) { auditoria_registrar("navegacion", "auditoria"); mod_auditoria_menu(); }
        else if (c == '?') mostrar_ayuda();
        else if (c == '0' || c == 27) {
            auditoria_registrar("cierre de sesion", "salida solicitada");
            break;
        }
    }
    ui_finalizar();
    return 0;
}
