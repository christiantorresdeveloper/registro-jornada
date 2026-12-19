#include "ayudas.h"
#include "core/calculadora-jornada.h"

#include <QTest>

using namespace rj;
using prueba::fichaje;
using prueba::local;
using prueba::madrid;

namespace {
constexpr qint64 kHora = 3600;
constexpr qint64 kMinuto = 60;
}  // namespace

class PruebaCalculadora : public QObject {
    Q_OBJECT

private slots:
    void zonaHorariaDisponible() {
        // Sin la base de datos de zonas horarias el resto de pruebas no tendría sentido.
        QVERIFY(madrid().isValid());
    }

    void jornadaNormal() {
        const auto jornadas = calcularJornadas(
            {fichaje(TipoFichaje::Entrada, local(2026, 12, 1, 9, 0)),
             fichaje(TipoFichaje::Salida, local(2026, 12, 1, 17, 30))},
            madrid());
        QCOMPARE(jornadas.size(), 1);
        QCOMPARE(jornadas[0].fecha, QDate(2026, 12, 1));
        QCOMPARE(jornadas[0].segundosTrabajados, 8 * kHora + 30 * kMinuto);
        QCOMPARE(jornadas[0].segundosPausa, 0);
        QVERIFY(!jornadas[0].incompleta);
    }

    void jornadaConDosPausas() {
        const auto jornadas = calcularJornadas(
            {fichaje(TipoFichaje::Entrada, local(2026, 12, 1, 8, 0)),
             fichaje(TipoFichaje::InicioPausa, local(2026, 12, 1, 10, 30)),
             fichaje(TipoFichaje::FinPausa, local(2026, 12, 1, 10, 45)),
             fichaje(TipoFichaje::InicioPausa, local(2026, 12, 1, 14, 0)),
             fichaje(TipoFichaje::FinPausa, local(2026, 12, 1, 15, 0)),
             fichaje(TipoFichaje::Salida, local(2026, 12, 1, 18, 0))},
            madrid());
        QCOMPARE(jornadas.size(), 1);
        QCOMPARE(jornadas[0].segundosPausa, 1 * kHora + 15 * kMinuto);
        QCOMPARE(jornadas[0].segundosTrabajados, 8 * kHora + 45 * kMinuto);
    }

    void turnoDeNocheCuentaEnElDiaDeEntrada() {
        const auto jornadas = calcularJornadas(
            {fichaje(TipoFichaje::Entrada, local(2026, 12, 5, 22, 0)),
             fichaje(TipoFichaje::Salida, local(2026, 12, 6, 6, 0))},
            madrid());
        QCOMPARE(jornadas.size(), 1);
        QCOMPARE(jornadas[0].fecha, QDate(2026, 12, 5));
        QCOMPARE(jornadas[0].segundosTrabajados, 8 * kHora);
    }

    void cambioDeHoraDeMarzo() {
        // 29/03/2026: a las 02:00 pasan a ser las 03:00. De 22:00 a 06:00 se trabajan 7 h reales.
        const auto jornadas = calcularJornadas(
            {fichaje(TipoFichaje::Entrada, local(2026, 3, 28, 22, 0)),
             fichaje(TipoFichaje::Salida, local(2026, 3, 29, 6, 0))},
            madrid());
        QCOMPARE(jornadas.size(), 1);
        QCOMPARE(jornadas[0].segundosTrabajados, 7 * kHora);
    }

    void cambioDeHoraDeOctubre() {
        // 25/10/2026: a las 03:00 vuelven a ser las 02:00. De 22:00 a 06:00 se trabajan 9 h reales.
        const auto jornadas = calcularJornadas(
            {fichaje(TipoFichaje::Entrada, local(2026, 10, 24, 22, 0)),
             fichaje(TipoFichaje::Salida, local(2026, 10, 25, 6, 0))},
            madrid());
        QCOMPARE(jornadas.size(), 1);
        QCOMPARE(jornadas[0].segundosTrabajados, 9 * kHora);
    }

    void jornadaSinSalidaQuedaIncompleta() {
        const auto jornadas = calcularJornadas(
            {fichaje(TipoFichaje::Entrada, local(2026, 12, 1, 9, 0)),
             fichaje(TipoFichaje::InicioPausa, local(2026, 12, 1, 11, 0))},
            madrid());
        QCOMPARE(jornadas.size(), 1);
        QVERIFY(jornadas[0].incompleta);
        QCOMPARE(jornadas[0].segundosTrabajados, 2 * kHora);
    }

    void entradaRepetidaCierraLaAnteriorComoIncompleta() {
        const auto jornadas = calcularJornadas(
            {fichaje(TipoFichaje::Entrada, local(2026, 12, 1, 9, 0)),
             fichaje(TipoFichaje::Entrada, local(2026, 12, 2, 9, 0)),
             fichaje(TipoFichaje::Salida, local(2026, 12, 2, 13, 0))},
            madrid());
        QCOMPARE(jornadas.size(), 2);
        QVERIFY(jornadas[0].incompleta);
        QVERIFY(!jornadas[1].incompleta);
        QCOMPARE(jornadas[1].segundosTrabajados, 4 * kHora);
    }

    void salidaSinEntradaSeIgnora() {
        const auto jornadas = calcularJornadas({fichaje(TipoFichaje::Salida, local(2026, 12, 1, 9, 0))}, madrid());
        QVERIFY(jornadas.isEmpty());
    }

    void diasLaborablesDelMes() {
        QCOMPARE(diasLaborables(2026, 12), 23);  // Diciembre de 2026 empieza en martes
        QCOMPARE(diasLaborables(2026, 2), 20);
    }

    void resumenMensualConSaldo() {
        // Jornada de 40 h: en diciembre de 2026 se prevén 23 días x 8 h = 184 h.
        QList<Fichaje> lista;
        for (int dia = 1; dia <= 3; ++dia) {
            lista << fichaje(TipoFichaje::Entrada, local(2026, 12, dia, 9, 0))
                  << fichaje(TipoFichaje::Salida, local(2026, 12, dia, 18, 0));
        }
        // Un turno que empieza el 30/11 no cuenta en diciembre.
        lista.prepend(fichaje(TipoFichaje::Salida, local(2026, 12, 1, 2, 0)));
        lista.prepend(fichaje(TipoFichaje::Entrada, local(2026, 11, 30, 20, 0)));

        const ResumenMes r = resumirMes(lista, madrid(), 2026, 12, 40 * 60);
        QCOMPARE(r.jornadas.size(), 3);
        QCOMPARE(r.segundosTrabajados, 27 * kHora);
        QCOMPARE(r.segundosPrevistos, 184 * kHora);
        QCOMPARE(r.saldoSegundos, (27 - 184) * kHora);
        QCOMPARE(r.jornadasIncompletas, 0);
    }

    void formatoDeDuraciones() {
        QCOMPARE(formatearDuracion(0), QStringLiteral("0:00"));
        QCOMPARE(formatearDuracion(7 * kHora + 5 * kMinuto), QStringLiteral("7:05"));
        QCOMPARE(formatearDuracion(-(1 * kHora + 30 * kMinuto)), QStringLiteral("-1:30"));
        QCOMPARE(formatearDuracion(184 * kHora), QStringLiteral("184:00"));
    }
};

QTEST_GUILESS_MAIN(PruebaCalculadora)
#include "prueba-calculadora.moc"
