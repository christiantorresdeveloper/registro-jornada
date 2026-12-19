#pragma once

#include "core/tipos.h"
#include "datos/repositorio-empleados.h"
#include "datos/repositorio-fichajes.h"

#include <QWidget>

class QComboBox;
class QLabel;
class QPushButton;
class QStandardItemModel;

namespace rj {

class PestanaFichar : public QWidget {
    Q_OBJECT

public:
    PestanaFichar(QSqlDatabase db, QWidget* padre = nullptr);

public slots:
    void recargarEmpleados();
    void recargarEstado();

signals:
    void fichajeRegistrado();
    void mensaje(const QString& texto);

private:
    void fichar(TipoFichaje tipo);
    void actualizarReloj();
    void actualizarBotones();
    qint64 empleadoSeleccionado() const;

    RepositorioEmpleados empleados_;
    RepositorioFichajes fichajes_;

    QComboBox* selector_ = nullptr;
    QLabel* reloj_ = nullptr;
    QLabel* estado_ = nullptr;
    QLabel* avisos_ = nullptr;
    QPushButton* botonEntrada_ = nullptr;
    QPushButton* botonPausa_ = nullptr;
    QPushButton* botonFinPausa_ = nullptr;
    QPushButton* botonSalida_ = nullptr;
    QStandardItemModel* modeloPlantilla_ = nullptr;
};

}  // namespace rj
