#ifndef PERSISTENCIA_H
#define PERSISTENCIA_H

#include <stdio.h>
#include "estructuras.h"

int pers_ensure_directory(const char *path);
int pers_contar(const char *ruta, size_t tamaño_registro);
int pers_leer(const char *ruta, void *registro, size_t tamaño_registro, int indice);
int pers_escribir(const char *ruta, const void *registro, size_t tamaño_registro);
int pers_reemplazar(const char *ruta, const void *registro, size_t tamaño_registro, int indice);

int pers_cargar_usuarios(void);
int pers_cargar_clientes(void);
int pers_cargar_envios(void);
int pers_cargar_flota(void);
int pers_cargar_despachos(void);
int pers_cargar_movimientos(void);
int pers_cargar_sucursales(void);
int pers_cargar_liquidaciones(void);

int pers_buscar_usuario_id(int id, Usuario *resultado);
int pers_buscar_cliente_id(int id, Cliente *resultado);
int pers_buscar_envio_id(int id, Envio *resultado);
int pers_buscar_unidad_id(int id, UnidadFlota *resultado);
int pers_buscar_sucursal_id(int id, Sucursal *resultado);

#endif
