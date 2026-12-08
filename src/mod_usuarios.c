#include "mod_usuarios.h"
#include "auth.h"
#include "auditoria.h"
#include "persistencia.h"
#include "ui_ncurses.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int rol_buscar(int id, RolSistema *rol, int *indice) {
    int i, n = pers_contar("data/roles.dat", sizeof(RolSistema));
    for (i = 0; i < n; i++) {
        if (pers_leer("data/roles.dat", rol, sizeof(*rol), i) && rol->id_rol == id && rol->activo) {
            if (indice) *indice = i;
            return 1;
        }
    }
    return 0;
}

static int seleccionar_rol_activo(void) {
    char textos[128][96];
    const char *opciones[128];
    int valores[128], i, n = pers_contar("data/roles.dat", sizeof(RolSistema)), cantidad = 0;
    RolSistema rol;
    for (i = 0; i < n && cantidad < 128; i++) {
        if (pers_leer("data/roles.dat", &rol, sizeof(rol), i) && rol.activo) {
            snprintf(textos[cantidad], sizeof(textos[cantidad]), "%d | %s", rol.id_rol, rol.nombre);
            opciones[cantidad] = textos[cantidad];
            valores[cantidad++] = rol.id_rol;
        }
    }
    return ui_seleccionar_opcion("SELECCIONAR ROL", opciones, valores, cantidad);
}

static int seleccionar_sucursal_usuario(void) {
    char textos[256][96];
    const char *opciones[256];
    int valores[256], i, n = pers_cargar_sucursales(), cantidad = 1;
    Sucursal sucursal;
    snprintf(textos[0], sizeof(textos[0]), "0 | Sin sucursal asignada");
    opciones[0] = textos[0];
    valores[0] = 0;
    for (i = 0; i < n && cantidad < 256; i++) {
        if (pers_leer("data/sucursales.dat", &sucursal, sizeof(sucursal), i) && sucursal.activo) {
            snprintf(textos[cantidad], sizeof(textos[cantidad]), "%d | %.50s | %.28s",
                     sucursal.id_sucursal, sucursal.nombre_sucursal, sucursal.ciudad_municipio);
            opciones[cantidad] = textos[cantidad];
            valores[cantidad++] = sucursal.id_sucursal;
        }
    }
    return ui_seleccionar_opcion("SELECCIONAR SUCURSAL", opciones, valores, cantidad);
}

static void usuario_nuevo_formulario(void) {
    WINDOW *form = ui_pantalla_formulario("CREAR USUARIO", "Los nombres de usuario deben ser unicos");
    Usuario usuario;
    if (!form) return;
    memset(&usuario, 0, sizeof(usuario));
    mvwprintw(form, 5, 3, "Nombre de acceso:");
    leer_cadena_segura(form, 5, 22, usuario.username, sizeof(usuario.username), VAL_ALFANUMERICO);
    mvwprintw(form, 7, 3, "Contrasena:");
    leer_cadena_segura(form, 7, 22, usuario.password, sizeof(usuario.password), VAL_PASSWORD);
    mvwprintw(form, 9, 3, "Nombre completo:");
    leer_cadena_segura(form, 9, 22, usuario.nombre_completo, sizeof(usuario.nombre_completo), VAL_ALFANUMERICO);
    mvwprintw(form, 11, 3, "Rol:");
    usuario.rol = seleccionar_rol_activo();
    touchwin(form); wrefresh(form);
    mvwprintw(form, 13, 3, "Sucursal asignada:");
    usuario.id_sucursal_asignada = seleccionar_sucursal_usuario();
    touchwin(form); wrefresh(form);
    usuario.id_usuario = pers_cargar_usuarios() + 1;
    usuario.activo = 1;
    if (ui_formulario_cancelado()) {
        ui_esperar(form, "Registro cancelado; no se creo el usuario.");
    } else if (!usuario.username[0] || !usuario.password[0] || !usuario.nombre_completo[0]) {
        ui_esperar(form, "No se guardo: usuario, contrasena y nombre son obligatorios.");
    } else {
        int i, n = pers_cargar_usuarios(), duplicado = 0;
        for (i = 0; i < n; i++) {
            Usuario existente;
            if (pers_leer("data/usuarios.dat", &existente, sizeof(existente), i) &&
                strcmp(existente.username, usuario.username) == 0) {
                duplicado = 1;
                break;
            }
        }
        if (duplicado) {
            ui_esperar(form, "Ese nombre de usuario ya esta en uso.");
        } else if (!rol_buscar(usuario.rol, &(RolSistema){0}, NULL)) {
            ui_esperar(form, "Seleccione un ID de rol activo de la lista.");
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

static void usuario_editar_formulario(void) {
    WINDOW *form = ui_pantalla_formulario("EDITAR USUARIO", "Busque la cuenta por nombre de acceso; deje la contrasena sin cambios");
    char username[25] = "";
    Usuario usuario;
    int i, n, indice = -1;
    if (!form) return;
    mvwprintw(form, 5, 3, "Nombre de acceso:");
    leer_cadena_segura(form, 5, 22, username, sizeof(username), VAL_ALFANUMERICO);
    if (ui_formulario_cancelado()) {
        ui_esperar(form, "Edicion cancelada.");
    } else if (username[0]) {
        n = pers_cargar_usuarios();
        for (i = 0; i < n; i++) {
            if (pers_leer("data/usuarios.dat", &usuario, sizeof(usuario), i) &&
                strcmp(usuario.username, username) == 0) {
                indice = i;
                break;
            }
        }
        if (indice < 0) {
            ui_esperar(form, "No se encontro ese nombre de usuario.");
        } else {
            mvwprintw(form, 7, 3, "Nuevo nombre de acceso:");
            leer_cadena_segura(form, 7, 27, usuario.username, sizeof(usuario.username), VAL_ALFANUMERICO);
            mvwprintw(form, 9, 3, "Nombre completo:");
            leer_cadena_segura(form, 9, 22, usuario.nombre_completo, sizeof(usuario.nombre_completo), VAL_ALFANUMERICO);
            mvwprintw(form, 11, 3, "Rol:");
            usuario.rol = seleccionar_rol_activo();
            touchwin(form); wrefresh(form);
            mvwprintw(form, 13, 3, "Sucursal asignada:");
            usuario.id_sucursal_asignada = seleccionar_sucursal_usuario();
            touchwin(form); wrefresh(form);
            if (ui_formulario_cancelado()) {
                ui_esperar(form, "Edicion cancelada; no se guardaron cambios.");
            } else if (!usuario.username[0] || !usuario.nombre_completo[0] ||
                       !rol_buscar(usuario.rol, &(RolSistema){0}, NULL) ||
                       (usuario.id_sucursal_asignada && !pers_buscar_sucursal_id(usuario.id_sucursal_asignada, &(Sucursal){0}))) {
                ui_esperar(form, "Nombre, rol activo y campos obligatorios deben ser validos.");
            } else {
                int duplicado = 0;
                for (i = 0; i < n; i++) {
                    Usuario existente;
                    if (i != indice && pers_leer("data/usuarios.dat", &existente, sizeof(existente), i) &&
                        strcmp(existente.username, usuario.username) == 0) duplicado = 1;
                }
                if (duplicado) ui_esperar(form, "Ese nombre de usuario ya esta en uso.");
                else if (pers_reemplazar("data/usuarios.dat", &usuario, sizeof(usuario), indice)) {
                    auditoria_registrar("editar usuario", usuario.username);
                    ui_esperar(form, "Usuario actualizado correctamente.");
                } else ui_esperar(form, "No se pudo actualizar el usuario.");
            }
        }
    }
    delwin(form);
}

static void usuario_estado_formulario(void) {
    WINDOW *form = ui_pantalla_formulario("ACTIVAR O DESACTIVAR USUARIO", "Busque la cuenta por nombre de acceso");
    char username[25] = "";
    int i, n, encontrado = 0;
    if (!form) return;
    mvwprintw(form, 6, 3, "Nombre de acceso:");
    leer_cadena_segura(form, 6, 22, username, sizeof(username), VAL_ALFANUMERICO);
    if (!ui_formulario_cancelado() && username[0]) {
        n = pers_cargar_usuarios();
        for (i = 0; i < n; i++) {
            Usuario usuario;
            if (pers_leer("data/usuarios.dat", &usuario, sizeof(usuario), i) &&
                strcmp(usuario.username, username) == 0) {
                if (usuario.id_usuario == auth_sesion_actual()->id_usuario && usuario.activo) {
                    ui_esperar(form, "No puedes desactivar tu propia cuenta en esta sesion.");
                } else {
                    usuario.activo = !usuario.activo;
                    if (pers_reemplazar("data/usuarios.dat", &usuario, sizeof(usuario), i)) {
                        auditoria_registrar(usuario.activo ? "reactivar usuario" : "desactivar usuario", usuario.username);
                        ui_esperar(form, usuario.activo ? "Usuario activado." : "Usuario desactivado.");
                    } else ui_esperar(form, "No se pudo actualizar el estado del usuario.");
                }
                encontrado = 1;
                break;
            }
        }
        if (!encontrado) ui_esperar(form, "No se encontro ese nombre de usuario.");
    }
    delwin(form);
}

static void rol_nuevo_formulario(void) {
    WINDOW *form = ui_pantalla_formulario("CREAR ROL", "Los permisos se pueden ajustar despues de crear el rol");
    RolSistema rol, existente;
    char nombre[40] = "";
    int i, n, max_id = 2;
    if (!form) return;
    mvwprintw(form, 6, 3, "Nombre del rol:");
    leer_cadena_segura(form, 6, 21, nombre, sizeof(nombre), VAL_ALFANUMERICO);
    if (ui_formulario_cancelado()) {
        ui_esperar(form, "Creacion de rol cancelada.");
    } else if (!nombre[0]) {
        ui_esperar(form, "El nombre del rol es obligatorio.");
    } else {
        n = pers_contar("data/roles.dat", sizeof(RolSistema));
        for (i = 0; i < n; i++) {
            if (pers_leer("data/roles.dat", &existente, sizeof(existente), i)) {
                if (existente.id_rol > max_id) max_id = existente.id_rol;
                if (existente.activo && strcmp(existente.nombre, nombre) == 0) break;
            }
        }
        if (i < n) ui_esperar(form, "Ya existe un rol activo con ese nombre.");
        else {
            memset(&rol, 0, sizeof(rol));
            rol.id_rol = max_id + 1;
            snprintf(rol.nombre, sizeof(rol.nombre), "%s", nombre);
            rol.permisos = PERM_VER;
            rol.activo = 1;
            if (pers_escribir("data/roles.dat", &rol, sizeof(rol))) {
                auditoria_registrar("crear rol", rol.nombre);
                ui_esperar(form, "Rol creado. Configure sus permisos desde Editar permisos.");
            } else ui_esperar(form, "No se pudo guardar el rol.");
        }
    }
    delwin(form);
}

static void rol_permisos_formulario(void) {
    WINDOW *form = ui_pantalla_formulario("EDITAR PERMISOS DEL ROL", "Ingrese el ID de un rol personalizado; los roles base estan protegidos");
    const unsigned int bits[] = {PERM_VER, PERM_CREAR, PERM_EDITAR, PERM_ESTADO, PERM_REPORTES, PERM_ADMIN};
    const char *nombres[] = {"Consultar", "Crear", "Editar", "Activar / desactivar", "Reportes", "Administrar usuarios y roles"};
    char tmp[25] = "";
    RolSistema rol;
    int i, indice = -1;
    if (!form) return;
    mvwprintw(form, 5, 3, "ID de rol:");
    leer_cadena_segura(form, 5, 15, tmp, sizeof(tmp), VAL_NUMERICO);
    if (ui_formulario_cancelado() || !tmp[0] || !rol_buscar(atoi(tmp), &rol, &indice) || rol.id_rol <= 2) {
        ui_esperar(form, "Seleccione un rol personalizado activo.");
    } else {
        for (i = 0; i < 6; i++) {
            tmp[0] = (rol.permisos & bits[i]) ? '1' : '0';
            tmp[1] = '\0';
            mvwprintw(form, 7 + i * 2, 3, "%s (1 si / 0 no):", nombres[i]);
            leer_cadena_segura(form, 7 + i * 2, 55, tmp, sizeof(tmp), VAL_NUMERICO);
            if (ui_formulario_cancelado()) break;
            if (tmp[0] == '1') rol.permisos |= bits[i];
            else if (tmp[0] == '0') rol.permisos &= ~bits[i];
            else {
                ui_esperar(form, "Use solamente 1 o 0 para cada permiso.");
                break;
            }
        }
        if (!ui_formulario_cancelado() && i == 6) {
            if (pers_reemplazar("data/roles.dat", &rol, sizeof(rol), indice)) {
                auditoria_registrar("editar permisos de rol", rol.nombre);
                ui_esperar(form, "Permisos del rol actualizados.");
            } else ui_esperar(form, "No se pudieron guardar los permisos.");
        } else if (ui_formulario_cancelado()) ui_esperar(form, "Edicion cancelada; no se guardaron cambios.");
    }
    delwin(form);
}

static void mod_roles_menu(void) {
    WINDOW *win = newwin(LINES - 2, COLS - 2, 1, 1);
    if (!win) return;
    keypad(win, TRUE);
    for (;;) {
        int i, n = pers_contar("data/roles.dat", sizeof(RolSistema)), fila = 5, tecla;
        werase(win);
        ui_marco(win, "ROLES Y PERMISOS");
        ui_encabezado(win, "Catalogo de roles", "Los roles Administrador y Operador estan protegidos");
        mvwprintw(win, 4, 3, "ID   ROL                                  PERMISOS");
        for (i = 0; i < n && fila < getmaxy(win) - 4; i++) {
            RolSistema rol;
            if (pers_leer("data/roles.dat", &rol, sizeof(rol), i) && rol.activo)
                mvwprintw(win, fila++, 3, "%-4d %-36.36s 0x%02X%s", rol.id_rol, rol.nombre,
                          rol.permisos, rol.id_rol <= 2 ? "  [BASE]" : "");
        }
        mvwprintw(win, getmaxy(win) - 3, 3, "[N] Nuevo rol  [E] Editar permisos  [ESC] Volver");
        wrefresh(win);
        tecla = wgetch(win);
        if (tecla == 27) break;
        if (tecla == 'n' || tecla == 'N') rol_nuevo_formulario();
        if (tecla == 'e' || tecla == 'E') rol_permisos_formulario();
        touchwin(win);
    }
    delwin(win);
}

void mod_usuarios_menu(void) {
    WINDOW *win;
    char filtro[100] = "";
    int buscando = 0;
    if (!auth_es_admin()) return;
    win = newwin(LINES - 2, COLS - 2, 1, 1);
    if (!win) return;
    keypad(win, TRUE);
    for (;;) {
        int i, n = pers_cargar_usuarios(), fila = 7, tecla;
        werase(win);
        ui_marco(win, "ADMINISTRACION DE USUARIOS");
        ui_encabezado(win, "Cuentas del sistema", "Las contrasenas nunca se muestran en este listado");
        mvwprintw(win, 4, 3, "[N] Crear  [E] Editar  [X] Estado  [R] Roles  [/] Buscar en vivo  [ESC] Volver");
        mvwprintw(win, 5, 3, "Filtro: %-50.50s%s", filtro, buscando ? " (ENTER termina, ESC limpia)" : "");
        mvwprintw(win, 6, 3, "ID   USUARIO                  NOMBRE                           ROL                 ESTADO");
        for (i = 0; i < n && fila < getmaxy(win) - 3; i++) {
            Usuario usuario;
            if (pers_leer("data/usuarios.dat", &usuario, sizeof(usuario), i)) {
                    RolSistema rol;
                    const char *nombre_rol = rol_buscar(usuario.rol, &rol, NULL) ? rol.nombre : "Rol invalido";
                    char linea[220];
                    snprintf(linea, sizeof(linea), "%d %s %s %s %s", usuario.id_usuario,
                             usuario.username, usuario.nombre_completo, nombre_rol,
                             usuario.activo ? "Activo" : "Inactivo");
                    if (ui_contiene_texto(linea, filtro))
                        mvwprintw(win, fila++, 3, "%-4d %-24.24s %-32.32s %-20.20s %s",
                                  usuario.id_usuario, usuario.username, usuario.nombre_completo, nombre_rol,
                                  usuario.activo ? "Activo" : "Inactivo");
            }
        }
        wrefresh(win);
        tecla = wgetch(win);
        if (buscando) { ui_busqueda_tecla(filtro, sizeof(filtro), tecla, &buscando); continue; }
        if (tecla == '/') { buscando = 1; filtro[0] = '\0'; continue; }
        if (tecla == 27) break;
        if (tecla == 'n' || tecla == 'N') usuario_nuevo_formulario();
        if (tecla == 'e' || tecla == 'E') usuario_editar_formulario();
        if (tecla == 'x' || tecla == 'X') usuario_estado_formulario();
        if (tecla == 'r' || tecla == 'R') mod_roles_menu();
        touchwin(win);
    }
    delwin(win);
}
