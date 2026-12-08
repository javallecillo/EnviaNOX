#include "mod_despachos.h"
#include "persistencia.h"
#include "ui_ncurses.h"
#include "auditoria.h"
#include "auth.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

int despachos_crear(Despacho *d) {
    UnidadFlota u; Envio e;
    if (!d || !d->zona_destino[0]) return 0;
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

static int seleccionar_unidad_activa(void) {
    char textos[256][128];
    const char *opciones[256];
    int valores[256], i, n = pers_cargar_flota(), cantidad = 0;
    for (i = 0; i < n && cantidad < 256; i++) {
        UnidadFlota unidad;
        if (pers_leer("data/flota.dat", &unidad, sizeof(unidad), i) && unidad.activo && unidad.estado_operativo != 3) {
            snprintf(textos[cantidad], sizeof(textos[cantidad]), "%d | %.28s | %s | %.1f kg",
                     unidad.id_unidad, unidad.nombre_repartidor, unidad.placa_vehiculo, unidad.capacidad_max_kg);
            opciones[cantidad] = textos[cantidad];
            valores[cantidad++] = unidad.id_unidad;
        }
    }
    return ui_seleccionar_opcion("SELECCIONAR UNIDAD DE FLOTA", opciones, valores, cantidad);
}

static int seleccionar_envio_disponible(void) {
    char textos[512][128];
    const char *opciones[512];
    int valores[512], i, n = pers_cargar_envios(), cantidad = 0;
    for (i = 0; i < n && cantidad < 512; i++) {
        Envio envio;
        Cliente remitente;
        char nombre[50] = "Cliente no disponible";
        if (pers_leer("data/envios.dat", &envio, sizeof(envio), i) && envio.activo && envio.estado_actual == 1) {
            if (pers_buscar_cliente_id(envio.id_remitente, &remitente)) snprintf(nombre, sizeof(nombre), "%.49s", remitente.nombre_completo);
            snprintf(textos[cantidad], sizeof(textos[cantidad]), "%s | %.38s | %.1f kg",
                     envio.codigo_guia, nombre, envio.peso_kg);
            opciones[cantidad] = textos[cantidad];
            valores[cantidad++] = envio.id_envio;
        }
    }
    return ui_seleccionar_opcion("SELECCIONAR GUIA DISPONIBLE", opciones, valores, cantidad);
}

static void despacho_editar_formulario(void) {
    WINDOW *form = ui_pantalla_formulario("EDITAR ASIGNACION", "Se editan zona y observaciones; unidad y envio permanecen vinculados");
    char tmp[25] = "";
    Despacho despacho;
    int i, n, indice = -1;
    if (!form) return;
    mvwprintw(form, 5, 3, "ID de asignacion:");
    leer_cadena_obligatoria(form, 5, 23, tmp, sizeof(tmp), VAL_NUMERICO);
    if (ui_formulario_cancelado()) {
        ui_esperar(form, "Edicion cancelada.");
    } else if (tmp[0]) {
        n = pers_cargar_despachos();
        for (i = 0; i < n; i++) {
            if (pers_leer("data/despachos.dat", &despacho, sizeof(despacho), i) &&
                despacho.id_despacho == atoi(tmp) && despacho.activo) {
                indice = i;
                break;
            }
        }
        if (indice < 0) {
            ui_esperar(form, "No se encontro una asignacion activa con ese ID.");
        } else {
            mvwprintw(form, 7, 3, "Zona de destino:");
            leer_cadena_obligatoria(form, 7, 24, despacho.zona_destino, sizeof(despacho.zona_destino), VAL_ALFANUMERICO);
            mvwprintw(form, 9, 3, "Observaciones:");
            leer_cadena_obligatoria(form, 9, 24, despacho.observaciones, sizeof(despacho.observaciones), VAL_ALFANUMERICO);
            if (ui_formulario_cancelado()) {
                ui_esperar(form, "Edicion cancelada; no se guardaron cambios.");
            } else if (!despacho.zona_destino[0]) {
                ui_esperar(form, "La zona de destino es obligatoria.");
            } else if (pers_reemplazar("data/despachos.dat", &despacho, sizeof(despacho), indice)) {
                auditoria_registrar("editar despacho", despacho.codigo_ruta);
                ui_esperar(form, "Asignacion actualizada correctamente.");
            } else ui_esperar(form, "No se pudo actualizar la asignacion.");
        }
    }
    delwin(form);
}

void mod_despachos_menu(void) {
    WINDOW *win=newwin(LINES-2,COLS-2,1,1);keypad(win,TRUE);
    char filtro[100]="";int buscando=0;
    for(;;){werase(win);ui_marco(win,"MODULO 4 - ASIGNACION Y ENRUTAMIENTO");
        mvwprintw(win,2,2,"[N] Crear  [E] Editar  [/] Buscar en vivo  [ESC] Volver");
        mvwprintw(win,3,2,"Filtro: %-50.50s%s",filtro,buscando?" (ENTER termina, ESC limpia)":"");
        mvwprintw(win,5,3,"RUTA");mvwprintw(win,5,21,"REPARTIDOR");mvwprintw(win,5,39,"PLACA");
        mvwprintw(win,5,51,"GUIA");mvwprintw(win,5,68,"ESTADO");
        int i,n=pers_cargar_despachos(),fila=7;
        for(i=0;i<n&&fila<getmaxy(win)-3;i++){Despacho d;UnidadFlota unidad;Envio envio;char repartidor[60]="Unidad no disponible",placa[15]="-",guia[20]="Envio no disponible",linea[180];if(pers_leer("data/despachos.dat",&d,sizeof(d),i)){if(pers_buscar_unidad_id(d.id_unidad_flota,&unidad)){snprintf(repartidor,sizeof(repartidor),"%.59s",unidad.nombre_repartidor);snprintf(placa,sizeof(placa),"%.14s",unidad.placa_vehiculo);}if(pers_buscar_envio_id(d.id_envio,&envio))snprintf(guia,sizeof(guia),"%.19s",envio.codigo_guia);snprintf(linea,sizeof(linea),"%d %s %s %s %s %s %d",d.id_despacho,d.codigo_ruta,repartidor,placa,guia,d.zona_destino,d.estado_despacho);if(ui_contiene_texto(linea,filtro)){mvwprintw(win,fila,3,"%-16.16s",d.codigo_ruta);mvwprintw(win,fila,21,"%-16.16s",repartidor);mvwprintw(win,fila,39,"%-10.10s",placa);mvwprintw(win,fila,51,"%-15.15s",guia);mvwprintw(win,fila,68,"%-7.7s",d.estado_despacho==1?"En ruta":d.estado_despacho==2?"Completo":"Cancelado");fila++;}}}
        {const int separadores[]={20,38,50,67};ui_tabla_separadores(win,5,getmaxy(win)-3,2,getmaxx(win)-3,separadores,4);}
        wrefresh(win);int c=wgetch(win);if(buscando){ui_busqueda_tecla(filtro,sizeof(filtro),c,&buscando);continue;}if(c=='/'){buscando=1;filtro[0]='\0';continue;}if(c==27)break;
        if(c=='n'||c=='N'||c==KEY_F(1)){
            if (!auth_tiene_permiso(PERM_CREAR)) { ui_esperar(win,"Su rol no puede crear asignaciones."); continue; }
            WINDOW *form=ui_pantalla_formulario("CREAR DESPACHO","El sistema valida la capacidad disponible de la unidad");
            if(form){
                Despacho d;memset(&d,0,sizeof(d));
                mvwprintw(form,6,3,"Unidad de flota (seleccione):");d.id_unidad_flota=seleccionar_unidad_activa();touchwin(form);wrefresh(form);
                mvwprintw(form,8,3,"Guia disponible (seleccione):");d.id_envio=seleccionar_envio_disponible();touchwin(form);wrefresh(form);
                mvwprintw(form,10,3,"Zona de destino:");leer_cadena_obligatoria(form,10,24,d.zona_destino,sizeof(d.zona_destino),VAL_ALFANUMERICO);
                mvwprintw(form,12,3,"Observaciones:");leer_cadena_obligatoria(form,12,24,d.observaciones,sizeof(d.observaciones),VAL_ALFANUMERICO);
                if (ui_formulario_cancelado()) ui_esperar(form,"Registro cancelado; no se creo el despacho.");
                else if(despachos_crear(&d))ui_esperar(form,"Despacho creado y envio asignado a ruta.");
                else ui_esperar(form,"No se creo: verifique unidad, envio y capacidad disponible.");
                delwin(form);
                touchwin(win);
            }
        }
        if(c=='e'||c=='E'){
            if (!auth_tiene_permiso(PERM_EDITAR)) ui_esperar(win,"Su rol no puede editar asignaciones.");
            else if (auth_autorizar_admin("editar asignacion")) despacho_editar_formulario();
            touchwin(win);
        }
    }delwin(win);
}
