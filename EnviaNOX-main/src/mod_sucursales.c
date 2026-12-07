#include "mod_sucursales.h"
#include "persistencia.h"
#include "ui_ncurses.h"
#include "auditoria.h"
#include <string.h>
#include <stdlib.h>

int sucursales_nueva(Sucursal *s) {
    s->id_sucursal=pers_cargar_sucursales()+1; s->activo=1;
    if (!pers_escribir("data/sucursales.dat",s,sizeof(*s))) return 0;
    auditoria_registrar("crear sucursal", s->nombre_sucursal);
    return 1;
}

void mod_sucursales_menu(void) {
    WINDOW *win=newwin(LINES-2,COLS-2,1,1);keypad(win,TRUE);
    for(;;){werase(win);ui_marco(win,"MODULO 6 - SUCURSALES");
        mvwprintw(win,2,2,"[N] Nueva sucursal  [ESC] Volver");
        mvwprintw(win,3,2,"ID | Codigo | Nombre | Ciudad | Activo");
        int i,n=pers_cargar_sucursales(),fila=4;
        for(i=0;i<n&&fila<LINES-4;i++){Sucursal s;if(pers_leer("data/sucursales.dat",&s,sizeof(s),i))mvwprintw(win,fila++,2,"%d | %s | %s | %s | %s",s.id_sucursal,s.codigo_sucursal,s.nombre_sucursal,s.ciudad_municipio,s.activo?"Activa":"Cerrada");}
        wrefresh(win);int c=wgetch(win);if(c==27)break;
        if(c=='n'||c=='N'||c==KEY_F(1)){
            WINDOW *form=ui_pantalla_formulario("REGISTRAR SUCURSAL","Defina los datos de contacto y el tipo de sede");
            if(form){
                Sucursal s;char tmp[25];memset(&s,0,sizeof(s));
                mvwprintw(form,5,3,"Codigo:");leer_cadena_segura(form,5,20,s.codigo_sucursal,sizeof(s.codigo_sucursal),VAL_ALFANUMERICO);
                mvwprintw(form,7,3,"Nombre:");leer_cadena_segura(form,7,20,s.nombre_sucursal,sizeof(s.nombre_sucursal),VAL_ALFANUMERICO);
                mvwprintw(form,9,3,"Ciudad:");leer_cadena_segura(form,9,20,s.ciudad_municipio,sizeof(s.ciudad_municipio),VAL_ALFANUMERICO);
                mvwprintw(form,11,3,"Direccion:");leer_cadena_segura(form,11,20,s.direccion,sizeof(s.direccion),VAL_ALFANUMERICO);
                mvwprintw(form,13,3,"Telefono:");leer_cadena_segura(form,13,20,s.telefono,sizeof(s.telefono),VAL_ALFANUMERICO);
                mvwprintw(form,15,3,"Encargado:");leer_cadena_segura(form,15,20,s.encargado,sizeof(s.encargado),VAL_ALFANUMERICO);
                mvwprintw(form,17,3,"Centro de acopio (1 si / 0 no):");tmp[0]='\0';leer_cadena_segura(form,17,36,tmp,sizeof(tmp),VAL_NUMERICO);s.es_centro_acopio=tmp[0]=='1';
                if(sucursales_nueva(&s))ui_esperar(form,"Sucursal guardada correctamente.");else ui_esperar(form,"No se pudo guardar la sucursal.");
                delwin(form);
                touchwin(win);
            }
        }
    }delwin(win);
}
