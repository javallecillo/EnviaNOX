#ifndef MOD_ENVIOS_H
#define MOD_ENVIOS_H
#include "estructuras.h"
void mod_envios_menu(void);
float envios_calcular_tarifa(int tipo_servicio, float peso_kg, float valor_declarado);
int envios_nuevo(Envio *e);
int envios_buscar_por_id(int id, Envio *e);
#endif
