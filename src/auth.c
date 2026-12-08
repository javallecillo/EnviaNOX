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
    if (pers_contar("data/roles.dat", sizeof(RolSistema)) == 0) {
        RolSistema admin, operador;
        memset(&admin, 0, sizeof(admin));
        admin.id_rol = 1;
        strcpy(admin.nombre, "Administrador");
        admin.permisos = PERM_TODOS;
        admin.activo = 1;
        memset(&operador, 0, sizeof(operador));
        operador.id_rol = 2;
        strcpy(operador.nombre, "Operador");
        operador.permisos = PERM_VER | PERM_CREAR | PERM_EDITAR | PERM_ESTADO | PERM_REPORTES;
        operador.activo = 1;
        pers_escribir("data/roles.dat", &admin, sizeof(admin));
        pers_escribir("data/roles.dat", &operador, sizeof(operador));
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

int auth_tiene_permiso(unsigned int permiso) {
    int i, n = pers_contar("data/roles.dat", sizeof(RolSistema));
    RolSistema rol;
    if (sesion_actual.rol == 1) return 1;
    for (i = 0; i < n; i++) {
        if (pers_leer("data/roles.dat", &rol, sizeof(rol), i) &&
            rol.id_rol == sesion_actual.rol && rol.activo)
            return (rol.permisos & permiso) == permiso;
    }
    return 0;
}

int auth_es_admin(void) { return auth_tiene_permiso(PERM_ADMIN); }

int auth_autorizar_admin(const char *accion) {
    WINDOW *form;
    char username[25] = "", password[25] = "";
    int i, n, autorizado = 0;
    if (auth_es_admin()) return 1;
    form = ui_pantalla_formulario("AUTORIZACION ADMINISTRATIVA", "Un administrador debe autorizar esta accion");
    if (!form) return 0;
    mvwprintw(form, 6, 3, "Usuario administrador:");
    leer_cadena_segura(form, 6, 27, username, sizeof(username), VAL_ALFANUMERICO);
    mvwprintw(form, 8, 3, "Contrasena:");
    leer_cadena_segura(form, 8, 27, password, sizeof(password), VAL_PASSWORD);
    if (!ui_formulario_cancelado()) {
        n = pers_cargar_usuarios();
        for (i = 0; i < n; i++) {
            Usuario usuario;
            if (pers_leer("data/usuarios.dat", &usuario, sizeof(usuario), i) &&
                usuario.activo && usuario.rol == 1 &&
                strcmp(usuario.username, username) == 0 &&
                strcmp(usuario.password, password) == 0) {
                autorizado = 1;
                break;
            }
        }
    }
    if (autorizado) {
        char detalle[96];
        snprintf(detalle, sizeof(detalle), "autorizacion para %s", accion ? accion : "accion protegida");
        auditoria_registrar("autorizacion administrativa", detalle);
        ui_esperar(form, "Accion autorizada.");
    } else {
        ui_esperar(form, "Acceso denegado; credenciales administrativas invalidas.");
    }
    delwin(form);
    return autorizado;
}
