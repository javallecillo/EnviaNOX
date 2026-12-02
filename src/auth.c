#include "auth.h"
#include "persistencia.h"
#include "ui_ncurses.h"
#include "auditoria.h"
#include <string.h>
#include <stdio.h>

static Usuario sesion_actual;

void auth_inicializar(void) {
    pers_ensure_directory("data");
    pers_ensure_directory("reportes");
    if (pers_cargar_usuarios() == 0) {
        Usuario admin;
        memset(&admin, 0, sizeof(admin));
        admin.id_usuario = 1;
        strcpy(admin.username, "admin");
        strcpy(admin.password, "admin123");
        strcpy(admin.nombre_completo, "Administrador");
        admin.rol = 1;
        admin.id_sucursal_asignada = 1;
        admin.activo = 1;
        pers_escribir("data/usuarios.dat", &admin, sizeof(admin));
    }
    if (pers_cargar_sucursales() == 0) {
        Sucursal central;
        memset(&central, 0, sizeof(central));
        central.id_sucursal = 1;
        strcpy(central.codigo_sucursal, "SUC-CEN");
        strcpy(central.nombre_sucursal, "Sucursal Central");
        strcpy(central.ciudad_municipio, "Santa Barbara");
        strcpy(central.direccion, "Centro");
        strcpy(central.telefono, "0000-0000");
        strcpy(central.encargado, "Administrador");
        central.es_centro_acopio = 1;
        central.activo = 1;
        pers_escribir("data/sucursales.dat", &central, sizeof(central));
    }
}

int auth_login(Usuario *sesion) {
    char user[25] = "";
    char pass[25] = "";
    WINDOW *login = newwin(12, 60, (LINES - 12) / 2, (COLS - 60) / 2);
    int intento;
    keypad(login, TRUE);
    for (intento = 1; intento <= 3; intento++) {
        werase(login);
        ui_marco(login, "INICIO DE SESION - ENVIANOX");
        ui_encabezado(login, "Acceso al sistema", "Ingrese las credenciales asignadas por el administrador");
        mvwprintw(login, 5, 3, "Usuario:");
        mvwprintw(login, 7, 3, "Contrasena:");
        mvwprintw(login, 9, 3, "Intentos disponibles: %d", 4 - intento);
        leer_cadena_segura(login, 5, 12, user, sizeof(user), VAL_ALFANUMERICO);
        leer_cadena_segura(login, 7, 16, pass, sizeof(pass), VAL_PASSWORD);

        int i, n = pers_cargar_usuarios();
        for (i = 0; i < n; i++) {
            Usuario u;
            if (pers_leer("data/usuarios.dat", &u, sizeof(u), i) &&
                u.activo && strcmp(u.username, user) == 0 && strcmp(u.password, pass) == 0) {
                sesion_actual = u;
                if (sesion) *sesion = u;
                auditoria_registrar("inicio de sesion", "acceso correcto");
                delwin(login);
                return 1;
            }
        }
        wattron(login, COLOR_PAIR(6) | A_BOLD);
        mvwprintw(login, 10, 3, "Usuario o contrasena incorrectos.");
        wattroff(login, COLOR_PAIR(6) | A_BOLD);
        if (intento < 3) mvwprintw(login, 11, 3, "Presione una tecla para volver a intentar.");
        else mvwprintw(login, 11, 3, "Acceso bloqueado por esta sesion. Presione una tecla.");
        wrefresh(login);
        wgetch(login);
        memset(pass, 0, sizeof(pass));
        memset(user, 0, sizeof(user));
    }
    delwin(login);
    return 0;
}

Usuario *auth_sesion_actual(void) { return &sesion_actual; }
int auth_es_admin(void) { return sesion_actual.rol == 1; }
