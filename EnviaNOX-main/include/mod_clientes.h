#ifndef MOD_CLIENTES_H
#define MOD_CLIENTES_H
#include "estructuras.h"
void mod_clientes_menu(void);
int clientes_nuevo(Cliente *c);
int clientes_buscar_por_id(int id, Cliente *c);
#endif
