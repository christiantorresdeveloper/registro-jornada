#include "ayudas.h"
#include "exportar/informe-mensual.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>
#include <QtConcurrent/QtConcurrentRun>

using namespace rj;
using prueba::fichaje;
using prueba::local;
using prueba::madrid;

namespace {

DatosInforme datosDePrueba() {
    DatosInforme d;
    d.nombreNegocio = QStringLiteral("Bar La Isla; S.L.");
    d.empleado.id = 1;
    d.empleado.nombre = QStringLiteral("José Muñoz");
    d.empleado.dni = QStringLiteral("12345678Z");
    d.zona = madrid();
    d.generadoUtc = local(2026, 12, 19, 20, 0);
    const QList<Fichaje> lista = {
        fichaje(TipoFichaje::Entrada, local(2026, 12, 1, 9, 0)),
        fichaje(TipoFichaje::Salida, local(2026, 12, 1, 17, 0)),
        fichaje(TipoFichaje::Entrada, local(2026, 12, 2, 9, 0)),
    };
    d.resumen = resumirMes(lista, madrid(), 2026, 12, 40 * 60);
    return d;
}

}  // namespace

class PruebaExportar : public QObject {
    Q_OBJECT

private slots:
    void csvConCabeceraYFilas() {
        const QString csv = generarCsv(datosDePrueba());
        const QStringList lineas = csv.split(QStringLiteral("\r\n"), Qt::SkipEmptyParts);
        QCOMPARE(lineas.size(), 3);
        QCOMPARE(lineas[0], QStringLiteral("fecha;entrada;salida;pausas;trabajado;incompleta"));
        QCOMPARE(lineas[1], QStringLiteral("2026-12-01;01/12/2026 09:00;01/12/2026 17:00;0:00;8:00;no"));
        QCOMPARE(lineas[2], QStringLiteral("2026-12-02;02/12/2026 09:00;;0:00;0:00;si"));
    }

    void htmlEscapaYMuestraTotales() {
        DatosInforme d = datosDePrueba();
        d.empleado.nombre = QStringLiteral("<script>José</script>");
        const QString html = generarHtml(d);
        QVERIFY(html.contains(QStringLiteral("diciembre de 2026")));
        QVERIFY(html.contains(QStringLiteral("&lt;script&gt;José&lt;/script&gt;")));
        QVERIFY(!html.contains(QStringLiteral("<script>")));
        QVERIFY(html.contains(QStringLiteral("sin salida")));
        QVERIFY(html.contains(QStringLiteral("8:00")));
    }

    void csvSeGuardaConBom() {
        QTemporaryDir carpeta;
        QVERIFY(carpeta.isValid());
        const QString ruta = carpeta.filePath(QStringLiteral("informe ñ.csv"));
        const ResultadoExportacion r = exportarCsv(datosDePrueba(), ruta);
        QVERIFY2(r.ok, qPrintable(r.error));
        QFile archivo(ruta);
        QVERIFY(archivo.open(QIODevice::ReadOnly));
        QVERIFY(archivo.readAll().startsWith("\xEF\xBB\xBF" "fecha;"));
    }

    void pdfEnUnHiloSecundario() {
        // Igual que en la aplicación: se genera fuera del hilo principal.
        QTemporaryDir carpeta;
        QVERIFY(carpeta.isValid());
        const QString ruta = carpeta.filePath(QStringLiteral("informe.pdf"));
        const DatosInforme datos = datosDePrueba();
        QFuture<ResultadoExportacion> futuro = QtConcurrent::run([datos, ruta] { return exportarPdf(datos, ruta); });
        futuro.waitForFinished();
        const ResultadoExportacion r = futuro.result();
        QVERIFY2(r.ok, qPrintable(r.error));
        QFile archivo(ruta);
        QVERIFY(archivo.open(QIODevice::ReadOnly));
        QVERIFY(archivo.read(5) == "%PDF-");
        QVERIFY(archivo.size() > 1000);
    }

    void csvEnRutaImposibleDaError() {
        const ResultadoExportacion r =
            exportarCsv(datosDePrueba(), QStringLiteral("/ruta/que/no/existe/informe.csv"));
        QVERIFY(!r.ok);
        QVERIFY(!r.error.isEmpty());
    }
};

QTEST_MAIN(PruebaExportar)
#include "prueba-exportar.moc"
