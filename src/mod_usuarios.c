#include "mod_usuarios.h"
#include "auth.h"
#include "auditoria.h"
#include "persistencia.h"
#include "ui_ncurses.h"
#include <stdlib.h>
#include <string.h>

static void usuario_nuevo_formulario(void) {
    WINDOW *form = ui_pantalla_formulario("CREAR USUARIO", "ESC en un campo cancela su contenido; ENTER avanza");
    Usuario usuario;
    char tmp[25] = "";
    if (!form) return;
    memset(&usuario, 0, sizeof(usuario));
    mvwprintw(form, 5, 3, "Nombre de acceso:");
    leer_cadena_segura(form, 5, 22, usuario.username, sizeof(usuario.username), VAL_ALFANUMERICO);
    mvwprintw(form, 7, 3, "Contrasena:");
    leer_cadena_segura(form, 7, 22, usuario.password, sizeof(usuario.password), VAL_PASSWORD);
    mvwprintw(form, 9, 3, "Nombre completo:");
    leer_cadena_segura(form, 9, 22, usuario.nombre_completo, sizeof(usuario.nombre_completo), VAL_ALFANUMERICO);
    mvwprintw(form, 11, 3, "Rol (1 administrador / 2 operador):");
    leer_cadena_segura(form, 11, 39, tmp, sizeof(tmp), VAL_NUMERICO);
    usuario.rol = tmp[0] == '1' ? 1 : 2;
    tmp[0] = '\0';
    mvwprintw(form, 13, 3, "Sucursal asignada ID (0 ninguna):");
    leer_cadena_segura(form, 13, 38, tmp, sizeof(tmp), VAL_NUMERICO);
    usuario.id_sucursal_asignada = tmp[0] ? atoi(tmp) : 0;
    usuario.id_usuario = pers_cargar_usuarios() + 1;
    usuario.activo = 1;
    if (!usuario.username[0] || !usuario.password[0] || !usuario.nombre_completo[0]) {
        ui_esperar(form, "No se guardo: usuario, contrasena y nombre son obligatorios.");
    } else {
        int i, n = pers_cargar_usuarios(), duplicado = 0;
        for (i = 0; i < n; i++) {
            Usuario existente;
            if (pers_leer("data/usuarios.dat", &existente, sizeof(existente), i) &&
                existente.activo && strcmp(existente.username, usuario.username) == 0) {
                duplicado = 1;
                break;
            }
        }
        if (duplicado) {
            ui_esperar(form, "Ese nombre de usuario ya esta en uso.");
        } else if (usuario.id_sucursal_asignada &&
                   !pers_buscar_sucursal_id(usuario.id_sucursal_asignada, &(Sucursal){0})) {
            ui_esperar(form, "La sucursal indicada no existe o esta inactiva.");
        } else if (pers_escribir("data/usuarios.dat", &usuario, sizeof(usuario))) {
            auditoria_registrar("crear usuario", usuario.username);
            ui_esperar(form, "Usuario creado correctamente.");
        } else ui_esperar(form, "No se pudo guardar el usuario.");
    }
    delwin(form);
}

static void usuario_baja_formulario(void) {
    WINDOW *form = ui_pantalla_formulario("DESACTIVAR USUARIO", "Esta accion conserva el historial y bloquea futuros accesos");
    char tmp[25] = "";
    if (!form) return;
    mvwprintw(form, 6, 3, "ID de usuario:");
    leer_cadena_segura(form, 6, 19, tmp, sizeof(tmp), VAL_NUMERICO);
    if (tmp[0]) {
        int i, n = pers_cargar_usuarios(), id = atoi(tmp), encontrado = 0;
        for (i = 0; i < n; i++) {
            Usuario usuario;
            if (pers_leer("data/usuarios.dat", &usuario, sizeof(usuario), i) &&
                usuario.id_usuario == id && usuario.activo) {
                if (usuario.id_usuario == auth_sesion_actual()->id_usuario) {
                    ui_esperar(form, "No puedes desactivar tu propio usuario durante la sesion.");
                } else {
                    usuario.activo = 0;
                    if (pers_reemplazar("data/usuarios.dat", &usuario, sizeof(usuario), i)) {
                        auditoria_registrar("desactivar usuario", usuario.username);
                        ui_esperar(form, "Usuario desactivado.");
                    } else ui_esperar(form, "No se pudo actualizar el usuario.");
                }
                encontrado = 1;
                break;
            }
        }
        if (!encontrado) ui_esperar(form, "No se encontro un usuario activo con ese ID.");
    }
    delwin(form);
}

void mod_usuarios_menu(void) {
    WINDOW *win;
    if (!auth_es_admin()) return;
    win = newwin(LINES - 2, COLS - 2, 1, 1);
    if (!win) return;
    keypad(win, TRUE);
    for (;;) {
        int i, n = pers_cargar_usuarios(), fila = 6, tecla;
        werase(win);
        ui_marco(win, "ADMINISTRACION DE USUARIOS");
        ui_encabezado(win, "Cuentas del sistema", "Las contrasenas nunca se muestran en este listado");
        mvwprintw(win, 4, 3, "[N] Crear usuario   [X] Desactivar   [ESC] Volver");
        mvwprintw(win, 5, 3, "ID  USUARIO                   NOMBRE                           ROL             ESTADO");
        for (i = 0; i < n && fila < getmaxy(win) - 3; i++) {
            Usuario usuario;
            if (pers_leer("data/usuarios.dat", &usuario, sizeof(usuario), i))
                mvwprintw(win, fila++, 3, "%-3d %-25.25s %-32.32s %-15s %s",
                          usuario.id_usuario, usuario.username, usuario.nombre_completo,
                          usuario.rol == 1 ? "Administrador" : "Operador",
                          usuario.activo ? "Activo" : "Inactivo");
        }
        wrefresh(win);
        tecla = wgetch(win);
        if (tecla == 27) break;
        if (tecla == 'n' || tecla == 'N') usuario_nuevo_formulario();
        if (tecla == 'x' || tecla == 'X') usuario_baja_formulario();
        touchwin(win);
    }
    delwin(win);
}
