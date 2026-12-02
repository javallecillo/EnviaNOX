#include "persistencia.h"
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>

int pers_ensure_directory(const char *path) {
    struct stat st;
    if (stat(path, &st) == 0)
        return S_ISDIR(st.st_mode) ? 1 : 0;
    return mkdir(path, 0775) == 0 ? 1 : 0;
}

int pers_contar(const char *ruta, size_t tamaño_registro) {
    FILE *f = fopen(ruta, "rb");
    long fin;
    if (!f)
        return 0;
    fseek(f, 0, SEEK_END);
    fin = ftell(f);
    fclose(f);
    return fin < 0 ? 0 : (int)(fin / (long)tamaño_registro);
}

int pers_leer(const char *ruta, void *registro, size_t tamaño_registro, int indice) {
    FILE *f = fopen(ruta, "rb");
    if (!f)
        return 0;
    if (fseek(f, (long)indice * (long)tamaño_registro, SEEK_SET) != 0) {
        fclose(f);
        return 0;
    }
    if (fread(registro, tamaño_registro, 1, f) != 1) {
        fclose(f);
        return 0;
    }
    fclose(f);
    return 1;
}

int pers_escribir(const char *ruta, const void *registro, size_t tamaño_registro) {
    FILE *f = fopen(ruta, "ab");
    if (!f)
        return 0;
    if (fwrite(registro, tamaño_registro, 1, f) != 1) {
        fclose(f);
        return 0;
    }
    fclose(f);
    return 1;
}

int pers_reemplazar(const char *ruta, const void *registro, size_t tamaño_registro, int indice) {
    FILE *f = fopen(ruta, "r+b");
    if (!f)
        return 0;
    if (fseek(f, (long)indice * (long)tamaño_registro, SEEK_SET) != 0) {
        fclose(f);
        return 0;
    }
    if (fwrite(registro, tamaño_registro, 1, f) != 1) {
        fclose(f);
        return 0;
    }
    fclose(f);
    return 1;
}

int pers_cargar_usuarios(void) { return pers_contar("data/usuarios.dat", sizeof(Usuario)); }
int pers_cargar_clientes(void) { return pers_contar("data/clientes.dat", sizeof(Cliente)); }
int pers_cargar_envios(void) { return pers_contar("data/envios.dat", sizeof(Envio)); }
int pers_cargar_flota(void) { return pers_contar("data/flota.dat", sizeof(UnidadFlota)); }
int pers_cargar_despachos(void) { return pers_contar("data/despachos.dat", sizeof(Despacho)); }
int pers_cargar_movimientos(void) { return pers_contar("data/historial_estados.dat", sizeof(MovimientoEstado)); }
int pers_cargar_sucursales(void) { return pers_contar("data/sucursales.dat", sizeof(Sucursal)); }
int pers_cargar_liquidaciones(void) { return pers_contar("data/liquidaciones.dat", sizeof(Liquidacion)); }

int pers_buscar_usuario_id(int id, Usuario *r) {
    int i, n = pers_cargar_usuarios();
    for (i = 0; i < n; i++) if (pers_leer("data/usuarios.dat", r, sizeof(*r), i) && r->id_usuario == id) return 1;
    return 0;
}
int pers_buscar_cliente_id(int id, Cliente *r) {
    int i, n = pers_cargar_clientes();
    for (i = 0; i < n; i++) if (pers_leer("data/clientes.dat", r, sizeof(*r), i) && r->id_cliente == id) return r->activo;
    return 0;
}
int pers_buscar_envio_id(int id, Envio *r) {
    int i, n = pers_cargar_envios();
    for (i = 0; i < n; i++) if (pers_leer("data/envios.dat", r, sizeof(*r), i) && r->id_envio == id) return r->activo;
    return 0;
}
int pers_buscar_unidad_id(int id, UnidadFlota *r) {
    int i, n = pers_cargar_flota();
    for (i = 0; i < n; i++) if (pers_leer("data/flota.dat", r, sizeof(*r), i) && r->id_unidad == id) return r->activo;
    return 0;
}
int pers_buscar_sucursal_id(int id, Sucursal *r) {
    int i, n = pers_cargar_sucursales();
    for (i = 0; i < n; i++) if (pers_leer("data/sucursales.dat", r, sizeof(*r), i) && r->id_sucursal == id) return r->activo;
    return 0;
}
