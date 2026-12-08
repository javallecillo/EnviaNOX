#ifndef ENVIANOX_AUTH_H
#define ENVIANOX_AUTH_H

#include "estructuras.h"

#define PERM_VER 1u
#define PERM_CREAR 2u
#define PERM_EDITAR 4u
#define PERM_ESTADO 8u
#define PERM_REPORTES 16u
#define PERM_ADMIN 32u
#define PERM_TODOS (PERM_VER | PERM_CREAR | PERM_EDITAR | PERM_ESTADO | PERM_REPORTES | PERM_ADMIN)

void auth_inicializar(void);
int auth_login(Usuario *sesion);
Usuario *auth_sesion_actual(void);
int auth_es_admin(void);
int auth_tiene_permiso(unsigned int permiso);
int auth_autorizar_admin(const char *accion);

#endif
