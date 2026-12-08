#ifndef ESTRUCTURAS_H
#define ESTRUCTURAS_H

typedef struct {
    int id_usuario;
    char username[25];
    char password[25];
    char nombre_completo[60];
    int rol;
    int id_sucursal_asignada;
    int activo;
} Usuario;

typedef struct {
    int id_cliente;
    char identidad_rtn[20];
    int tipo_cliente;
    char nombre_completo[70];
    char telefono[20];
    char correo[60];
    char ciudad_municipio[40];
    char direccion_exacta[120];
    int envios_realizados;
    char fecha_registro[12];
    int activo;
} Cliente;

typedef struct {
    int id_envio;
    char codigo_guia[20];
    int id_remitente;
    int id_destinatario;
    int id_sucursal_origen;
    int id_sucursal_destino;
    char descripcion_paquete[80];
    int tipo_servicio;
    float peso_kg;
    float largo_cm;
    float ancho_cm;
    float alto_cm;
    float valor_declarado;
    float costo_envio;
    int metodo_pago;
    int estado_actual;
    char fecha_admision[20];
    char fecha_entrega[20];
    int activo;
} Envio;

typedef struct {
    int id_unidad;
    char nombre_repartidor[60];
    char identidad_repartidor[20];
    char licencia_conducir[20];
    char telefono_repartidor[20];
    int tipo_vehiculo;
    char placa_vehiculo[15];
    char marca_modelo[40];
    float capacidad_max_kg;
    int id_sucursal_base;
    int estado_operativo;
    int entregas_completadas;
    int activo;
} UnidadFlota;

typedef struct {
    int id_despacho;
    char codigo_ruta[20];
    int id_unidad_flota;
    int id_envio;
    char zona_destino[50];
    char fecha_salida[20];
    int estado_despacho;
    char observaciones[80];
    int activo;
} Despacho;

typedef struct {
    int id_movimiento;
    int id_envio;
    char codigo_guia[20];
    int estado_anterior;
    int estado_nuevo;
    int id_sucursal_evento;
    int id_usuario_registra;
    char fecha_hora[20];
    char receptor_final[60];
    char comentario[100];
} MovimientoEstado;

typedef struct {
    int id_sucursal;
    char codigo_sucursal[10];
    char nombre_sucursal[50];
    char ciudad_municipio[40];
    char direccion[100];
    char telefono[20];
    char encargado[60];
    int es_centro_acopio;
    int activo;
} Sucursal;

typedef struct {
    int id_liquidacion;
    char fecha_corte[12];
    int id_sucursal;
    int id_unidad_flota;
    int total_envios_procesados;
    int total_entregados;
    int total_incidencias;
    float ingresos_brutos;
    float comision_repartidor;
    float ingreso_neto;
    int id_usuario_cierre;
    char observaciones[80];
} Liquidacion;

typedef struct {
    int id_rol;
    char nombre[40];
    unsigned int permisos;
    int activo;
} RolSistema;

#endif
