#include "mod_flota.h"
#include "persistencia.h"
#include "ui_ncurses.h"
#include "auditoria.h"
#include "auth.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

int flota_nueva_unidad(UnidadFlota *u) {
    Sucursal s;
    if (!u || !u->nombre_repartidor[0] || !u->identidad_repartidor[0] ||
        !u->licencia_conducir[0] || !u->telefono_repartidor[0] ||
        (u->tipo_vehiculo < 1 || u->tipo_vehiculo > 3) || !u->placa_vehiculo[0] ||
        !u->marca_modelo[0] || u->capacidad_max_kg <= 0) return 0;
    if (!pers_buscar_sucursal_id(u->id_sucursal_base, &s)) return 0;
    u->id_unidad = pers_cargar_flota() + 1;
    u->estado_operativo = 1;
    u->entregas_completadas = 0;
    u->activo = 1;
    if (!pers_escribir("data/flota.dat", u, sizeof(*u))) return 0;
    auditoria_registrar("crear unidad de flota", u->placa_vehiculo);
    return 1;
}

static int seleccionar_sucursal_activa(const char *titulo) {
    char textos[256][128];
    const char *opciones[256];
    int valores[256], i, n = pers_cargar_sucursales(), cantidad = 0;
    for (i = 0; i < n && cantidad < 256; i++) {
        Sucursal sucursal;
        if (pers_leer("data/sucursales.dat", &sucursal, sizeof(sucursal), i) && sucursal.activo) {
            snprintf(textos[cantidad], sizeof(textos[cantidad]), "%d | %s | %.40s",
                     sucursal.id_sucursal, sucursal.codigo_sucursal, sucursal.nombre_sucursal);
            opciones[cantidad] = textos[cantidad];
            valores[cantidad++] = sucursal.id_sucursal;
        }
    }
    return ui_seleccionar_opcion(titulo, opciones, valores, cantidad);
}

static void flota_editar_formulario(void) {
    WINDOW *form = ui_pantalla_formulario("EDITAR UNIDAD DE FLOTA", "Ingrese el ID de la unidad; conserve sus asignaciones activas");
    char tmp[25] = "";
    UnidadFlota unidad;
    int i, n, indice = -1;
    if (!form) return;
    mvwprintw(form, 5, 3, "ID de unidad:");
    leer_cadena_obligatoria(form, 5, 20, tmp, sizeof(tmp), VAL_NUMERICO);
    if (ui_formulario_cancelado()) {
        ui_esperar(form, "Edicion cancelada.");
    } else if (tmp[0]) {
        n = pers_cargar_flota();
        for (i = 0; i < n; i++) {
            if (pers_leer("data/flota.dat", &unidad, sizeof(unidad), i) &&
                unidad.id_unidad == atoi(tmp) && unidad.activo) {
                indice = i;
                break;
            }
        }
        if (indice < 0) {
            ui_esperar(form, "No se encontro una unidad activa con ese ID.");
        } else {
            mvwprintw(form, 7, 3, "Nombre del repartidor:");
            leer_cadena_obligatoria(form, 7, 27, unidad.nombre_repartidor, sizeof(unidad.nombre_repartidor), VAL_ALFANUMERICO);
            mvwprintw(form, 9, 3, "Identidad:");
            leer_cadena_obligatoria(form, 9, 27, unidad.identidad_repartidor, sizeof(unidad.identidad_repartidor), VAL_ALFANUMERICO);
            mvwprintw(form, 11, 3, "Licencia vigente:");
            leer_cadena_obligatoria(form, 11, 27, unidad.licencia_conducir, sizeof(unidad.licencia_conducir), VAL_ALFANUMERICO);
            mvwprintw(form, 13, 3, "Telefono:");
            leer_cadena_obligatoria(form, 13, 27, unidad.telefono_repartidor, sizeof(unidad.telefono_repartidor), VAL_ALFANUMERICO);
            mvwprintw(form, 15, 3, "Vehiculo 1 moto / 2 auto / 3 camioneta:");
            snprintf(tmp, sizeof(tmp), "%d", unidad.tipo_vehiculo);
            leer_cadena_obligatoria(form, 15, 43, tmp, sizeof(tmp), VAL_NUMERICO);
            unidad.tipo_vehiculo = tmp[0] ? atoi(tmp) : 0;
            mvwprintw(form, 17, 3, "Placa:");
            leer_cadena_obligatoria(form, 17, 27, unidad.placa_vehiculo, sizeof(unidad.placa_vehiculo), VAL_ALFANUMERICO);
            mvwprintw(form, 19, 3, "Marca y modelo:");
            leer_cadena_obligatoria(form, 19, 27, unidad.marca_modelo, sizeof(unidad.marca_modelo), VAL_ALFANUMERICO);
            mvwprintw(form, 21, 3, "Capacidad maxima kg:");
            snprintf(tmp, sizeof(tmp), "%.2f", unidad.capacidad_max_kg);
            leer_cadena_obligatoria(form, 21, 27, tmp, sizeof(tmp), VAL_DECIMAL);
            unidad.capacidad_max_kg = (float)atof(tmp);
            if (ui_formulario_cancelado()) {
                ui_esperar(form, "Edicion cancelada; no se guardaron cambios.");
            } else if (!unidad.nombre_repartidor[0] || !unidad.identidad_repartidor[0] ||
                       !unidad.licencia_conducir[0] || !unidad.telefono_repartidor[0] ||
                       unidad.tipo_vehiculo < 1 || unidad.tipo_vehiculo > 3 ||
                       !unidad.placa_vehiculo[0] || !unidad.marca_modelo[0] || unidad.capacidad_max_kg <= 0) {
                ui_esperar(form, "Complete los campos y revise el tipo de vehiculo y la capacidad.");
            } else if (pers_reemplazar("data/flota.dat", &unidad, sizeof(unidad), indice)) {
                auditoria_registrar("editar unidad de flota", unidad.placa_vehiculo);
                ui_esperar(form, "Unidad actualizada correctamente.");
            } else ui_esperar(form, "No se pudo actualizar la unidad.");
        }
    }
    delwin(form);
}

static void flota_estado_formulario(void) {
    WINDOW *form = ui_pantalla_formulario("ACTIVAR O DESACTIVAR UNIDAD", "El cambio conserva los despachos historicos");
    char tmp[25] = "";
    int i, n, encontrado = 0;
    if (!form) return;
    mvwprintw(form, 6, 3, "ID de unidad:");
    leer_cadena_obligatoria(form, 6, 20, tmp, sizeof(tmp), VAL_NUMERICO);
    if (!ui_formulario_cancelado() && tmp[0]) {
        n = pers_cargar_flota();
        for (i = 0; i < n; i++) {
            UnidadFlota unidad;
            if (pers_leer("data/flota.dat", &unidad, sizeof(unidad), i) && unidad.id_unidad == atoi(tmp)) {
                unidad.activo = !unidad.activo;
                if (pers_reemplazar("data/flota.dat", &unidad, sizeof(unidad), i)) {
                    auditoria_registrar(unidad.activo ? "reactivar unidad de flota" : "desactivar unidad de flota", unidad.placa_vehiculo);
                    ui_esperar(form, unidad.activo ? "Unidad activada." : "Unidad desactivada.");
                } else ui_esperar(form, "No se pudo actualizar la unidad.");
                encontrado = 1;
                break;
            }
        }
        if (!encontrado) ui_esperar(form, "No se encontro una unidad con ese ID.");
    }
    delwin(form);
}

void mod_flota_menu(void) {
    WINDOW *win = newwin(LINES-2,COLS-2,1,1); keypad(win,TRUE);
    char filtro[100] = "";
    int buscando = 0;
    for (;;) {
        werase(win); ui_marco(win,"MODULO 3 - FLOTA");
        mvwprintw(win,2,2,"[N] Nueva  [E] Editar  [X] Estado  [/] Buscar en vivo  [ESC] Volver");
        mvwprintw(win,3,2,"Filtro: %-50.50s%s",filtro,buscando?" (ENTER termina, ESC limpia)":"");
        mvwprintw(win,5,3,"ID");mvwprintw(win,5,9,"REPARTIDOR");mvwprintw(win,5,31,"PLACA");
        mvwprintw(win,5,43,"VEHICULO");mvwprintw(win,5,55,"OPERACION");mvwprintw(win,5,66,"REGISTRO");
        int i,n=pers_cargar_flota(),fila=7;
        for(i=0;i<n&&fila<getmaxy(win)-3;i++){UnidadFlota u;char linea[220];if(pers_leer("data/flota.dat",&u,sizeof(u),i)){snprintf(linea,sizeof(linea),"%d %s %s %d %d %s",u.id_unidad,u.nombre_repartidor,u.placa_vehiculo,u.tipo_vehiculo,u.estado_operativo,u.activo?"activa":"inactiva");if(ui_contiene_texto(linea,filtro)){mvwprintw(win,fila,3,"%-4d",u.id_unidad);mvwprintw(win,fila,9,"%-20.20s",u.nombre_repartidor);mvwprintw(win,fila,31,"%-10.10s",u.placa_vehiculo);mvwprintw(win,fila,43,"%-10s",u.tipo_vehiculo==1?"Moto":u.tipo_vehiculo==2?"Auto":"Camioneta");mvwprintw(win,fila,55,"%-9.9s",u.estado_operativo==1?"Disponible":u.estado_operativo==2?"En ruta":"Taller");mvwprintw(win,fila,66,"%-8s",u.activo?"Activa":"Inactiva");fila++;}}}
        {const int separadores[]={8,30,42,54,65};ui_tabla_separadores(win,5,getmaxy(win)-3,2,getmaxx(win)-3,separadores,5);}
        wrefresh(win); int c=wgetch(win);
        if (buscando) { ui_busqueda_tecla(filtro,sizeof(filtro),c,&buscando); continue; }
        if(c=='/') { buscando=1; filtro[0]='\0'; continue; }
        if(c==27)break;
        if(c=='n'||c=='N'||c==KEY_F(1)){
            if (!auth_tiene_permiso(PERM_CREAR)) { ui_esperar(win,"Su rol no puede crear unidades."); continue; }
            WINDOW *form=ui_pantalla_formulario("REGISTRAR UNIDAD Y REPARTIDOR","La sucursal base debe existir y estar activa");
            if(form){
                UnidadFlota u; memset(&u,0,sizeof(u)); char tmp[25];
                mvwprintw(form,5,3,"Nombre del repartidor:");leer_cadena_obligatoria(form,5,27,u.nombre_repartidor,sizeof(u.nombre_repartidor),VAL_ALFANUMERICO);
                mvwprintw(form,7,3,"Identidad:");leer_cadena_obligatoria(form,7,27,u.identidad_repartidor,sizeof(u.identidad_repartidor),VAL_ALFANUMERICO);
                mvwprintw(form,9,3,"Licencia de conducir vigente:");leer_cadena_obligatoria(form,9,33,u.licencia_conducir,sizeof(u.licencia_conducir),VAL_ALFANUMERICO);
                mvwprintw(form,11,3,"Telefono:");leer_cadena_obligatoria(form,11,27,u.telefono_repartidor,sizeof(u.telefono_repartidor),VAL_ALFANUMERICO);
                mvwprintw(form,13,3,"Vehiculo 1 moto / 2 auto / 3 camioneta:");tmp[0]='\0';leer_cadena_obligatoria(form,13,43,tmp,sizeof(tmp),VAL_NUMERICO);u.tipo_vehiculo=tmp[0]?atoi(tmp):0;
                mvwprintw(form,15,3,"Placa:");leer_cadena_obligatoria(form,15,27,u.placa_vehiculo,sizeof(u.placa_vehiculo),VAL_ALFANUMERICO);
                mvwprintw(form,17,3,"Marca y modelo:");leer_cadena_obligatoria(form,17,27,u.marca_modelo,sizeof(u.marca_modelo),VAL_ALFANUMERICO);
                mvwprintw(form,19,3,"Capacidad maxima kg:");tmp[0]='\0';leer_cadena_obligatoria(form,19,27,tmp,sizeof(tmp),VAL_DECIMAL);u.capacidad_max_kg=tmp[0]?(float)atof(tmp):0;
                mvwprintw(form,21,3,"Sucursal base (seleccione):");u.id_sucursal_base=seleccionar_sucursal_activa("SELECCIONAR SUCURSAL BASE");touchwin(form);wrefresh(form);
                if (ui_formulario_cancelado()) ui_esperar(form,"Registro cancelado; no se guardo la unidad.");
                else if(flota_nueva_unidad(&u))ui_esperar(form,"Unidad registrada correctamente.");else ui_esperar(form,"No se pudo guardar: verifique la sucursal base.");
                delwin(form);
                touchwin(win);
            }
        }
        if(c=='e'||c=='E'){
            if (!auth_tiene_permiso(PERM_EDITAR)) ui_esperar(win,"Su rol no puede editar unidades.");
            else if (auth_autorizar_admin("editar unidad de flota")) flota_editar_formulario();
            touchwin(win);
        }
        if(c=='x'||c=='X'){
            if (!auth_tiene_permiso(PERM_ESTADO)) ui_esperar(win,"Su rol no puede cambiar estados de flota.");
            else if (auth_autorizar_admin("cambiar estado de unidad")) flota_estado_formulario();
            touchwin(win);
        }
    }
    delwin(win);
}
