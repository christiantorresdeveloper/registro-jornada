# registro-jornada

[![CI](https://github.com/christiantorresdeveloper/registro-jornada/actions/workflows/ci.yml/badge.svg)](https://github.com/christiantorresdeveloper/registro-jornada/actions/workflows/ci.yml)
![C++17](https://img.shields.io/badge/C%2B%2B-17-blue)
![Qt 6](https://img.shields.io/badge/Qt-6-41cd52)
![Licencia MIT](https://img.shields.io/badge/licencia-MIT-green)

Aplicación de escritorio en **C++ y Qt 6 (Widgets)** para que un negocio pequeño (bar, taller,
tienda...) registre la jornada de su plantilla: entradas, pausas y salidas, informe mensual en PDF
o CSV, y correcciones con historial. Los datos se guardan en un único archivo SQLite: no hay que
instalar ningún servidor.

![Pantalla de fichaje](docs/captura-fichar.png)

## El problema

Desde 2019 (Real Decreto-ley 8/2019, art. 34.9 del Estatuto de los Trabajadores) toda empresa en
España debe registrar cada día la hora de inicio y fin de la jornada de cada trabajador y
conservar ese registro **cuatro años**, a disposición de la plantilla y de la Inspección de
Trabajo. Durante 2026 el Gobierno ha tramitado además un real decreto para que el registro sea
digital. Muchos negocios pequeños lo siguen haciendo en papel o en una hoja de cálculo, donde
cualquiera puede cambiar una hora sin dejar rastro.

## Qué hace

- **Fichar** con botones grandes (Entrada, Pausa, Fin de pausa, Salida). Solo se activa el botón
  que tiene sentido en cada momento: no se puede salir sin haber entrado.
- **Estado de la plantilla** en tiempo real y **aviso** de quién se olvidó de fichar la salida.
- **Informe mensual** por empleado: horas por día, pausas, total, horas previstas según la
  jornada pactada y saldo.
- **Correcciones con historial**: cambiar una hora o añadir un fichaje olvidado exige un motivo,
  y el valor original queda guardado. Los fichajes no se pueden borrar (lo impide un trigger en
  la propia base de datos).
- **Exportar** el informe a **PDF** (listo para firmar) o **CSV** (se abre en Excel con tildes
  correctas), sin bloquear la ventana.
- **Empleados**: alta, edición, búsqueda y baja (los dados de baja no se borran, porque sus
  fichajes deben conservarse).

| Informe mensual | PDF generado |
|---|---|
| ![Informe mensual](docs/captura-informe.png) | ![PDF](docs/informe-pdf.png) |

## Problemas típicos de Qt que resuelve este proyecto

| Problema típico | Solución en el proyecto |
|---|---|
| **La ventana se congela** al hacer algo largo | El PDF/CSV se genera con `QtConcurrent::run` y se recoge con `QFutureWatcher`; mientras, se muestra una barra de progreso. |
| **Compartir una conexión de base de datos entre hilos** (Qt no lo permite) | El hilo principal lee los datos y los copia en una estructura (`DatosInforme`); el hilo de exportación nunca toca la base de datos ni ningún widget. Las conexiones llevan nombre para poder tener una por hilo. |
| **Fugas o borrados dobles** por no entender el sistema padre/hijo | Todos los widgets, temporizadores y modelos se crean con padre. No hay ni un `delete` en el código. |
| **Conexiones que fallan en silencio** con `SIGNAL()`/`SLOT()` | Solo se usa la sintaxis con punteros a función, que el compilador comprueba. |
| **Lógica mezclada con la interfaz**, imposible de probar | La lógica (`src/core`, `src/datos`, `src/exportar`) no conoce ningún widget y tiene sus propias pruebas con Qt Test. |
| Rellenar tablas celda a celda | Modelo/Vista: `QSqlQueryModel` + `QSortFilterProxyModel` para buscar empleados y un `QAbstractTableModel` propio para las jornadas. |
| **"Driver not loaded"** o DLL que faltan al ejecutar fuera de Qt Creator | `qt_generate_deploy_app_script` + `cmake --install` ejecutan windeployqt. La CI comprueba que `qsqlite.dll` está en el paquete. |
| **Errores con el cambio de hora** | Todo se guarda en UTC y se muestra en hora local. Hay pruebas de turnos que cruzan el cambio de hora de marzo (7 h reales) y de octubre (9 h reales). |
| Tildes y eñes estropeadas | `QT_NO_CAST_FROM_ASCII` obliga a declarar cada texto (`QStringLiteral`), los fuentes se compilan como UTF-8 (`/utf-8` en MSVC) y el CSV lleva BOM para Excel. |
| PDF con el texto diminuto (`QPdfWriter` trabaja a 1200 ppp) | Se fija la resolución antes de maquetar el documento. |
| Base de datos que no se puede ampliar | Tabla `version_esquema` y migraciones dentro de una transacción. |

## Estructura

```text
src/
├── main.cpp                   Arranque: base de datos en la carpeta de datos del usuario
├── core/                      Sin interfaz: se prueba sola
│   ├── tipos.*                Empleado, Fichaje, estados
│   ├── validador-fichajes.*   Qué fichaje se permite en cada estado
│   └── calculadora-jornada.*  Jornadas, pausas, turnos de noche, resumen mensual
├── datos/                     SQLite con Qt SQL
│   ├── base-datos.*           Conexión y migraciones
│   ├── repositorio-empleados.*
│   └── repositorio-fichajes.* Fichar, corregir (con historial), listar
├── exportar/
│   └── informe-mensual.*      HTML -> PDF (QPdfWriter) y CSV
└── ui/                        Ventana principal, pestañas, modelo de tabla y diálogos
tests/                         Qt Test: validador, calculadora, repositorios y exportación
```

### Base de datos

| Tabla | Para qué |
|---|---|
| `empleado` | Nombre, DNI/NIE, jornada semanal pactada (minutos), activo |
| `fichaje` | Empleado, tipo (`ENTRADA`, `INICIO_PAUSA`, `FIN_PAUSA`, `SALIDA`), instante en UTC, origen (`terminal` o `manual`) |
| `correccion` | Valor anterior, valor nuevo, motivo obligatorio e instante de cada cambio. No se puede modificar. |
| `version_esquema` | Versión del esquema para futuras migraciones |

## Descargar y usar (Windows)

Cada ejecución de la CI genera el artefacto **registro-jornada-windows**, con el `.exe` y todas las
DLL necesarias. Se descomprime y se ejecuta `bin\registro-jornada.exe`. La base de datos se crea en
`%APPDATA%\christiantorresdeveloper\registro-jornada\`.

## Compilar

Requisitos: CMake 3.21+, un compilador con C++17 y Qt 6.4 o superior con los módulos Widgets, Sql,
Concurrent y Test (por ejemplo, Qt 6.8 LTS o 6.12 LTS con MinGW desde el instalador oficial).

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH=/ruta/a/Qt/6.8.3/gcc_64   # o msvc2022_64 / mingw_64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure

# Paquete autónomo (en Windows ejecuta windeployqt)
cmake --install build --config Release --prefix "$PWD/dist"   # la ruta debe ser absoluta
```

En Linux (Ubuntu 24.04) basta con `sudo apt install qt6-base-dev libqt6sql6-sqlite`.

## Pruebas

56 comprobaciones con Qt Test, todas sobre la lógica y la base de datos (SQLite en memoria):

- **Validador**: todas las transiciones permitidas y prohibidas, secuencias desordenadas o con dos
  entradas seguidas.
- **Calculadora**: jornada normal, dos pausas, turno de noche, cambio de hora de marzo y de octubre,
  jornada sin salida, días laborables del mes, saldo mensual.
- **Repositorios**: fichar, rechazar una salida sin entrada o con el reloj atrasado, corregir con
  historial, rechazar correcciones sin motivo, al futuro o que rompen la secuencia, añadir
  fichajes olvidados, y comprobar que los fichajes no se pueden borrar ni el historial modificar.
- **Exportación**: CSV con BOM, HTML escapado (un nombre con `<script>` no rompe el informe) y PDF
  generado en un hilo secundario, igual que en la aplicación.

## Licencia

MIT. Consulta [LICENSE](LICENSE). Qt se usa bajo la licencia LGPL v3.
