#ifndef MOD_TRAZABILIDAD_H
#define MOD_TRAZABILIDAD_H
#include "estructuras.h"
void mod_trazabilidad_menu(void);
int trazabilidad_cambiar_estado(int id_envio, int nuevo_estado, int id_sucursal, int id_usuario,
                                const char *receptor, const char *comentario);
#endif
