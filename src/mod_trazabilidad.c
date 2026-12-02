#include "mod_trazabilidad.h"
#include "persistencia.h"
#include "ui_ncurses.h"
#include "auth.h"
#include "auditoria.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>

int trazabilidad_cambiar_estado(int id_envio, int nuevo_estado, int id_sucursal, int id_usuario,
                                const char *receptor, const char *comentario) {
    if (nuevo_estado < 1 || nuevo_estado > 6) return 0;
    Envio e;
    if (!pers_buscar_envio_id(id_envio, &e)) return 0;
    Sucursal s; if (!pers_buscar_sucursal_id(id_sucursal, &s)) return 0;

    MovimientoEstado m; memset(&m,0,sizeof(m));
    m.id_movimiento=pers_cargar_movimientos()+1;
    m.id_envio=id_envio;
    strcpy(m.codigo_guia,e.codigo_guia);
    m.estado_anterior=e.estado_actual;
    m.estado_nuevo=nuevo_estado;
    m.id_sucursal_evento=id_sucursal;
    m.id_usuario_registra=id_usuario;
    time_t t=time(NULL);struct tm *tm=localtime(&t);
    strftime(m.fecha_hora,sizeof(m.fecha_hora),"%Y-%m-%d %H:%M",tm);
    if(receptor)strncpy(m.receptor_final,receptor,sizeof(m.receptor_final)-1);
    if(comentario)strncpy(m.comentario,comentario,sizeof(m.comentario)-1);
    if(!pers_escribir("data/historial_estados.dat",&m,sizeof(m)))return 0;

    int i,n=pers_cargar_envios();
    for(i=0;i<n;i++){
        if(pers_leer("data/envios.dat",&e,sizeof(e),i)&&e.id_envio==id_envio){
            e.estado_actual=nuevo_estado;
            if(nuevo_estado==4)strcpy(e.fecha_entrega,m.fecha_hora);
            pers_reemplazar("data/envios.dat",&e,sizeof(e),i);
            if(nuevo_estado==4){
                Cliente remitente, destinatario;
                (void)remitente;(void)destinatario;
            }
            auditoria_registrar("cambiar estado de envio", e.codigo_guia);
            return 1;
        }
    }
    return 0;
}

void mod_trazabilidad_menu(void){
    WINDOW *win=newwin(LINES-2,COLS-2,1,1);keypad(win,TRUE);
    for(;;){werase(win);ui_marco(win,"MODULO 5 - TRAZABILIDAD");
        mvwprintw(win,2,2,"[N] Registrar movimiento  [ESC] Volver");
        mvwprintw(win,3,2,"1 Almacen | 2 En Ruta | 3 Sucursal Destino | 4 Entregado | 5 Incidencia | 6 Devuelto");
        mvwprintw(win,5,2,"Movimientos registrados:");
        int i,n=pers_cargar_movimientos(),fila=6;
        for(i=0;i<n&&fila<LINES-4;i++){MovimientoEstado m;if(pers_leer("data/historial_estados.dat",&m,sizeof(m),i))mvwprintw(win,fila++,2,"%d | %s | %d -> %d | %s",m.id_movimiento,m.codigo_guia,m.estado_anterior,m.estado_nuevo,m.fecha_hora);}
        wrefresh(win);int c=wgetch(win);if(c==27)break;
        if(c=='n'||c=='N'||c==KEY_F(1)){
            WINDOW *form=ui_pantalla_formulario("REGISTRAR MOVIMIENTO","Estados: 1 almacen, 2 en ruta, 3 destino, 4 entregado, 5 incidencia, 6 devuelto");
            if(form){
                char tmp[25];int id,nuevo,sucursal;
                mvwprintw(form,6,3,"Envio ID:");tmp[0]='\0';leer_cadena_segura(form,6,19,tmp,sizeof(tmp),VAL_NUMERICO);id=tmp[0]?atoi(tmp):0;
                mvwprintw(form,8,3,"Nuevo estado (1-6):");tmp[0]='\0';leer_cadena_segura(form,8,23,tmp,sizeof(tmp),VAL_NUMERICO);nuevo=tmp[0]?atoi(tmp):1;
                mvwprintw(form,10,3,"Sucursal del evento ID:");tmp[0]='\0';leer_cadena_segura(form,10,27,tmp,sizeof(tmp),VAL_NUMERICO);sucursal=tmp[0]?atoi(tmp):0;
                char receptor[60]="",comentario[100]="";
                mvwprintw(form,12,3,"Receptor final:");leer_cadena_segura(form,12,19,receptor,sizeof(receptor),VAL_ALFANUMERICO);
                mvwprintw(form,14,3,"Comentario:");leer_cadena_segura(form,14,19,comentario,sizeof(comentario),VAL_ALFANUMERICO);
                Usuario *u=auth_sesion_actual();
                if(trazabilidad_cambiar_estado(id,nuevo,sucursal,u->id_usuario,receptor,comentario)){
                    ui_esperar(form,"Movimiento registrado correctamente.");
                    if(nuevo==4){
                        Envio e;if(pers_buscar_envio_id(id,&e)){
                            int j,nflota=pers_cargar_despachos();
                            for(j=0;j<nflota;j++){
                                Despacho d;
                                if(pers_leer("data/despachos.dat",&d,sizeof(d),j)&&d.id_envio==id&&d.activo){
                                    UnidadFlota u2;
                                    int k, nunidades=pers_cargar_flota();
                                    for(k=0;k<nunidades;k++){
                                        if(pers_leer("data/flota.dat",&u2,sizeof(u2),k)&&u2.id_unidad==d.id_unidad_flota){
                                            u2.entregas_completadas++;
                                            pers_reemplazar("data/flota.dat",&u2,sizeof(u2),k);
                                            break;
                                        }
                                    }
                                }
                            }
                        }
                    }
                }else ui_esperar(form,"No se registro: verifique envio, estado y sucursal.");
                delwin(form);
                touchwin(win);
            }
        }
    }delwin(win);
}
