#pragma once

#include "core/calculadora-jornada.h"

#include <QAbstractTableModel>
#include <QTimeZone>

namespace rj {

// Modelo propio para la tabla de jornadas del mes. La vista solo pide los datos que
// muestra, y para refrescarla basta con llamar a establecer().
class ModeloResumenMes : public QAbstractTableModel {
    Q_OBJECT

public:
    enum Columna { Fecha, Entrada, Salida, Pausas, Trabajado, NumeroColumnas };

    explicit ModeloResumenMes(QObject* padre = nullptr);

    void establecer(const QList<ResumenDia>& jornadas, const QTimeZone& zona);

    int rowCount(const QModelIndex& padre = {}) const override;
    int columnCount(const QModelIndex& padre = {}) const override;
    QVariant data(const QModelIndex& indice, int rol = Qt::DisplayRole) const override;
    QVariant headerData(int seccion, Qt::Orientation orientacion, int rol = Qt::DisplayRole) const override;

private:
    QList<ResumenDia> jornadas_;
    QTimeZone zona_;
};

}  // namespace rj
