cmake_minimum_required(VERSION 3.21)

project(registro-jornada
    VERSION 1.0.0
    DESCRIPTION "Registro de jornada (fichaje) para pequeños negocios"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Qt6 6.4 REQUIRED COMPONENTS Core Gui Widgets Sql Concurrent Test)
qt_standard_project_setup()

option(RJ_AVISOS_COMO_ERRORES "Tratar los avisos del compilador como errores" ON)

add_library(opciones-proyecto INTERFACE)
if(MSVC)
    target_compile_options(opciones-proyecto INTERFACE /W4 /permissive- /utf-8 /Zc:__cplusplus)
    if(RJ_AVISOS_COMO_ERRORES)
        target_compile_options(opciones-proyecto INTERFACE /WX)
    endif()
else()
    target_compile_options(opciones-proyecto INTERFACE -Wall -Wextra -Wpedantic -Wshadow -Wnon-virtual-dtor)
    if(RJ_AVISOS_COMO_ERRORES)
        target_compile_options(opciones-proyecto INTERFACE -Werror)
    endif()
endif()
# Prohíbe conversiones implícitas de const char* a QString: obliga a pensar en la codificación.
target_compile_definitions(opciones-proyecto INTERFACE
    QT_NO_CAST_FROM_ASCII
    QT_NO_CAST_TO_ASCII
    QT_NO_URL_CAST_FROM_STRING
    QT_DISABLE_DEPRECATED_UP_TO=0x060000)

# Lógica sin interfaz gráfica: se prueba sola con Qt Test.
add_library(nucleo STATIC
    src/core/tipos.h
    src/core/tipos.cpp
    src/core/validador-fichajes.h
    src/core/validador-fichajes.cpp
    src/core/calculadora-jornada.h
    src/core/calculadora-jornada.cpp
    src/datos/base-datos.h
    src/datos/base-datos.cpp
    src/datos/repositorio-empleados.h
    src/datos/repositorio-empleados.cpp
    src/datos/repositorio-fichajes.h
    src/datos/repositorio-fichajes.cpp
    src/exportar/informe-mensual.h
    src/exportar/informe-mensual.cpp)
target_include_directories(nucleo PUBLIC src)
target_link_libraries(nucleo PUBLIC opciones-proyecto Qt6::Core Qt6::Gui Qt6::Sql)

qt_add_executable(registro-jornada
    src/main.cpp
    src/ui/ventana-principal.h
    src/ui/ventana-principal.cpp
    src/ui/pestana-fichar.h
    src/ui/pestana-fichar.cpp
    src/ui/pestana-empleados.h
    src/ui/pestana-empleados.cpp
    src/ui/pestana-informe.h
    src/ui/pestana-informe.cpp
    src/ui/modelo-resumen-mes.h
    src/ui/modelo-resumen-mes.cpp
    src/ui/dialogo-correccion.h
    src/ui/dialogo-correccion.cpp)
target_link_libraries(registro-jornada PRIVATE nucleo Qt6::Widgets Qt6::Concurrent)

set_target_properties(registro-jornada PROPERTIES
    WIN32_EXECUTABLE ON
    MACOSX_BUNDLE ON)

install(TARGETS registro-jornada
    RUNTIME DESTINATION bin
    BUNDLE DESTINATION .)

# Genera un script que copia junto al .exe las DLL de Qt y los plugins necesarios
# (incluido el driver de SQLite): evita el clásico "Driver not loaded" fuera de Qt Creator.
if(Qt6_VERSION VERSION_GREATER_EQUAL 6.5)
    qt_generate_deploy_app_script(
        TARGET registro-jornada
        OUTPUT_SCRIPT script-despliegue
        NO_UNSUPPORTED_PLATFORM_ERROR)
else()
    qt_generate_deploy_app_script(
        TARGET registro-jornada
        FILENAME_VARIABLE script-despliegue
        NO_UNSUPPORTED_PLATFORM_ERROR)
endif()
install(SCRIPT ${script-despliegue})

enable_testing()
add_subdirectory(tests)
