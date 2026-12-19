#include "exportar/informe-mensual.h"

#include <QFile>
#include <QPageLayout>
#include <QPageSize>
#include <QPdfWriter>
#include <QSaveFile>
#include <QStringList>
#include <QTextDocument>

namespace rj {

namespace {

QString horaLocal(const QDateTime& utc, const QTimeZone& zona) {
    return utc.isValid() ? utc.toTimeZone(zona).toString(QStringLiteral("HH:mm")) : QStringLiteral("—");
}

QString fechaLocal(const QDateTime& utc, const QTimeZone& zona) {
    return utc.isValid() ? utc.toTimeZone(zona).toString(QStringLiteral("dd/MM/yyyy")) : QString();
}

QString campoCsv(const QString& valor) {
    if (!valor.contains(QLatin1Char(';')) && !valor.contains(QLatin1Char('"')) &&
        !valor.contains(QLatin1Char('\n'))) {
        return valor;
    }
    QString copia = valor;
    copia.replace(QStringLiteral("\""), QStringLiteral("\"\""));
    return QLatin1Char('"') + copia + QLatin1Char('"');
}

}  // namespace

QString nombreMes(int mes) {
    static const QStringList nombres = {
        QStringLiteral("enero"), QStringLiteral("febrero"), QStringLiteral("marzo"),
        QStringLiteral("abril"), QStringLiteral("mayo"), QStringLiteral("junio"),
        QStringLiteral("julio"), QStringLiteral("agosto"), QStringLiteral("septiembre"),
        QStringLiteral("octubre"), QStringLiteral("noviembre"), QStringLiteral("diciembre")};
    return (mes >= 1 && mes <= 12) ? nombres.at(mes - 1) : QString();
}

QString generarHtml(const DatosInforme& d) {
    const ResumenMes& r = d.resumen;
    QString html;
    html += QStringLiteral(
        "<html><head><meta charset='utf-8'><style>"
        "body { font-family: sans-serif; font-size: 10pt; }"
        "h1 { font-size: 16pt; margin-bottom: 0; }"
        "table { border-collapse: collapse; width: 100%; }"
        "th { background: #2b5797; color: white; padding: 4px; }"
        "td { border-bottom: 1px solid #ccc; padding: 4px; }"
        ".incompleta { color: #b00020; }"
        "</style></head><body>");
    html += QStringLiteral("<h1>Registro de jornada · %1 de %2</h1>").arg(nombreMes(r.mes)).arg(r.anio);
    html += QStringLiteral("<p><b>Empresa:</b> %1<br><b>Trabajador/a:</b> %2%3<br>"
                           "<b>Jornada pactada:</b> %4 h semanales</p>")
                .arg(d.nombreNegocio.toHtmlEscaped(), d.empleado.nombre.toHtmlEscaped(),
                     d.empleado.dni.isEmpty() ? QString()
                                              : QStringLiteral(" (DNI %1)").arg(d.empleado.dni.toHtmlEscaped()),
                     formatearDuracion(static_cast<qint64>(d.empleado.jornadaSemanalMinutos) * 60));

    html += QStringLiteral("<table width='100%' cellspacing='0'><tr><th>Fecha</th><th>Entrada</th><th>Salida</th>"
                           "<th>Pausas</th><th>Trabajado</th></tr>");
    for (const ResumenDia& j : r.jornadas) {
        html += QStringLiteral("<tr%1><td>%2</td><td>%3</td><td>%4</td><td>%5</td><td>%6</td></tr>")
                    .arg(j.incompleta ? QStringLiteral(" class='incompleta'") : QString(),
                         j.fecha.toString(QStringLiteral("dd/MM/yyyy")), horaLocal(j.entradaUtc, d.zona),
                         j.incompleta ? QStringLiteral("sin salida") : horaLocal(j.salidaUtc, d.zona),
                         formatearDuracion(j.segundosPausa), formatearDuracion(j.segundosTrabajados));
    }
    html += QStringLiteral("</table>");

    html += QStringLiteral("<p><b>Total trabajado:</b> %1 h &nbsp; <b>Previsto:</b> %2 h &nbsp; "
                           "<b>Saldo:</b> %3 h</p>")
                .arg(formatearDuracion(r.segundosTrabajados), formatearDuracion(r.segundosPrevistos),
                     formatearDuracion(r.saldoSegundos));
    if (r.jornadasIncompletas > 0) {
        html += QStringLiteral("<p class='incompleta'>Hay %1 jornada(s) sin fichaje de salida.</p>")
                    .arg(r.jornadasIncompletas);
    }
    html += QStringLiteral("<p style='font-size:8pt;color:#666'>Generado el %1 (hora local). Registro diario "
                           "de jornada según el art. 34.9 del Estatuto de los Trabajadores.</p>")
                .arg(d.generadoUtc.toTimeZone(d.zona).toString(QStringLiteral("dd/MM/yyyy HH:mm")));
    html += QStringLiteral("<br><br><br><table width='100%'><tr><td width='50%'>Firma de la empresa</td><td width='50%'>Firma del trabajador/a</td></tr>"
                           "</table></body></html>");
    return html;
}

QString generarCsv(const DatosInforme& d) {
    QString csv = QStringLiteral("fecha;entrada;salida;pausas;trabajado;incompleta\r\n");
    for (const ResumenDia& j : d.resumen.jornadas) {
        const QStringList campos = {
            j.fecha.toString(Qt::ISODate),
            fechaLocal(j.entradaUtc, d.zona) + QLatin1Char(' ') + horaLocal(j.entradaUtc, d.zona),
            j.salidaUtc.isValid() ? fechaLocal(j.salidaUtc, d.zona) + QLatin1Char(' ') + horaLocal(j.salidaUtc, d.zona)
                                  : QString(),
            formatearDuracion(j.segundosPausa),
            formatearDuracion(j.segundosTrabajados),
            j.incompleta ? QStringLiteral("si") : QStringLiteral("no")};
        QStringList escapados;
        for (const QString& c : campos) {
            escapados.append(campoCsv(c));
        }
        csv += escapados.join(QLatin1Char(';')) + QStringLiteral("\r\n");
    }
    return csv;
}

ResultadoExportacion exportarPdf(const DatosInforme& datos, const QString& ruta) {
    QPdfWriter pdf(ruta);
    pdf.setPageSize(QPageSize(QPageSize::A4));
    pdf.setPageMargins(QMarginsF(15, 15, 15, 15), QPageLayout::Millimeter);
    pdf.setTitle(QStringLiteral("Registro de jornada - %1").arg(datos.empleado.nombre));
    pdf.setCreator(QStringLiteral("registro-jornada"));

    // QPdfWriter trabaja por defecto a 1200 ppp y el texto saldría diminuto:
    // se iguala a la resolución de pantalla para que los tamaños en pt sean los esperados.
    pdf.setResolution(96);

    QTextDocument documento;
    documento.setHtml(generarHtml(datos));
    documento.setPageSize(pdf.pageLayout().paintRectPixels(pdf.resolution()).size());
    documento.print(&pdf);

    if (!QFile::exists(ruta)) {
        return {false, ruta, QStringLiteral("No se ha podido crear el PDF.")};
    }
    return {true, ruta, {}};
}

ResultadoExportacion exportarCsv(const DatosInforme& datos, const QString& ruta) {
    // QSaveFile escribe en un temporal y lo renombra al final: si algo falla a medias,
    // no deja un archivo corrupto.
    QSaveFile archivo(ruta);
    if (!archivo.open(QIODevice::WriteOnly)) {
        return {false, ruta, archivo.errorString()};
    }
    archivo.write("\xEF\xBB\xBF");  // BOM: Excel reconoce el UTF-8 y muestra bien las tildes
    archivo.write(generarCsv(datos).toUtf8());
    if (!archivo.commit()) {
        return {false, ruta, archivo.errorString()};
    }
    return {true, ruta, {}};
}

}  // namespace rj
