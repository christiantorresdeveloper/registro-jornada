#include "core/calculadora-jornada.h"

#include "core/validador-fichajes.h"

namespace rj {

QList<ResumenDia> calcularJornadas(const QList<Fichaje>& fichajesOrdenados, const QTimeZone& zona) {
    QList<ResumenDia> jornadas;
    EstadoEmpleado estado = EstadoEmpleado::Fuera;
    QDateTime desde;  // Inicio del tramo actual (trabajo o pausa)

    for (const Fichaje& f : fichajesOrdenados) {
        const Transicion t = aplicar(estado, f.tipo);
        if (!t.nuevoEstado) {
            // Fichaje que no encaja (por ejemplo, dos Entradas seguidas): la jornada abierta
            // queda incompleta y, si es una Entrada, empieza otra nueva.
            if (f.tipo != TipoFichaje::Entrada) {
                continue;
            }
            if (!jornadas.isEmpty() && estado != EstadoEmpleado::Fuera) {
                jornadas.last().incompleta = true;
            }
            estado = EstadoEmpleado::Fuera;
        }

        switch (f.tipo) {
        case TipoFichaje::Entrada: {
            ResumenDia jornada;
            jornada.fecha = f.instanteUtc.toTimeZone(zona).date();
            jornada.entradaUtc = f.instanteUtc;
            jornada.incompleta = true;  // Hasta que llegue la salida
            jornadas.append(jornada);
            break;
        }
        case TipoFichaje::InicioPausa:
            jornadas.last().segundosTrabajados += desde.secsTo(f.instanteUtc);
            break;
        case TipoFichaje::FinPausa:
            jornadas.last().segundosPausa += desde.secsTo(f.instanteUtc);
            break;
        case TipoFichaje::Salida:
            jornadas.last().segundosTrabajados += desde.secsTo(f.instanteUtc);
            jornadas.last().salidaUtc = f.instanteUtc;
            jornadas.last().incompleta = false;
            break;
        }
        desde = f.instanteUtc;
        estado = aplicar(estado, f.tipo).nuevoEstado.value_or(estado);
    }
    return jornadas;
}

int diasLaborables(int anio, int mes) {
    const QDate primero(anio, mes, 1);
    int total = 0;
    for (QDate d = primero; d.month() == mes; d = d.addDays(1)) {
        if (d.dayOfWeek() <= 5) {
            ++total;
        }
    }
    return total;
}

ResumenMes resumirMes(const QList<Fichaje>& fichajesOrdenados, const QTimeZone& zona, int anio,
                      int mes, int jornadaSemanalMinutos) {
    ResumenMes resumen;
    resumen.anio = anio;
    resumen.mes = mes;

    for (const ResumenDia& jornada : calcularJornadas(fichajesOrdenados, zona)) {
        if (jornada.fecha.year() != anio || jornada.fecha.month() != mes) {
            continue;
        }
        resumen.jornadas.append(jornada);
        resumen.segundosTrabajados += jornada.segundosTrabajados;
        if (jornada.incompleta) {
            ++resumen.jornadasIncompletas;
        }
    }

    // Jornada semanal repartida en 5 días laborables.
    resumen.segundosPrevistos =
        static_cast<qint64>(jornadaSemanalMinutos) * 60 * diasLaborables(anio, mes) / 5;
    resumen.saldoSegundos = resumen.segundosTrabajados - resumen.segundosPrevistos;
    return resumen;
}

QString formatearDuracion(qint64 segundos) {
    const bool negativo = segundos < 0;
    const qint64 minutos = (negativo ? -segundos : segundos) / 60;
    return QStringLiteral("%1%2:%3")
        .arg(negativo ? QStringLiteral("-") : QString())
        .arg(minutos / 60)
        .arg(minutos % 60, 2, 10, QLatin1Char('0'));
}

}  // namespace rj
