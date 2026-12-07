#include "mod_envios.h"
#include "persistencia.h"
#include "ui_ncurses.h"
#include "auditoria.h"
#include <string.h>
#include <stdio.h>
#include <time.h>
#include <stdlib.h>

float envios_calcular_tarifa(int tipo_servicio, float peso_kg, float valor_declarado) {
    float tarifa = tipo_servicio == 2 ? 130.0f : 80.0f;
    if (peso_kg > 2.0f) tarifa += (peso_kg - 2.0f) * 25.0f;
    if (valor_declarado > 1000.0f) tarifa += valor_declarado * 0.02f;
    return tarifa;
}

int envios_buscar_por_id(int id, Envio *e) { return pers_buscar_envio_id(id, e); }

int envios_nuevo(Envio *e) {
    Cliente remitente, destinatario; Sucursal origen, destino;
    if (!pers_buscar_cliente_id(e->id_remitente, &remitente) ||
        !pers_buscar_cliente_id(e->id_destinatario, &destinatario) ||
        !pers_buscar_sucursal_id(e->id_sucursal_origen, &origen) ||
        !pers_buscar_sucursal_id(e->id_sucursal_destino, &destino)) return 0;
    int n = pers_cargar_envios();
    e->id_envio = n + 1;
    snprintf(e->codigo_guia, sizeof(e->codigo_guia), "NOX-%d-%05d", 2026 + (n / 100000), e->id_envio);
    e->costo_envio = envios_calcular_tarifa(e->tipo_servicio, e->peso_kg, e->valor_declarado);
    e->estado_actual = 1;
    e->activo = 1;
    e->fecha_entrega[0] = '\0';
    time_t t = time(NULL); struct tm *tm = localtime(&t);
    strftime(e->fecha_admision, sizeof(e->fecha_admision), "%Y-%m-%d %H:%M", tm);
    if (!pers_escribir("data/envios.dat", e, sizeof(*e))) return 0;
    auditoria_registrar("crear envio", e->codigo_guia);
    return 1;
}

void mod_envios_menu(void) {
    WINDOW *win = newwin(LINES - 2, COLS - 2, 1, 1); keypad(win, TRUE);
    for (;;) {
        werase(win); ui_marco(win, "MODULO 2 - ADMISION DE ENVIOS");
        mvwprintw(win, 2,2,"[N] Nueva guia  [B] Buscar  [ESC] Volver");
        mvwprintw(win,3,2,"ID | Guia | Estado | Peso | Costo");
        int i,n=pers_cargar_envios(),fila=4;
        for(i=0;i<n&&fila<LINES-4;i++){Envio e; if(pers_leer("data/envios.dat",&e,sizeof(e),i)) mvwprintw(win,fila++,2,"%d | %s | %d | %.2f | L %.2f",e.id_envio,e.codigo_guia,e.estado_actual,e.peso_kg,e.costo_envio);}
        wrefresh(win); int c=wgetch(win); if(c==27)break;
        if(c=='n'||c=='N'||c==KEY_F(1)){
            WINDOW *form = ui_pantalla_formulario("ADMISION DE ENVIO", "Consulte los ID en Clientes y Sucursales antes de continuar");
            if (form) {
                Envio e; memset(&e,0,sizeof(e)); char tmp[25];
                mvwprintw(form,5,3,"Remitente ID:"); tmp[0]='\0'; leer_cadena_segura(form,5,20,tmp,sizeof(tmp),VAL_NUMERICO); e.id_remitente=tmp[0]?atoi(tmp):0;
                mvwprintw(form,6,3,"Destinatario ID:"); tmp[0]='\0'; leer_cadena_segura(form,6,20,tmp,sizeof(tmp),VAL_NUMERICO); e.id_destinatario=tmp[0]?atoi(tmp):0;
                mvwprintw(form,5,43,"Sucursal origen ID:"); tmp[0]='\0'; leer_cadena_segura(form,5,64,tmp,sizeof(tmp),VAL_NUMERICO); e.id_sucursal_origen=tmp[0]?atoi(tmp):0;
                mvwprintw(form,6,43,"Sucursal destino ID:"); tmp[0]='\0'; leer_cadena_segura(form,6,65,tmp,sizeof(tmp),VAL_NUMERICO); e.id_sucursal_destino=tmp[0]?atoi(tmp):0;
                mvwprintw(form,8,3,"Descripcion del paquete:"); leer_cadena_segura(form,8,28,e.descripcion_paquete,sizeof(e.descripcion_paquete),VAL_ALFANUMERICO);
                mvwprintw(form,10,3,"Servicio (1 estandar / 2 express):"); tmp[0]='\0'; leer_cadena_segura(form,10,39,tmp,sizeof(tmp),VAL_NUMERICO); e.tipo_servicio=tmp[0]?atoi(tmp):1;
                mvwprintw(form,12,3,"Peso kg:"); tmp[0]='\0'; leer_cadena_segura(form,12,13,tmp,sizeof(tmp),VAL_DECIMAL); e.peso_kg=tmp[0]?(float)atof(tmp):0;
                mvwprintw(form,12,29,"Largo cm:"); tmp[0]='\0'; leer_cadena_segura(form,12,39,tmp,sizeof(tmp),VAL_DECIMAL); e.largo_cm=tmp[0]?(float)atof(tmp):0;
                mvwprintw(form,12,53,"Ancho cm:"); tmp[0]='\0'; leer_cadena_segura(form,12,63,tmp,sizeof(tmp),VAL_DECIMAL); e.ancho_cm=tmp[0]?(float)atof(tmp):0;
                mvwprintw(form,14,3,"Alto cm:"); tmp[0]='\0'; leer_cadena_segura(form,14,13,tmp,sizeof(tmp),VAL_DECIMAL); e.alto_cm=tmp[0]?(float)atof(tmp):0;
                mvwprintw(form,14,29,"Valor declarado L:"); tmp[0]='\0'; leer_cadena_segura(form,14,49,tmp,sizeof(tmp),VAL_DECIMAL); e.valor_declarado=tmp[0]?(float)atof(tmp):0;
                mvwprintw(form,16,3,"Pago (1 en origen / 2 contra entrega):"); tmp[0]='\0'; leer_cadena_segura(form,16,43,tmp,sizeof(tmp),VAL_NUMERICO); e.metodo_pago=tmp[0]?atoi(tmp):1;
                if(envios_nuevo(&e)) {
                    char mensaje[100];
                    snprintf(mensaje,sizeof(mensaje),"Guia %s creada. Tarifa: L %.2f",e.codigo_guia,e.costo_envio);
                    ui_esperar(form,mensaje);
                } else ui_esperar(form,"No se creo: verifique que los clientes y sucursales esten activos.");
                delwin(form);
                touchwin(win);
            }
        } else if(c=='b'||c=='B'||c==KEY_F(2)){
            WINDOW *form = ui_pantalla_formulario("BUSCAR ENVIO", "Ingrese el ID del envio que desea consultar");
            if (form) {
                char tmp[25] = "";
                Envio e;
                mvwprintw(form, 6, 3, "ID de envio:");
                leer_cadena_segura(form, 6, 20, tmp, sizeof(tmp), VAL_NUMERICO);
                if (tmp[0]) auditoria_registrar("buscar envio", tmp);
                if (tmp[0] && envios_buscar_por_id(atoi(tmp), &e))
                    mvwprintw(form, 9, 3, "%s | Estado %d | L %.2f", e.codigo_guia, e.estado_actual, e.costo_envio);
                else mvwprintw(form, 9, 3, "Envio no encontrado");
                ui_esperar(form, "Presione una tecla para regresar.");
                delwin(form);
                touchwin(win);
            }
        }
    }
    delwin(win);
}
