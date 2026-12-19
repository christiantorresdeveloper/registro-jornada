#include "ayudas.h"
#include "core/validador-fichajes.h"

#include <QTest>

using namespace rj;
using prueba::fichaje;
using prueba::local;

class PruebaValidador : public QObject {
    Q_OBJECT

private slots:
    void transicionesPermitidas_data() {
        QTest::addColumn<int>("estado");
        QTest::addColumn<int>("tipo");
        QTest::addColumn<bool>("permitido");
        QTest::addColumn<int>("estadoNuevo");

        const auto fila = [](const char* nombre, EstadoEmpleado e, TipoFichaje t, bool ok, EstadoEmpleado nuevo) {
            QTest::newRow(nombre) << static_cast<int>(e) << static_cast<int>(t) << ok << static_cast<int>(nuevo);
        };
        using E = EstadoEmpleado;
        using T = TipoFichaje;
        fila("fuera + entrada", E::Fuera, T::Entrada, true, E::Trabajando);
        fila("fuera + salida", E::Fuera, T::Salida, false, E::Fuera);
        fila("fuera + pausa", E::Fuera, T::InicioPausa, false, E::Fuera);
        fila("trabajando + pausa", E::Trabajando, T::InicioPausa, true, E::EnPausa);
        fila("trabajando + salida", E::Trabajando, T::Salida, true, E::Fuera);
        fila("trabajando + entrada", E::Trabajando, T::Entrada, false, E::Fuera);
        fila("trabajando + fin pausa", E::Trabajando, T::FinPausa, false, E::Fuera);
        fila("pausa + fin pausa", E::EnPausa, T::FinPausa, true, E::Trabajando);
        fila("pausa + salida", E::EnPausa, T::Salida, false, E::Fuera);
    }

    void transicionesPermitidas() {
        QFETCH(int, estado);
        QFETCH(int, tipo);
        QFETCH(bool, permitido);
        QFETCH(int, estadoNuevo);

        const Transicion t = aplicar(static_cast<EstadoEmpleado>(estado), static_cast<TipoFichaje>(tipo));
        QCOMPARE(t.nuevoEstado.has_value(), permitido);
        if (permitido) {
            QCOMPARE(static_cast<int>(*t.nuevoEstado), estadoNuevo);
            QVERIFY(t.error.isEmpty());
        } else {
            QVERIFY(!t.error.isEmpty());
        }
    }

    void estadoTrasUnaJornada() {
        QList<Fichaje> lista;
        QCOMPARE(estadoTras(lista), EstadoEmpleado::Fuera);
        lista << fichaje(TipoFichaje::Entrada, local(2026, 12, 1, 9, 0));
        QCOMPARE(estadoTras(lista), EstadoEmpleado::Trabajando);
        lista << fichaje(TipoFichaje::InicioPausa, local(2026, 12, 1, 11, 0));
        QCOMPARE(estadoTras(lista), EstadoEmpleado::EnPausa);
        lista << fichaje(TipoFichaje::FinPausa, local(2026, 12, 1, 11, 20));
        lista << fichaje(TipoFichaje::Salida, local(2026, 12, 1, 14, 0));
        QCOMPARE(estadoTras(lista), EstadoEmpleado::Fuera);
    }

    void secuenciaValida() {
        const QList<Fichaje> lista = {
            fichaje(TipoFichaje::Entrada, local(2026, 12, 1, 9, 0)),
            fichaje(TipoFichaje::Salida, local(2026, 12, 1, 17, 0)),
            fichaje(TipoFichaje::Entrada, local(2026, 12, 2, 9, 0)),
        };
        QVERIFY(!validarSecuencia(lista).has_value());
    }

    void secuenciaSalidaSinEntrada() {
        const QList<Fichaje> lista = {fichaje(TipoFichaje::Salida, local(2026, 12, 1, 17, 0))};
        QVERIFY(validarSecuencia(lista).has_value());
    }

    void secuenciaDosEntradasSeguidas() {
        const QList<Fichaje> lista = {
            fichaje(TipoFichaje::Entrada, local(2026, 12, 1, 9, 0)),
            fichaje(TipoFichaje::Entrada, local(2026, 12, 1, 9, 5)),
        };
        QVERIFY(validarSecuencia(lista).has_value());
    }

    void secuenciaDesordenada() {
        const QList<Fichaje> lista = {
            fichaje(TipoFichaje::Entrada, local(2026, 12, 1, 9, 0)),
            fichaje(TipoFichaje::Salida, local(2026, 12, 1, 8, 0)),
        };
        QVERIFY(validarSecuencia(lista).has_value());
    }

    void secuenciaMismoInstante() {
        const QList<Fichaje> lista = {
            fichaje(TipoFichaje::Entrada, local(2026, 12, 1, 9, 0)),
            fichaje(TipoFichaje::Salida, local(2026, 12, 1, 9, 0)),
        };
        QVERIFY(validarSecuencia(lista).has_value());
    }
};

QTEST_GUILESS_MAIN(PruebaValidador)
#include "prueba-validador.moc"
