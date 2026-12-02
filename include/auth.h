#ifndef AUTH_H
#define AUTH_H

#include "estructuras.h"

void auth_inicializar(void);
int auth_login(Usuario *sesion);
Usuario *auth_sesion_actual(void);
int auth_es_admin(void);

#endif
