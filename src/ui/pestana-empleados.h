#pragma once

#include "datos/repositorio-empleados.h"

#include <QWidget>

class QSqlQueryModel;
class QSortFilterProxyModel;
class QTableView;

namespace rj {

class PestanaEmpleados : public QWidget {
    Q_OBJECT

public:
    PestanaEmpleados(QSqlDatabase db, QWidget* padre = nullptr);

signals:
    void empleadosCambiados();

private:
    void recargar();
    void anadir();
    void editar();
    void cambiarActivo();
    qint64 idSeleccionado() const;

    QSqlDatabase db_;
    RepositorioEmpleados repositorio_;
    QSqlQueryModel* modelo_ = nullptr;
    QSortFilterProxyModel* filtro_ = nullptr;
    QTableView* tabla_ = nullptr;
};

}  // namespace rj
