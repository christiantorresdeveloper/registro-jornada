#include "ui/modelo-resumen-mes.h"

#include <QBrush>
#include <QColor>
#include <QLocale>

namespace rj {

ModeloResumenMes::ModeloResumenMes(QObject* padre) : QAbstractTableModel(padre) {}

void ModeloResumenMes::establecer(const QList<ResumenDia>& jornadas, const QTimeZone& zona) {
    beginResetModel();
    jornadas_ = jornadas;
    zona_ = zona;
    endResetModel();
}

int ModeloResumenMes::rowCount(const QModelIndex& padre) const {
    return padre.isValid() ? 0 : static_cast<int>(jornadas_.size());
}

int ModeloResumenMes::columnCount(const QModelIndex& padre) const {
    return padre.isValid() ? 0 : NumeroColumnas;
}

QVariant ModeloResumenMes::data(const QModelIndex& indice, int rol) const {
    if (!indice.isValid() || indice.row() >= jornadas_.size()) {
        return {};
    }
    const ResumenDia& j = jornadas_.at(indice.row());

    if (rol == Qt::ForegroundRole && j.incompleta) {
        return QBrush(QColor(0xb0, 0x00, 0x20));
    }
    if (rol == Qt::TextAlignmentRole && indice.column() != Fecha) {
        return QVariant::fromValue(Qt::AlignCenter);
    }
    if (rol != Qt::DisplayRole) {
        return {};
    }

    switch (indice.column()) {
    case Fecha: {
        const QLocale espanol(QLocale::Spanish, QLocale::Spain);
        return espanol.toString(j.fecha, QStringLiteral("ddd dd/MM/yyyy"));
    }
    case Entrada: return j.entradaUtc.toTimeZone(zona_).toString(QStringLiteral("HH:mm"));
    case Salida:
        if (j.incompleta) return QStringLiteral("sin salida");
        // Si la salida es otro día (turno de noche) se indica la fecha.
        if (j.salidaUtc.toTimeZone(zona_).date() != j.fecha)
            return j.salidaUtc.toTimeZone(zona_).toString(QStringLiteral("HH:mm (dd/MM)"));
        return j.salidaUtc.toTimeZone(zona_).toString(QStringLiteral("HH:mm"));
    case Pausas: return formatearDuracion(j.segundosPausa);
    case Trabajado: return formatearDuracion(j.segundosTrabajados);
    default: return {};
    }
}

QVariant ModeloResumenMes::headerData(int seccion, Qt::Orientation orientacion, int rol) const {
    if (orientacion != Qt::Horizontal || rol != Qt::DisplayRole) {
        return QAbstractTableModel::headerData(seccion, orientacion, rol);
    }
    switch (seccion) {
    case Fecha: return QStringLiteral("Fecha");
    case Entrada: return QStringLiteral("Entrada");
    case Salida: return QStringLiteral("Salida");
    case Pausas: return QStringLiteral("Pausas");
    case Trabajado: return QStringLiteral("Trabajado");
    default: return {};
    }
}

}  // namespace rj
