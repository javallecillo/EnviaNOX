#include "mod_trazabilidad.h"
#include "persistencia.h"
#include "ui_ncurses.h"
#include "auth.h"
#include "auditoria.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>

static int seleccionar_envio_activo(void) {
    char textos[512][128];
    const char *opciones[512];
    int valores[512], i, n = pers_cargar_envios(), cantidad = 0;
    for (i = 0; i < n && cantidad < 512; i++) {
        Envio envio;
        if (pers_leer("data/envios.dat", &envio, sizeof(envio), i) && envio.activo) {
            snprintf(textos[cantidad], sizeof(textos[cantidad]), "%s | estado %d | L %.2f",
                     envio.codigo_guia, envio.estado_actual, envio.costo_envio);
            opciones[cantidad] = textos[cantidad];
            valores[cantidad++] = envio.id_envio;
        }
    }
    return ui_seleccionar_opcion("SELECCIONAR GUIA", opciones, valores, cantidad);
}

static int seleccionar_sucursal_activa(void) {
    char textos[256][128];
    const char *opciones[256];
    int valores[256], i, n = pers_cargar_sucursales(), cantidad = 0;
    for (i = 0; i < n && cantidad < 256; i++) {
        Sucursal sucursal;
        if (pers_leer("data/sucursales.dat", &sucursal, sizeof(sucursal), i) && sucursal.activo) {
            snprintf(textos[cantidad], sizeof(textos[cantidad]), "%d | %.50s | %.38s",
                     sucursal.id_sucursal, sucursal.nombre_sucursal, sucursal.ciudad_municipio);
            opciones[cantidad] = textos[cantidad];
            valores[cantidad++] = sucursal.id_sucursal;
        }
    }
    return ui_seleccionar_opcion("SELECCIONAR SUCURSAL DEL EVENTO", opciones, valores, cantidad);
}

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
    char filtro[100]="";int buscando=0;
    for(;;){werase(win);ui_marco(win,"MODULO 5 - TRAZABILIDAD");
        mvwprintw(win,2,2,"[N] Registrar movimiento  [/] Buscar en vivo  [ESC] Volver");
        mvwprintw(win,3,2,"1 Almacen | 2 En Ruta | 3 Sucursal Destino | 4 Entregado | 5 Incidencia | 6 Devuelto");
        mvwprintw(win,4,2,"Filtro: %-55.55s%s",filtro,buscando?" (ENTER termina, ESC limpia)":"");
        mvwprintw(win,6,3,"ID");mvwprintw(win,6,9,"GUIA");
        mvwprintw(win,6,28,"ESTADO");mvwprintw(win,6,39,"FECHA Y HORA");
        int i,n=pers_cargar_movimientos(),fila=8;
        for(i=0;i<n&&fila<getmaxy(win)-4;){
            MovimientoEstado m;
            if(pers_leer("data/historial_estados.dat",&m,sizeof(m),i)){
                Sucursal sucursal;
                Usuario usuario;
                char nombre_sucursal[60],nombre_usuario[30],linea[360];
                if(pers_buscar_sucursal_id(m.id_sucursal_evento,&sucursal))snprintf(nombre_sucursal,sizeof(nombre_sucursal),"%s",sucursal.nombre_sucursal);
                else snprintf(nombre_sucursal,sizeof(nombre_sucursal),"Sucursal %d",m.id_sucursal_evento);
                if(pers_buscar_usuario_id(m.id_usuario_registra,&usuario))snprintf(nombre_usuario,sizeof(nombre_usuario),"%s",usuario.username);
                else snprintf(nombre_usuario,sizeof(nombre_usuario),"Usuario %d",m.id_usuario_registra);
                snprintf(linea,sizeof(linea),"%d %s %d %d %s %s %s %s",m.id_movimiento,m.codigo_guia,m.estado_anterior,m.estado_nuevo,m.fecha_hora,nombre_sucursal,nombre_usuario,m.comentario);
                if(ui_contiene_texto(linea,filtro)){
                    mvwprintw(win,fila,3,"%-4d",m.id_movimiento);
                    mvwprintw(win,fila,9,"%-18.18s",m.codigo_guia);
                    mvwprintw(win,fila,28,"%d -> %-2d",m.estado_anterior,m.estado_nuevo);
                    mvwprintw(win,fila,39,"%-16.16s",m.fecha_hora);
                    fila++;
                    if(fila<getmaxy(win)-3){mvwprintw(win,fila,9,"SUC %.13s",nombre_sucursal);mvwprintw(win,fila,28,"USR %.8s",nombre_usuario);mvwprintw(win,fila,39,"COM %.35s",m.comentario);fila++;}
                }
            }
            i++;
        }
        {const int separadores[]={8,27,38};ui_tabla_separadores(win,6,getmaxy(win)-3,2,getmaxx(win)-3,separadores,3);}
        wrefresh(win);int c=wgetch(win);if(buscando){ui_busqueda_tecla(filtro,sizeof(filtro),c,&buscando);continue;}if(c=='/'){buscando=1;filtro[0]='\0';continue;}if(c==27)break;
        if(c=='n'||c=='N'||c==KEY_F(1)){
            if (!auth_tiene_permiso(PERM_EDITAR)) { ui_esperar(win,"Su rol no puede cambiar el estado de los envios."); continue; }
            if (!auth_autorizar_admin("cambiar estado de envio")) continue;
            WINDOW *form=ui_pantalla_formulario("REGISTRAR MOVIMIENTO","Estados: 1 almacen, 2 en ruta, 3 destino, 4 entregado, 5 incidencia, 6 devuelto");
            if(form){
                char tmp[25];int id,nuevo,sucursal;
                mvwprintw(form,6,3,"Envio (seleccione guia):");id=seleccionar_envio_activo();touchwin(form);wrefresh(form);
                mvwprintw(form,8,3,"Nuevo estado (1-6):");tmp[0]='\0';leer_cadena_obligatoria(form,8,23,tmp,sizeof(tmp),VAL_NUMERICO);nuevo=tmp[0]?atoi(tmp):0;
                mvwprintw(form,10,3,"Sucursal del evento:");sucursal=seleccionar_sucursal_activa();touchwin(form);wrefresh(form);
                char receptor[60]="",comentario[100]="";
                mvwprintw(form,12,3,"Receptor final:");leer_cadena_obligatoria(form,12,19,receptor,sizeof(receptor),VAL_ALFANUMERICO);
                mvwprintw(form,14,3,"Comentario:");leer_cadena_obligatoria(form,14,19,comentario,sizeof(comentario),VAL_ALFANUMERICO);
                Usuario *u=auth_sesion_actual();
                if (ui_formulario_cancelado()) {
                    ui_esperar(form,"Registro cancelado; no se cambio el estado.");
                } else if(trazabilidad_cambiar_estado(id,nuevo,sucursal,u->id_usuario,receptor,comentario)){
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
