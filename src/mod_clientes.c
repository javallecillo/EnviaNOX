#include "mod_clientes.h"
#include "persistencia.h"
#include "ui_ncurses.h"
#include "auditoria.h"
#include <string.h>
#include <time.h>
#include <stdlib.h>

static void fecha_actual(char *out, size_t len) {
    time_t t = time(NULL); struct tm *tm = localtime(&t);
    strftime(out, len, "%Y-%m-%d", tm);
}

int clientes_buscar_por_id(int id, Cliente *c) { return pers_buscar_cliente_id(id, c); }

int clientes_nuevo(Cliente *c) {
    int n = pers_cargar_clientes();
    c->id_cliente = n + 1;
    c->activo = 1;
    c->envios_realizados = 0;
    fecha_actual(c->fecha_registro, sizeof(c->fecha_registro));
    if (!pers_escribir("data/clientes.dat", c, sizeof(*c))) return 0;
    auditoria_registrar("crear cliente", c->nombre_completo);
    return 1;
}

static void cliente_editar_formulario(void) {
    WINDOW *form = ui_pantalla_formulario("EDITAR CLIENTE", "Ingrese el ID; los datos actuales aparecen precargados");
    char tmp[25] = "";
    int i, n, indice = -1;
    Cliente cliente;
    if (!form) return;

    mvwprintw(form, 6, 3, "ID de cliente:");
    leer_cadena_segura(form, 6, 20, tmp, sizeof(tmp), VAL_NUMERICO);
    if (tmp[0]) {
        int id = atoi(tmp);
        n = pers_cargar_clientes();
        for (i = 0; i < n; i++) {
            if (pers_leer("data/clientes.dat", &cliente, sizeof(cliente), i) &&
                cliente.id_cliente == id && cliente.activo) {
                indice = i;
                break;
            }
        }
        if (indice < 0) {
            ui_esperar(form, "No se encontro un cliente activo con ese ID.");
        } else {
            mvwprintw(form, 8, 3, "Identidad / RTN:");
            leer_cadena_segura(form, 8, 22, cliente.identidad_rtn, sizeof(cliente.identidad_rtn), VAL_ALFANUMERICO);
            mvwprintw(form, 10, 3, "Tipo (1 natural / 2 empresa):");
            snprintf(tmp, sizeof(tmp), "%d", cliente.tipo_cliente);
            leer_cadena_segura(form, 10, 34, tmp, sizeof(tmp), VAL_NUMERICO);
            cliente.tipo_cliente = tmp[0] == '2' ? 2 : 1;
            mvwprintw(form, 12, 3, "Nombre completo:");
            leer_cadena_segura(form, 12, 22, cliente.nombre_completo, sizeof(cliente.nombre_completo), VAL_ALFANUMERICO);
            mvwprintw(form, 14, 3, "Telefono:");
            leer_cadena_segura(form, 14, 22, cliente.telefono, sizeof(cliente.telefono), VAL_ALFANUMERICO);
            mvwprintw(form, 16, 3, "Correo:");
            leer_cadena_segura(form, 16, 22, cliente.correo, sizeof(cliente.correo), VAL_ALFANUMERICO);
            mvwprintw(form, 18, 3, "Ciudad / municipio:");
            leer_cadena_segura(form, 18, 22, cliente.ciudad_municipio, sizeof(cliente.ciudad_municipio), VAL_ALFANUMERICO);
            mvwprintw(form, 20, 3, "Direccion:");
            leer_cadena_segura(form, 20, 22, cliente.direccion_exacta, sizeof(cliente.direccion_exacta), VAL_ALFANUMERICO);
            if (pers_reemplazar("data/clientes.dat", &cliente, sizeof(cliente), indice)) {
                auditoria_registrar("editar cliente", cliente.nombre_completo);
                ui_esperar(form, "Cliente actualizado correctamente.");
            } else ui_esperar(form, "No se pudo actualizar el cliente.");
        }
    }
    delwin(form);
}

void mod_clientes_menu(void) {
    WINDOW *win = newwin(LINES - 2, COLS - 2, 1, 1);
    keypad(win, TRUE);
    for (;;) {
        werase(win); ui_marco(win, "MODULO 1 - CLIENTES");
        mvwprintw(win, 2, 2, "[N] Nuevo");
        mvwprintw(win, 3, 2, "[B] Buscar por ID");
        mvwprintw(win, 4, 2, "[E] Editar");
        mvwprintw(win, 5, 2, "[X] Baja logica");
        mvwprintw(win, 7, 2, "ID | Identidad | Nombre | Activo");

        int i, n = pers_cargar_clientes(), fila = 8;
        for (i = 0; i < n && fila < LINES - 4; i++) {
            Cliente c;
            if (pers_leer("data/clientes.dat", &c, sizeof(c), i))
                mvwprintw(win, fila++, 2, "%d | %s | %s | %s", c.id_cliente, c.identidad_rtn,
                          c.nombre_completo, c.activo ? "Activo" : "Baja");
        }
        mvwprintw(win, LINES - 4, 2, "[ESC] Volver");
        wrefresh(win);
        int cte = wgetch(win);
        if (cte == 27) break;
        if (cte == 'n' || cte == 'N' || cte == KEY_F(1)) {
            WINDOW *form = ui_pantalla_formulario("NUEVO CLIENTE", "Complete los datos; ENTER avanza entre campos");
            if (form) {
                Cliente c; memset(&c, 0, sizeof(c));
                char tmp[25] = "";
                mvwprintw(form, 5, 3, "Identidad / RTN:");
                leer_cadena_segura(form, 5, 22, c.identidad_rtn, sizeof(c.identidad_rtn), VAL_ALFANUMERICO);
                mvwprintw(form, 7, 3, "Tipo (1 natural / 2 empresa):");
                leer_cadena_segura(form, 7, 34, tmp, sizeof(tmp), VAL_NUMERICO); c.tipo_cliente = tmp[0] == '2' ? 2 : 1;
                mvwprintw(form, 9, 3, "Nombre completo:");
                leer_cadena_segura(form, 9, 22, c.nombre_completo, sizeof(c.nombre_completo), VAL_ALFANUMERICO);
                mvwprintw(form, 11, 3, "Telefono:");
                leer_cadena_segura(form, 11, 22, c.telefono, sizeof(c.telefono), VAL_ALFANUMERICO);
                mvwprintw(form, 13, 3, "Correo:");
                leer_cadena_segura(form, 13, 22, c.correo, sizeof(c.correo), VAL_ALFANUMERICO);
                mvwprintw(form, 15, 3, "Ciudad / municipio:");
                leer_cadena_segura(form, 15, 22, c.ciudad_municipio, sizeof(c.ciudad_municipio), VAL_ALFANUMERICO);
                mvwprintw(form, 17, 3, "Direccion:");
                leer_cadena_segura(form, 17, 22, c.direccion_exacta, sizeof(c.direccion_exacta), VAL_ALFANUMERICO);
                if (clientes_nuevo(&c)) ui_esperar(form, "Cliente guardado correctamente.");
                else ui_esperar(form, "No se pudo guardar el cliente.");
                delwin(form);
                touchwin(win);
            }
        } else if (cte == 'e' || cte == 'E') {
            cliente_editar_formulario();
            touchwin(win);
        } else if (cte == 'b' || cte == 'B' || cte == KEY_F(2)) {
            WINDOW *form = ui_pantalla_formulario("BUSCAR CLIENTE", "Ingrese el ID del cliente que desea consultar");
            if (form) {
                char tmp[25] = "";
                Cliente c;
                mvwprintw(form, 6, 3, "ID de cliente:");
                leer_cadena_segura(form, 6, 20, tmp, sizeof(tmp), VAL_NUMERICO);
                if (tmp[0]) auditoria_registrar("buscar cliente", tmp);
                if (tmp[0] && clientes_buscar_por_id(atoi(tmp), &c))
                    mvwprintw(form, 9, 3, "ID %d | %s | %s", c.id_cliente, c.nombre_completo, c.activo ? "Activo" : "Baja");
                else mvwprintw(form, 9, 3, "Cliente no encontrado");
                ui_esperar(form, "Presione una tecla para regresar.");
                delwin(form);
                touchwin(win);
            }
        } else if (cte == 'x' || cte == 'X' || cte == KEY_F(4)) {
            WINDOW *form = ui_pantalla_formulario("DAR DE BAJA CLIENTE", "La baja conserva el historial y los envios asociados");
            if (form) {
                char tmp[25] = "";
                int encontrado = 0;
                mvwprintw(form, 6, 3, "ID de cliente:");
                leer_cadena_segura(form, 6, 20, tmp, sizeof(tmp), VAL_NUMERICO);
                if (tmp[0]) {
                    int id = atoi(tmp), i, n = pers_cargar_clientes();
                    for (i = 0; i < n; i++) {
                        Cliente cliente;
                        if (pers_leer("data/clientes.dat", &cliente, sizeof(cliente), i) &&
                            cliente.id_cliente == id && cliente.activo) {
                            cliente.activo = 0;
                            if (pers_reemplazar("data/clientes.dat", &cliente, sizeof(cliente), i)) {
                                auditoria_registrar("dar de baja cliente", cliente.nombre_completo);
                                ui_esperar(form, "Cliente dado de baja correctamente.");
                            } else ui_esperar(form, "No se pudo actualizar el cliente.");
                            encontrado = 1;
                            break;
                        }
                    }
                    if (!encontrado) ui_esperar(form, "No se encontro un cliente activo con ese ID.");
                }
                delwin(form);
                touchwin(win);
            }
        }
    }
    delwin(win);
}
