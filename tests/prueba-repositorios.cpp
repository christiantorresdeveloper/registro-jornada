#include "ayudas.h"
#include "datos/base-datos.h"
#include "datos/repositorio-empleados.h"
#include "datos/repositorio-fichajes.h"

#include <QSqlQuery>
#include <QTest>

#include <memory>

using namespace rj;
using prueba::local;

class PruebaRepositorios : public QObject {
    Q_OBJECT

private:
    std::unique_ptr<BaseDatos> bd_;
    qint64 ana_ = 0;

    QDateTime ahora() const { return local(2026, 12, 19, 20, 0); }

private slots:
    // Base de datos nueva en memoria antes de cada prueba.
    void init() {
        bd_ = std::make_unique<BaseDatos>(QStringLiteral(":memory:"), QStringLiteral("prueba"));
        QVERIFY2(bd_->abrir(), qPrintable(bd_->ultimoError()));
        Empleado ana;
        ana.nombre = QStringLiteral("Ana Pérez Núñez");
        ana.dni = QStringLiteral("12345678Z");
        const auto id = RepositorioEmpleados(bd_->conexion()).crear(ana);
        QVERIFY(id.has_value());
        ana_ = *id;
    }

    void cleanup() { bd_.reset(); }

    void migrarDosVecesNoFalla() {
        QVERIFY(bd_->abrir());
        QSqlQuery q(bd_->conexion());
        QVERIFY(q.exec(QStringLiteral("SELECT COUNT(*) FROM version_esquema")) && q.next());
        QCOMPARE(q.value(0).toInt(), 1);
    }

    void empleadosConTildesYBaja() {
        RepositorioEmpleados repo(bd_->conexion());
        const auto ana = repo.buscar(ana_);
        QVERIFY(ana.has_value());
        QCOMPARE(ana->nombre, QStringLiteral("Ana Pérez Núñez"));
        QCOMPARE(ana->jornadaSemanalMinutos, 2400);

        QVERIFY(repo.cambiarActivo(ana_, false));
        QVERIFY(repo.listar(true).isEmpty());
        QCOMPARE(repo.listar(false).size(), 1);
    }

    void empleadoSinNombreSeRechaza() {
        Empleado vacio;
        vacio.nombre = QStringLiteral("   ");
        QVERIFY(!RepositorioEmpleados(bd_->conexion()).crear(vacio).has_value());
    }

    void ficharSecuenciaCompleta() {
        RepositorioFichajes repo(bd_->conexion());
        QVERIFY(repo.fichar(ana_, TipoFichaje::Entrada, local(2026, 12, 1, 9, 0)).ok);
        QVERIFY(repo.fichar(ana_, TipoFichaje::InicioPausa, local(2026, 12, 1, 11, 0)).ok);
        QVERIFY(repo.fichar(ana_, TipoFichaje::FinPausa, local(2026, 12, 1, 11, 15)).ok);
        QVERIFY(repo.fichar(ana_, TipoFichaje::Salida, local(2026, 12, 1, 14, 0)).ok);

        const QList<Fichaje> todos = repo.listarTodos(ana_);
        QCOMPARE(todos.size(), 4);
        QCOMPARE(todos.first().instanteUtc, local(2026, 12, 1, 9, 0));
        QCOMPARE(todos.first().instanteUtc.timeSpec(), Qt::UTC);
        QCOMPARE(todos.first().origen, QStringLiteral("terminal"));
    }

    void ficharSalidaSinEntradaSeRechaza() {
        RepositorioFichajes repo(bd_->conexion());
        const auto r = repo.fichar(ana_, TipoFichaje::Salida, local(2026, 12, 1, 9, 0));
        QVERIFY(!r.ok);
        QVERIFY(!r.error.isEmpty());
        QVERIFY(repo.listarTodos(ana_).isEmpty());
    }

    void ficharConRelojAtrasadoSeRechaza() {
        RepositorioFichajes repo(bd_->conexion());
        QVERIFY(repo.fichar(ana_, TipoFichaje::Entrada, local(2026, 12, 1, 9, 0)).ok);
        QVERIFY(!repo.fichar(ana_, TipoFichaje::Salida, local(2026, 12, 1, 8, 0)).ok);
    }

    void listarPorRango() {
        RepositorioFichajes repo(bd_->conexion());
        QVERIFY(repo.fichar(ana_, TipoFichaje::Entrada, local(2026, 11, 30, 9, 0)).ok);
        QVERIFY(repo.fichar(ana_, TipoFichaje::Salida, local(2026, 11, 30, 17, 0)).ok);
        QVERIFY(repo.fichar(ana_, TipoFichaje::Entrada, local(2026, 12, 1, 9, 0)).ok);
        const auto diciembre = repo.listar(ana_, local(2026, 12, 1, 0, 0), local(2027, 1, 1, 0, 0));
        QCOMPARE(diciembre.size(), 1);
        QCOMPARE(diciembre.first().tipo, TipoFichaje::Entrada);
    }

    void correccionGuardaHistorial() {
        RepositorioFichajes repo(bd_->conexion());
        QVERIFY(repo.fichar(ana_, TipoFichaje::Entrada, local(2026, 12, 1, 9, 0)).ok);
        const auto salida = repo.fichar(ana_, TipoFichaje::Salida, local(2026, 12, 1, 21, 0));
        QVERIFY(salida.ok);

        const auto r = repo.corregir(salida.id, local(2026, 12, 1, 17, 0),
                                     QStringLiteral("Fichó tarde la salida, salió a las 17:00"), ahora());
        QVERIFY2(r.ok, qPrintable(r.error));

        const QList<Fichaje> todos = repo.listarTodos(ana_);
        QCOMPARE(todos.last().instanteUtc, local(2026, 12, 1, 17, 0));
        QVERIFY(todos.last().corregido);
        QVERIFY(!todos.first().corregido);

        const QList<Correccion> historial = repo.historial(salida.id);
        QCOMPARE(historial.size(), 1);
        QCOMPARE(historial.first().valorAnteriorUtc, local(2026, 12, 1, 21, 0));
        QCOMPARE(historial.first().valorNuevoUtc, local(2026, 12, 1, 17, 0));
    }

    void correccionSinMotivoSeRechaza() {
        RepositorioFichajes repo(bd_->conexion());
        const auto entrada = repo.fichar(ana_, TipoFichaje::Entrada, local(2026, 12, 1, 9, 0));
        QVERIFY(!repo.corregir(entrada.id, local(2026, 12, 1, 8, 0), QStringLiteral("  "), ahora()).ok);
        QCOMPARE(repo.listarTodos(ana_).first().instanteUtc, local(2026, 12, 1, 9, 0));
    }

    void correccionQueRompeLaSecuenciaSeRechaza() {
        RepositorioFichajes repo(bd_->conexion());
        QVERIFY(repo.fichar(ana_, TipoFichaje::Entrada, local(2026, 12, 1, 9, 0)).ok);
        const auto salida = repo.fichar(ana_, TipoFichaje::Salida, local(2026, 12, 1, 17, 0));
        // Poner la salida antes de la entrada.
        QVERIFY(!repo.corregir(salida.id, local(2026, 12, 1, 8, 0), QStringLiteral("error"), ahora()).ok);
        QVERIFY(repo.historial(salida.id).isEmpty());
    }

    void correccionAlFuturoSeRechaza() {
        RepositorioFichajes repo(bd_->conexion());
        const auto entrada = repo.fichar(ana_, TipoFichaje::Entrada, local(2026, 12, 1, 9, 0));
        QVERIFY(!repo.corregir(entrada.id, ahora().addDays(1), QStringLiteral("x"), ahora()).ok);
    }

    void anadirSalidaOlvidada() {
        RepositorioFichajes repo(bd_->conexion());
        QVERIFY(repo.fichar(ana_, TipoFichaje::Entrada, local(2026, 12, 1, 9, 0)).ok);
        const auto r = repo.anadirOlvidado(ana_, TipoFichaje::Salida, local(2026, 12, 1, 17, 0),
                                           QStringLiteral("Olvidó fichar la salida"), ahora());
        QVERIFY2(r.ok, qPrintable(r.error));

        const QList<Fichaje> todos = repo.listarTodos(ana_);
        QCOMPARE(todos.size(), 2);
        QCOMPARE(todos.last().origen, QStringLiteral("manual"));
        const auto historial = repo.historial(r.id);
        QCOMPARE(historial.size(), 1);
        QVERIFY(!historial.first().valorAnteriorUtc.isValid());
    }

    void anadirFichajeQueNoEncajaSeRechaza() {
        RepositorioFichajes repo(bd_->conexion());
        QVERIFY(!repo.anadirOlvidado(ana_, TipoFichaje::Salida, local(2026, 12, 1, 17, 0), QStringLiteral("x"),
                                     ahora())
                     .ok);
        QVERIFY(repo.listarTodos(ana_).isEmpty());
    }

    void losFichajesNoSePuedenBorrar() {
        RepositorioFichajes repo(bd_->conexion());
        const auto entrada = repo.fichar(ana_, TipoFichaje::Entrada, local(2026, 12, 1, 9, 0));
        QSqlQuery q(bd_->conexion());
        QVERIFY(!q.exec(QStringLiteral("DELETE FROM fichaje WHERE id = %1").arg(entrada.id)));
        QCOMPARE(repo.listarTodos(ana_).size(), 1);
    }

    void elHistorialNoSePuedeModificar() {
        RepositorioFichajes repo(bd_->conexion());
        const auto entrada = repo.fichar(ana_, TipoFichaje::Entrada, local(2026, 12, 1, 9, 0));
        QVERIFY(repo.corregir(entrada.id, local(2026, 12, 1, 8, 30), QStringLiteral("motivo"), ahora()).ok);
        QSqlQuery q(bd_->conexion());
        QVERIFY(!q.exec(QStringLiteral("UPDATE correccion SET motivo = 'otro'")));
    }

    void formatoDeInstantesOrdenable() {
        QCOMPARE(instanteATexto(local(2026, 3, 29, 3, 30)), QStringLiteral("2026-03-29T01:30:00.000Z"));
        QCOMPARE(textoAInstante(QStringLiteral("2026-03-29T01:30:00.000Z")), local(2026, 3, 29, 3, 30));
    }
};

QTEST_GUILESS_MAIN(PruebaRepositorios)
#include "prueba-repositorios.moc"
