#include "mod_despachos.h"
#include "persistencia.h"
#include "ui_ncurses.h"
#include "auditoria.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

int despachos_crear(Despacho *d) {
    UnidadFlota u; Envio e;
    if (!pers_buscar_unidad_id(d->id_unidad_flota, &u) ||
        u.estado_operativo == 3 ||
        !pers_buscar_envio_id(d->id_envio, &e)) return 0;
    float peso_asignado = e.peso_kg;
    int i, n = pers_cargar_despachos();
    for (i = 0; i < n; i++) {
        Despacho existente;
        if (pers_leer("data/despachos.dat", &existente, sizeof(existente), i) &&
            existente.activo && existente.estado_despacho == 1 &&
            existente.id_unidad_flota == d->id_unidad_flota) {
            Envio incluido;
            if (pers_buscar_envio_id(existente.id_envio, &incluido))
                peso_asignado += incluido.peso_kg;
        }
    }
    if (peso_asignado > u.capacidad_max_kg) return 0;

    d->id_despacho = n + 1;
    d->activo = 1;
    d->estado_despacho = 1;
    if (!d->codigo_ruta[0]) {
        time_t t=time(NULL);struct tm *tm=localtime(&t);
        char fecha[9];strftime(fecha,sizeof(fecha),"%Y%m%d",tm);
        snprintf(d->codigo_ruta,sizeof(d->codigo_ruta),"RUT-%s-%02d",fecha,d->id_despacho);
    }
    if (!d->fecha_salida[0]) {
        time_t t=time(NULL);struct tm *tm=localtime(&t);
        strftime(d->fecha_salida,sizeof(d->fecha_salida),"%Y-%m-%d %H:%M",tm);
    }
    if (!pers_escribir("data/despachos.dat", d, sizeof(*d))) return 0;

    int j;
    for (j = 0; j < pers_cargar_envios(); j++) {
        if (pers_leer("data/envios.dat", &e, sizeof(e), j) && e.id_envio == d->id_envio) {
            e.estado_actual = 2;
            pers_reemplazar("data/envios.dat", &e, sizeof(e), j);
            break;
        }
    }
    for (j = 0; j < pers_cargar_flota(); j++) {
        if (pers_leer("data/flota.dat", &u, sizeof(u), j) && u.id_unidad == d->id_unidad_flota) {
            u.estado_operativo = 2;
            pers_reemplazar("data/flota.dat", &u, sizeof(u), j);
            break;
        }
    }
    auditoria_registrar("crear despacho", d->codigo_ruta);
    return 1;
}

void mod_despachos_menu(void) {
    WINDOW *win=newwin(LINES-2,COLS-2,1,1);keypad(win,TRUE);
    for(;;){werase(win);ui_marco(win,"MODULO 4 - ASIGNACION Y ENRUTAMIENTO");
        mvwprintw(win,2,2,"[N] Crear despacho  [ESC] Volver");
        mvwprintw(win,3,2,"Ruta | Unidad | Guia ID | Estado");
        int i,n=pers_cargar_despachos(),fila=4;
        for(i=0;i<n&&fila<LINES-4;i++){Despacho d;if(pers_leer("data/despachos.dat",&d,sizeof(d),i))mvwprintw(win,fila++,2,"%s | %d | %d | %d",d.codigo_ruta,d.id_unidad_flota,d.id_envio,d.estado_despacho);}
        wrefresh(win);int c=wgetch(win);if(c==27)break;
        if(c=='n'||c=='N'||c==KEY_F(1)){
            WINDOW *form=ui_pantalla_formulario("CREAR DESPACHO","El sistema valida la capacidad disponible de la unidad");
            if(form){
                Despacho d;char tmp[25];memset(&d,0,sizeof(d));
                mvwprintw(form,6,3,"Unidad de flota ID:");tmp[0]='\0';leer_cadena_segura(form,6,24,tmp,sizeof(tmp),VAL_NUMERICO);d.id_unidad_flota=tmp[0]?atoi(tmp):0;
                mvwprintw(form,8,3,"Envio ID:");tmp[0]='\0';leer_cadena_segura(form,8,24,tmp,sizeof(tmp),VAL_NUMERICO);d.id_envio=tmp[0]?atoi(tmp):0;
                mvwprintw(form,10,3,"Zona de destino:");leer_cadena_segura(form,10,24,d.zona_destino,sizeof(d.zona_destino),VAL_ALFANUMERICO);
                mvwprintw(form,12,3,"Observaciones:");leer_cadena_segura(form,12,24,d.observaciones,sizeof(d.observaciones),VAL_ALFANUMERICO);
                if(despachos_crear(&d))ui_esperar(form,"Despacho creado y envio asignado a ruta.");
                else ui_esperar(form,"No se creo: verifique unidad, envio y capacidad disponible.");
                delwin(form);
                touchwin(win);
            }
        }
    }delwin(win);
}
