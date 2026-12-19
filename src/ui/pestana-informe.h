#pragma once

#include "datos/repositorio-empleados.h"
#include "datos/repositorio-fichajes.h"
#include "exportar/informe-mensual.h"

#include <QFutureWatcher>
#include <QWidget>

class QComboBox;
class QDateEdit;
class QLabel;
class QProgressBar;
class QPushButton;
class QStandardItemModel;
class QTableView;

namespace rj {

class ModeloResumenMes;

class PestanaInforme : public QWidget {
    Q_OBJECT

public:
    PestanaInforme(QSqlDatabase db, const QString& nombreNegocio, QWidget* padre = nullptr);

public slots:
    void recargarEmpleados();
    void recargar();

signals:
    void mensaje(const QString& texto);
    void fichajesModificados();

private:
    enum class Formato { Pdf, Csv };

    void corregirSeleccionado();
    void anadirOlvidado();
    void verHistorial();
    void exportar(Formato formato);
    void exportacionTerminada();
    qint64 fichajeSeleccionado() const;
    DatosInforme prepararDatos() const;

    RepositorioEmpleados empleados_;
    RepositorioFichajes fichajes_;
    QString nombreNegocio_;

    QComboBox* selector_ = nullptr;
    QDateEdit* mes_ = nullptr;
    ModeloResumenMes* modeloJornadas_ = nullptr;
    QStandardItemModel* modeloFichajes_ = nullptr;
    QTableView* tablaFichajes_ = nullptr;
    QLabel* totales_ = nullptr;
    QProgressBar* progreso_ = nullptr;
    QPushButton* botonPdf_ = nullptr;
    QPushButton* botonCsv_ = nullptr;

    // Avisa en el hilo principal cuando termina la exportación en segundo plano.
    QFutureWatcher<ResultadoExportacion>* vigilante_ = nullptr;
};

}  // namespace rj
