#include "mod_envios.h"
#include "persistencia.h"
#include "ui_ncurses.h"
#include "auditoria.h"
#include "auth.h"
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

static int seleccionar_cliente_activo(const char *titulo) {
    char textos[512][128];
    const char *opciones[512];
    int valores[512], i, n = pers_cargar_clientes(), cantidad = 0;
    for (i = 0; i < n && cantidad < 512; i++) {
        Cliente cliente;
        if (pers_leer("data/clientes.dat", &cliente, sizeof(cliente), i) && cliente.activo) {
            snprintf(textos[cantidad], sizeof(textos[cantidad]), "%d | %.58s | %.45s",
                     cliente.id_cliente, cliente.nombre_completo, cliente.ciudad_municipio);
            opciones[cantidad] = textos[cantidad];
            valores[cantidad++] = cliente.id_cliente;
        }
    }
    return ui_seleccionar_opcion(titulo, opciones, valores, cantidad);
}

static int seleccionar_sucursal_activa(const char *titulo) {
    char textos[256][128];
    const char *opciones[256];
    int valores[256], i, n = pers_cargar_sucursales(), cantidad = 0;
    for (i = 0; i < n && cantidad < 256; i++) {
        Sucursal sucursal;
        if (pers_leer("data/sucursales.dat", &sucursal, sizeof(sucursal), i) && sucursal.activo) {
            snprintf(textos[cantidad], sizeof(textos[cantidad]), "%d | %.48s | %.40s",
                     sucursal.id_sucursal, sucursal.nombre_sucursal, sucursal.ciudad_municipio);
            opciones[cantidad] = textos[cantidad];
            valores[cantidad++] = sucursal.id_sucursal;
        }
    }
    return ui_seleccionar_opcion(titulo, opciones, valores, cantidad);
}

int envios_buscar_por_id(int id, Envio *e) { return pers_buscar_envio_id(id, e); }

int envios_nuevo(Envio *e) {
    Cliente remitente, destinatario; Sucursal origen, destino;
    if (!e || !e->descripcion_paquete[0] ||
        (e->tipo_servicio != 1 && e->tipo_servicio != 2) ||
        e->peso_kg <= 0 || e->largo_cm <= 0 || e->ancho_cm <= 0 || e->alto_cm <= 0 ||
        e->valor_declarado < 0 || (e->metodo_pago != 1 && e->metodo_pago != 2)) return 0;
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
    WINDOW *win = newwin(LINES - 2, COLS - 2, 1, 1);
    char filtro[100] = "";
    int buscando = 0;
    keypad(win, TRUE);
    for (;;) {
        werase(win); ui_marco(win, "MODULO 2 - ADMISION DE ENVIOS");
        mvwprintw(win,2,2,"[N] Nueva guia  [B] Buscar ID  [/] Buscar en vivo  [ESC] Volver");
        mvwprintw(win,3,2,"Filtro: %-55.55s%s",filtro,buscando?" (ENTER termina, ESC limpia)":"");
        mvwprintw(win,5,3,"ID");mvwprintw(win,5,9,"GUIA");mvwprintw(win,5,27,"ESTADO");
        mvwprintw(win,5,39,"PESO KG");mvwprintw(win,5,49,"COSTO L");mvwprintw(win,5,60,"FECHA");
        int i,n=pers_cargar_envios(),fila=7;
        for(i=0;i<n&&fila<getmaxy(win)-3;i++){Envio e;char linea[180];if(pers_leer("data/envios.dat",&e,sizeof(e),i)){snprintf(linea,sizeof(linea),"%d %s %d %.2f %.2f %s",e.id_envio,e.codigo_guia,e.estado_actual,e.peso_kg,e.costo_envio,e.fecha_admision);if(ui_contiene_texto(linea,filtro)){mvwprintw(win,fila,3,"%-4d",e.id_envio);mvwprintw(win,fila,9,"%-16.16s",e.codigo_guia);mvwprintw(win,fila,27,"%-10.10s",e.estado_actual==4?"Entregado":e.estado_actual==2?"En ruta":"En proceso");mvwprintw(win,fila,39,"%7.2f",e.peso_kg);mvwprintw(win,fila,49,"L %8.2f",e.costo_envio);mvwprintw(win,fila,60,"%-12.12s",e.fecha_admision);fila++;}}}
        {const int separadores[]={8,26,38,48,59};ui_tabla_separadores(win,5,getmaxy(win)-3,2,getmaxx(win)-3,separadores,5);}
        wrefresh(win); int c=wgetch(win);
        if (buscando) { ui_busqueda_tecla(filtro, sizeof(filtro), c, &buscando); continue; }
        if(c==27)break;
        if (c == '/') { buscando = 1; filtro[0] = '\0'; continue; }
        if(c=='n'||c=='N'||c==KEY_F(1)){
            if (!auth_tiene_permiso(PERM_CREAR)) { ui_esperar(win,"Su rol no puede crear envios."); continue; }
            WINDOW *form = ui_pantalla_formulario("ADMISION DE ENVIO", "Consulte los ID en Clientes y Sucursales antes de continuar");
            if (form) {
                Envio e; memset(&e,0,sizeof(e)); char tmp[25];
                mvwprintw(form,5,3,"Remitente (seleccione):"); e.id_remitente=seleccionar_cliente_activo("SELECCIONAR REMITENTE"); touchwin(form); wrefresh(form);
                mvwprintw(form,6,3,"Destinatario (seleccione):"); e.id_destinatario=seleccionar_cliente_activo("SELECCIONAR DESTINATARIO"); touchwin(form); wrefresh(form);
                mvwprintw(form,5,43,"Origen (seleccione):"); e.id_sucursal_origen=seleccionar_sucursal_activa("SELECCIONAR SUCURSAL DE ORIGEN"); touchwin(form); wrefresh(form);
                mvwprintw(form,6,43,"Destino (seleccione):"); e.id_sucursal_destino=seleccionar_sucursal_activa("SELECCIONAR SUCURSAL DE DESTINO"); touchwin(form); wrefresh(form);
                mvwprintw(form,8,3,"Descripcion del paquete:"); leer_cadena_obligatoria(form,8,28,e.descripcion_paquete,sizeof(e.descripcion_paquete),VAL_ALFANUMERICO);
                mvwprintw(form,10,3,"Servicio (1 estandar / 2 express):"); tmp[0]='\0'; leer_cadena_obligatoria(form,10,39,tmp,sizeof(tmp),VAL_NUMERICO); e.tipo_servicio=tmp[0]?atoi(tmp):0;
                mvwprintw(form,12,3,"Peso kg:"); tmp[0]='\0'; leer_cadena_obligatoria(form,12,13,tmp,sizeof(tmp),VAL_DECIMAL); e.peso_kg=tmp[0]?(float)atof(tmp):0;
                mvwprintw(form,12,29,"Largo cm:"); tmp[0]='\0'; leer_cadena_obligatoria(form,12,39,tmp,sizeof(tmp),VAL_DECIMAL); e.largo_cm=tmp[0]?(float)atof(tmp):0;
                mvwprintw(form,12,53,"Ancho cm:"); tmp[0]='\0'; leer_cadena_obligatoria(form,12,63,tmp,sizeof(tmp),VAL_DECIMAL); e.ancho_cm=tmp[0]?(float)atof(tmp):0;
                mvwprintw(form,14,3,"Alto cm:"); tmp[0]='\0'; leer_cadena_obligatoria(form,14,13,tmp,sizeof(tmp),VAL_DECIMAL); e.alto_cm=tmp[0]?(float)atof(tmp):0;
                mvwprintw(form,14,29,"Valor declarado L:"); tmp[0]='\0'; leer_cadena_obligatoria(form,14,49,tmp,sizeof(tmp),VAL_DECIMAL); e.valor_declarado=tmp[0]?(float)atof(tmp):0;
                mvwprintw(form,16,3,"Pago (1 en origen / 2 contra entrega):"); tmp[0]='\0'; leer_cadena_obligatoria(form,16,43,tmp,sizeof(tmp),VAL_NUMERICO); e.metodo_pago=tmp[0]?atoi(tmp):0;
                if (ui_formulario_cancelado()) {
                    ui_esperar(form, "Registro cancelado; no se creo el envio.");
                } else if(envios_nuevo(&e)) {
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
                leer_cadena_obligatoria(form, 6, 20, tmp, sizeof(tmp), VAL_NUMERICO);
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
