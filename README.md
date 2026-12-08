# EnviaNOX

EnviaNOX es una aplicación de consola para apoyar la gestión operativa de una empresa de envíos. Está desarrollada en C y utiliza ncurses para presentar menús y formularios interactivos en la terminal. La información se almacena localmente en archivos, sin un servidor o motor de base de datos.

## Funcionalidades

- **Clientes:** registro, consulta por ID, edición, búsqueda en vivo y activación o baja lógica.
- **Admisión de envíos:** creación de guías con remitente, destinatario, sucursales, servicio, peso, dimensiones y método de pago. La aplicación calcula una tarifa y asigna una guía.
- **Flota y repartidores:** registro, edición y cambio de estado de unidades y repartidores.
- **Asignación y rutas:** asignación de guías a unidades, creación de rutas y validación de la capacidad de carga disponible.
- **Trazabilidad:** registro y consulta de movimientos con estados de almacén, ruta, destino, entrega, incidencia y devolución; conserva sucursal, usuario, fecha, receptor y comentario.
- **Sucursales:** registro, edición, búsqueda y activación o baja lógica.
- **Reportes y liquidación:** cierre diario, consulta filtrada de guías, conteos por cliente y sucursal, y visor de reportes generados.
- **Usuarios, roles y permisos:** administración de cuentas y roles, con permisos para consultar, crear, editar, cambiar estados, consultar reportes y administrar cuentas.
- **Auditoría:** registro de accesos y acciones; el administrador puede filtrar el historial por texto y fechas y exportar resultados.

Las operaciones disponibles dependen del rol y, para determinadas acciones de edición o cambio de estado, el sistema solicita autorización administrativa.

## Requisitos

- Linux o un entorno compatible con las interfaces POSIX utilizadas por el proyecto.
- GCC con soporte para C99.
- ncurses y sus encabezados de desarrollo (por ejemplo, el paquete `libncurses-dev` en Debian/Ubuntu).
- Terminal con un tamaño mínimo de **80 columnas por 31 filas**.

## Compilación y ejecución

Desde la carpeta raíz del proyecto:

```sh
make
./envianox
```

Para eliminar los objetos y el ejecutable generados:

```sh
make clean
```

La aplicación usa rutas relativas como `data/` y `reportes/`; ejecútala desde la raíz del proyecto para que encuentre los archivos esperados. Al iniciar, intenta crear esas carpetas y algunos datos iniciales si no encuentra registros de usuarios, sucursales o roles.

### Acceso inicial

Cuando no hay usuarios registrados, la inicialización crea una cuenta de demostración:

| Usuario | Contraseña |
|---|---|
| `admin` | `admin123` |

Esta cuenta se crea solamente si el archivo de usuarios no contiene registros. El sistema guarda las contraseñas como texto dentro de sus archivos locales; por ello, esta configuración es únicamente para demostración y no debe usarse con información sensible ni en un entorno de producción.

## Navegación

- En el menú principal, usa las flechas y **Enter**, o las teclas numéricas, para seleccionar una opción.
- Pulsa `?` para mostrar la ayuda y `0` o `Esc` para cerrar la sesión.
- Dentro de los módulos, `Esc` vuelve al menú anterior. Las acciones disponibles se muestran en pantalla; habitualmente `N` crea, `E` edita, `X` cambia el estado y `/` inicia una búsqueda en vivo.
- En formularios, **Enter** avanza entre campos y **Esc** cancela la operación.

## Estructura del proyecto

```text
include/   Declaraciones compartidas: estructuras, permisos y módulos
src/       Implementación de la interfaz y la lógica de negocio
data/      Archivos locales de registros y auditoría
reportes/  Reportes de texto generados por la aplicación
Makefile   Reglas de compilación y limpieza
```

Los principales archivos de datos que la aplicación puede utilizar son `usuarios.dat`, `roles.dat`, `clientes.dat`, `envios.dat`, `flota.dat`, `despachos.dat`, `historial_estados.dat`, `sucursales.dat` y `liquidaciones.dat`. La auditoría se añade a `data/auditoria.log`, y los reportes se guardan en `reportes/`. Algunos archivos de datos se crean cuando la funcionalidad correspondiente los necesita.

Los archivos `.dat` contienen registros binarios escritos directamente desde las estructuras de C. Su formato depende de la definición de esas estructuras y de la plataforma/compilador; no son archivos portables para edición manual ni incluyen un mecanismo de migración de versiones. Conserva una copia de respaldo antes de reemplazarlos o modificar el esquema.

## Alcance y limitaciones

EnviaNOX es un proyecto de consola que persiste datos en archivos locales. No incluye una API, una interfaz web, sincronización entre equipos ni una base de datos centralizada. La autenticación y los permisos forman parte de la aplicación, pero no convierten el almacenamiento local en un sistema adecuado para credenciales o datos reales sensibles.

## Créditos

EnviaNOX fue desarrollado conjuntamente por **Jorge Vallecillo** y **Lucas Bautista**. El listado de módulos, apartados y mejoras realizados por cada integrante se encuentra en [CONTRIBUCIONES.md](./CONTRIBUCIONES.md).
