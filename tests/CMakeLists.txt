# Una prueba de Qt Test por ejecutable. Solo se prueba la lógica (core, datos, exportar),
# que no depende de ningún widget.
function(anadir_prueba nombre archivo)
    qt_add_executable(${nombre} ${archivo})
    target_link_libraries(${nombre} PRIVATE nucleo Qt6::Test Qt6::Concurrent)
    add_test(NAME ${nombre} COMMAND ${nombre})
    # Permite ejecutar las pruebas sin pantalla (por ejemplo, en GitHub Actions).
    set_tests_properties(${nombre} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endfunction()

anadir_prueba(prueba-validador prueba-validador.cpp)
anadir_prueba(prueba-calculadora prueba-calculadora.cpp)
anadir_prueba(prueba-repositorios prueba-repositorios.cpp)
anadir_prueba(prueba-exportar prueba-exportar.cpp)
