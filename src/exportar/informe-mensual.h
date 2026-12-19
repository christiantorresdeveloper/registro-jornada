#pragma once

#include "core/calculadora-jornada.h"
#include "core/tipos.h"

#include <QString>
#include <QTimeZone>

namespace rj {

// Copia completa (por valor) de los datos del informe. Se prepara en el hilo principal,
// que es el único que toca la base de datos, y se pasa al hilo de exportación.
// Así nunca se comparte una conexión QSqlDatabase entre hilos.
struct DatosInforme {
    QString nombreNegocio;
    Empleado empleado;
    ResumenMes resumen;
    QTimeZone zona;
    QDateTime generadoUtc;
};

QString generarHtml(const DatosInforme& datos);
QString generarCsv(const DatosInforme& datos);

// Seguro de llamar desde un hilo secundario (no usa widgets ni la base de datos).
struct ResultadoExportacion {
    bool ok = false;
    QString ruta;
    QString error;
};
ResultadoExportacion exportarPdf(const DatosInforme& datos, const QString& ruta);
ResultadoExportacion exportarCsv(const DatosInforme& datos, const QString& ruta);

QString nombreMes(int mes);

}  // namespace rj
