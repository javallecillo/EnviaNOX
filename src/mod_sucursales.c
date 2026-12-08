#include "mod_sucursales.h"
#include "persistencia.h"
#include "ui_ncurses.h"
#include "auditoria.h"
#include "auth.h"
#include <string.h>
#include <stdlib.h>

int sucursales_nueva(Sucursal *s) {
    if (!s || !s->codigo_sucursal[0] || !s->nombre_sucursal[0] ||
        !s->ciudad_municipio[0] || !s->direccion[0] || !s->telefono[0] ||
        !s->encargado[0] || (s->es_centro_acopio != 0 && s->es_centro_acopio != 1)) return 0;
    s->id_sucursal=pers_cargar_sucursales()+1; s->activo=1;
    if (!pers_escribir("data/sucursales.dat",s,sizeof(*s))) return 0;
    auditoria_registrar("crear sucursal", s->nombre_sucursal);
    return 1;
}

static void sucursal_editar_formulario(void) {
    WINDOW *form = ui_pantalla_formulario("EDITAR SUCURSAL", "Ingrese el ID de la sucursal; se conservaran sus referencias");
    char tmp[25] = "";
    Sucursal sucursal;
    int i, n, indice = -1;
    if (!form) return;
    mvwprintw(form, 5, 3, "ID de sucursal:");
    leer_cadena_obligatoria(form, 5, 21, tmp, sizeof(tmp), VAL_NUMERICO);
    if (ui_formulario_cancelado()) {
        ui_esperar(form, "Edicion cancelada.");
    } else if (tmp[0]) {
        n = pers_cargar_sucursales();
        for (i = 0; i < n; i++) {
            if (pers_leer("data/sucursales.dat", &sucursal, sizeof(sucursal), i) &&
                sucursal.id_sucursal == atoi(tmp) && sucursal.activo) {
                indice = i;
                break;
            }
        }
        if (indice < 0) {
            ui_esperar(form, "No se encontro una sucursal activa con ese ID.");
        } else {
            mvwprintw(form, 7, 3, "Codigo:");
            leer_cadena_obligatoria(form, 7, 20, sucursal.codigo_sucursal, sizeof(sucursal.codigo_sucursal), VAL_ALFANUMERICO);
            mvwprintw(form, 9, 3, "Nombre:");
            leer_cadena_obligatoria(form, 9, 20, sucursal.nombre_sucursal, sizeof(sucursal.nombre_sucursal), VAL_ALFANUMERICO);
            mvwprintw(form, 11, 3, "Ciudad / municipio:");
            leer_cadena_obligatoria(form, 11, 23, sucursal.ciudad_municipio, sizeof(sucursal.ciudad_municipio), VAL_ALFANUMERICO);
            mvwprintw(form, 13, 3, "Direccion:");
            leer_cadena_obligatoria(form, 13, 20, sucursal.direccion, sizeof(sucursal.direccion), VAL_ALFANUMERICO);
            mvwprintw(form, 15, 3, "Telefono:");
            leer_cadena_obligatoria(form, 15, 20, sucursal.telefono, sizeof(sucursal.telefono), VAL_ALFANUMERICO);
            mvwprintw(form, 17, 3, "Encargado:");
            leer_cadena_obligatoria(form, 17, 20, sucursal.encargado, sizeof(sucursal.encargado), VAL_ALFANUMERICO);
            mvwprintw(form, 19, 3, "Centro de acopio (1 si / 0 no):");
            tmp[0] = sucursal.es_centro_acopio ? '1' : '0';
            tmp[1] = '\0';
            leer_cadena_obligatoria(form, 19, 36, tmp, sizeof(tmp), VAL_NUMERICO);
            sucursal.es_centro_acopio = tmp[0] == '1' ? 1 : 0;
            if (ui_formulario_cancelado()) {
                ui_esperar(form, "Edicion cancelada; no se guardaron cambios.");
            } else if (!sucursal.codigo_sucursal[0] || !sucursal.nombre_sucursal[0] ||
                       !sucursal.ciudad_municipio[0] || !sucursal.direccion[0] ||
                       !sucursal.telefono[0] || !sucursal.encargado[0] ||
                       (tmp[0] != '0' && tmp[0] != '1')) {
                ui_esperar(form, "Complete los campos y elija 1 o 0 para centro de acopio.");
            } else if (pers_reemplazar("data/sucursales.dat", &sucursal, sizeof(sucursal), indice)) {
                auditoria_registrar("editar sucursal", sucursal.nombre_sucursal);
                ui_esperar(form, "Sucursal actualizada correctamente.");
            } else ui_esperar(form, "No se pudo actualizar la sucursal.");
        }
    }
    delwin(form);
}

static void sucursal_estado_formulario(void) {
    WINDOW *form = ui_pantalla_formulario("ACTIVAR O DESACTIVAR SUCURSAL", "La operacion conserva el historial y los envios asociados");
    char tmp[25] = "";
    int i, n, encontrado = 0;
    if (!form) return;
    mvwprintw(form, 6, 3, "ID de sucursal:");
    leer_cadena_obligatoria(form, 6, 21, tmp, sizeof(tmp), VAL_NUMERICO);
    if (!ui_formulario_cancelado() && tmp[0]) {
        n = pers_cargar_sucursales();
        for (i = 0; i < n; i++) {
            Sucursal sucursal;
            if (pers_leer("data/sucursales.dat", &sucursal, sizeof(sucursal), i) && sucursal.id_sucursal == atoi(tmp)) {
                sucursal.activo = !sucursal.activo;
                if (pers_reemplazar("data/sucursales.dat", &sucursal, sizeof(sucursal), i)) {
                    auditoria_registrar(sucursal.activo ? "reactivar sucursal" : "desactivar sucursal", sucursal.nombre_sucursal);
                    ui_esperar(form, sucursal.activo ? "Sucursal activada." : "Sucursal desactivada.");
                } else ui_esperar(form, "No se pudo actualizar la sucursal.");
                encontrado = 1;
                break;
            }
        }
        if (!encontrado) ui_esperar(form, "No se encontro una sucursal con ese ID.");
    }
    delwin(form);
}

void mod_sucursales_menu(void) {
    WINDOW *win=newwin(LINES-2,COLS-2,1,1);keypad(win,TRUE);
    char filtro[100]="";int buscando=0;
    for(;;){werase(win);ui_marco(win,"MODULO 6 - SUCURSALES");
        mvwprintw(win,2,2,"[N] Nueva  [E] Editar  [X] Estado  [/] Buscar en vivo  [ESC] Volver");
        mvwprintw(win,3,2,"Filtro: %-50.50s%s",filtro,buscando?" (ENTER termina, ESC limpia)":"");
        mvwprintw(win,5,3,"ID");mvwprintw(win,5,9,"CODIGO");mvwprintw(win,5,19,"NOMBRE");
        mvwprintw(win,5,39,"CIUDAD");mvwprintw(win,5,57,"TIPO");mvwprintw(win,5,67,"ESTADO");
        int i,n=pers_cargar_sucursales(),fila=7;
        for(i=0;i<n&&fila<getmaxy(win)-3;i++){Sucursal s;char linea[240];if(pers_leer("data/sucursales.dat",&s,sizeof(s),i)){snprintf(linea,sizeof(linea),"%d %s %s %s %s %s",s.id_sucursal,s.codigo_sucursal,s.nombre_sucursal,s.ciudad_municipio,s.direccion,s.telefono);if(ui_contiene_texto(linea,filtro)){mvwprintw(win,fila,3,"%-4d",s.id_sucursal);mvwprintw(win,fila,9,"%-8.8s",s.codigo_sucursal);mvwprintw(win,fila,19,"%-18.18s",s.nombre_sucursal);mvwprintw(win,fila,39,"%-16.16s",s.ciudad_municipio);mvwprintw(win,fila,57,"%-8s",s.es_centro_acopio?"Acopio":"Atencion");mvwprintw(win,fila,67,"%-8s",s.activo?"Activa":"Inactiva");fila++;}}}
        {const int separadores[]={8,18,38,56,66};ui_tabla_separadores(win,5,getmaxy(win)-3,2,getmaxx(win)-3,separadores,5);}
        wrefresh(win);int c=wgetch(win);if(buscando){ui_busqueda_tecla(filtro,sizeof(filtro),c,&buscando);continue;}if(c=='/'){buscando=1;filtro[0]='\0';continue;}if(c==27)break;
        if(c=='n'||c=='N'||c==KEY_F(1)){
            if (!auth_tiene_permiso(PERM_CREAR)) { ui_esperar(win,"Su rol no puede crear sucursales."); continue; }
            WINDOW *form=ui_pantalla_formulario("REGISTRAR SUCURSAL","Defina los datos de contacto y el tipo de sede");
            if(form){
                Sucursal s;char tmp[25];memset(&s,0,sizeof(s));
                mvwprintw(form,5,3,"Codigo:");leer_cadena_obligatoria(form,5,20,s.codigo_sucursal,sizeof(s.codigo_sucursal),VAL_ALFANUMERICO);
                mvwprintw(form,7,3,"Nombre:");leer_cadena_obligatoria(form,7,20,s.nombre_sucursal,sizeof(s.nombre_sucursal),VAL_ALFANUMERICO);
                mvwprintw(form,9,3,"Ciudad:");leer_cadena_obligatoria(form,9,20,s.ciudad_municipio,sizeof(s.ciudad_municipio),VAL_ALFANUMERICO);
                mvwprintw(form,11,3,"Direccion:");leer_cadena_obligatoria(form,11,20,s.direccion,sizeof(s.direccion),VAL_ALFANUMERICO);
                mvwprintw(form,13,3,"Telefono:");leer_cadena_obligatoria(form,13,20,s.telefono,sizeof(s.telefono),VAL_ALFANUMERICO);
                mvwprintw(form,15,3,"Encargado:");leer_cadena_obligatoria(form,15,20,s.encargado,sizeof(s.encargado),VAL_ALFANUMERICO);
                mvwprintw(form,17,3,"Centro de acopio (1 si / 0 no):");tmp[0]='\0';leer_cadena_obligatoria(form,17,36,tmp,sizeof(tmp),VAL_NUMERICO);s.es_centro_acopio=tmp[0]=='1';
                if (ui_formulario_cancelado()) ui_esperar(form,"Registro cancelado; no se guardo la sucursal.");
                else if(sucursales_nueva(&s))ui_esperar(form,"Sucursal guardada correctamente.");else ui_esperar(form,"No se pudo guardar la sucursal.");
                delwin(form);
                touchwin(win);
            }
        }
        if(c=='e'||c=='E'){
            if (!auth_tiene_permiso(PERM_EDITAR)) ui_esperar(win,"Su rol no puede editar sucursales.");
            else if (auth_autorizar_admin("editar sucursal")) sucursal_editar_formulario();
            touchwin(win);
        }
        if(c=='x'||c=='X'){
            if (!auth_tiene_permiso(PERM_ESTADO)) ui_esperar(win,"Su rol no puede cambiar estados de sucursales.");
            else if (auth_autorizar_admin("cambiar estado de sucursal")) sucursal_estado_formulario();
            touchwin(win);
        }
    }delwin(win);
}
