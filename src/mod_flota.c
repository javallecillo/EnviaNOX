#include "mod_flota.h"
#include "persistencia.h"
#include "ui_ncurses.h"
#include "auditoria.h"
#include <string.h>
#include <stdlib.h>

int flota_nueva_unidad(UnidadFlota *u) {
    Sucursal s;
    if (!pers_buscar_sucursal_id(u->id_sucursal_base, &s)) return 0;
    u->id_unidad = pers_cargar_flota() + 1;
    u->estado_operativo = 1;
    u->entregas_completadas = 0;
    u->activo = 1;
    if (!pers_escribir("data/flota.dat", u, sizeof(*u))) return 0;
    auditoria_registrar("crear unidad de flota", u->placa_vehiculo);
    return 1;
}

void mod_flota_menu(void) {
    WINDOW *win = newwin(LINES-2,COLS-2,1,1); keypad(win,TRUE);
    for (;;) {
        werase(win); ui_marco(win,"MODULO 3 - FLOTA");
        mvwprintw(win,2,2,"[N] Nueva unidad  [X] Baja  [ESC] Volver");
        mvwprintw(win,3,2,"ID | Repartidor | Placa | Estado");
        int i,n=pers_cargar_flota(),fila=4;
        for(i=0;i<n&&fila<LINES-4;i++){UnidadFlota u;if(pers_leer("data/flota.dat",&u,sizeof(u),i))mvwprintw(win,fila++,2,"%d | %s | %s | %d",u.id_unidad,u.nombre_repartidor,u.placa_vehiculo,u.estado_operativo);}
        wrefresh(win); int c=wgetch(win); if(c==27)break;
        if(c=='n'||c=='N'||c==KEY_F(1)){
            WINDOW *form=ui_pantalla_formulario("REGISTRAR UNIDAD Y REPARTIDOR","La sucursal base debe existir y estar activa");
            if(form){
                UnidadFlota u; memset(&u,0,sizeof(u)); char tmp[25];
                mvwprintw(form,5,3,"Nombre del repartidor:");leer_cadena_segura(form,5,27,u.nombre_repartidor,sizeof(u.nombre_repartidor),VAL_ALFANUMERICO);
                mvwprintw(form,7,3,"Identidad:");leer_cadena_segura(form,7,27,u.identidad_repartidor,sizeof(u.identidad_repartidor),VAL_ALFANUMERICO);
                mvwprintw(form,9,3,"Licencia:");leer_cadena_segura(form,9,27,u.licencia_conducir,sizeof(u.licencia_conducir),VAL_ALFANUMERICO);
                mvwprintw(form,11,3,"Telefono:");leer_cadena_segura(form,11,27,u.telefono_repartidor,sizeof(u.telefono_repartidor),VAL_ALFANUMERICO);
                mvwprintw(form,13,3,"Tipo de vehiculo (1/2/3):");tmp[0]='\0';leer_cadena_segura(form,13,31,tmp,sizeof(tmp),VAL_NUMERICO);u.tipo_vehiculo=tmp[0]?atoi(tmp):1;
                mvwprintw(form,15,3,"Placa:");leer_cadena_segura(form,15,27,u.placa_vehiculo,sizeof(u.placa_vehiculo),VAL_ALFANUMERICO);
                mvwprintw(form,17,3,"Marca y modelo:");leer_cadena_segura(form,17,27,u.marca_modelo,sizeof(u.marca_modelo),VAL_ALFANUMERICO);
                mvwprintw(form,19,3,"Capacidad maxima kg:");tmp[0]='\0';leer_cadena_segura(form,19,27,tmp,sizeof(tmp),VAL_DECIMAL);u.capacidad_max_kg=tmp[0]?(float)atof(tmp):0;
                mvwprintw(form,21,3,"Sucursal base ID:");tmp[0]='\0';leer_cadena_segura(form,21,27,tmp,sizeof(tmp),VAL_NUMERICO);u.id_sucursal_base=tmp[0]?atoi(tmp):0;
                if(flota_nueva_unidad(&u))ui_esperar(form,"Unidad registrada correctamente.");else ui_esperar(form,"No se pudo guardar: verifique la sucursal base.");
                delwin(form);
                touchwin(win);
            }
        }
    }
    delwin(win);
}
