#include "ui/pestana-empleados.h"

#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpressionValidator>
#include <QSortFilterProxyModel>
#include <QSqlQuery>
#include <QSqlQueryModel>
#include <QTableView>
#include <QVBoxLayout>

#include <cmath>
#include <optional>

namespace rj {

namespace {

// Formulario de alta/edición. El diálogo vive en la pila: se destruye al salir de la función.
std::optional<Empleado> pedirEmpleado(QWidget* padre, const QString& titulo, Empleado inicial) {
    QDialog dialogo(padre);
    dialogo.setWindowTitle(titulo);

    auto* nombre = new QLineEdit(inicial.nombre, &dialogo);
    auto* dni = new QLineEdit(inicial.dni, &dialogo);
    dni->setPlaceholderText(QStringLiteral("Opcional, por ejemplo 12345678Z"));
    dni->setValidator(new QRegularExpressionValidator(
        QRegularExpression(QStringLiteral("^[0-9XYZxyz][0-9]{7}[A-Za-z]$")), dni));
    auto* horas = new QDoubleSpinBox(&dialogo);
    horas->setRange(1.0, 60.0);
    horas->setSingleStep(0.5);
    horas->setDecimals(1);
    horas->setSuffix(QStringLiteral(" h/semana"));
    horas->setValue(inicial.jornadaSemanalMinutos / 60.0);

    auto* botones = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialogo);
    QPushButton* aceptar = botones->button(QDialogButtonBox::Ok);
    aceptar->setEnabled(!inicial.nombre.trimmed().isEmpty());
    QObject::connect(nombre, &QLineEdit::textChanged, aceptar,
                     [aceptar](const QString& texto) { aceptar->setEnabled(!texto.trimmed().isEmpty()); });
    QObject::connect(botones, &QDialogButtonBox::accepted, &dialogo, &QDialog::accept);
    QObject::connect(botones, &QDialogButtonBox::rejected, &dialogo, &QDialog::reject);

    auto* formulario = new QFormLayout(&dialogo);
    formulario->addRow(QStringLiteral("Nombre:"), nombre);
    formulario->addRow(QStringLiteral("DNI/NIE:"), dni);
    formulario->addRow(QStringLiteral("Jornada pactada:"), horas);
    formulario->addRow(botones);

    if (dialogo.exec() != QDialog::Accepted) {
        return std::nullopt;
    }
    inicial.nombre = nombre->text().trimmed();
    inicial.dni = dni->text().trimmed().toUpper();
    inicial.jornadaSemanalMinutos = static_cast<int>(std::lround(horas->value() * 60.0));
    return inicial;
}

}  // namespace

PestanaEmpleados::PestanaEmpleados(QSqlDatabase db, QWidget* padre)
    : QWidget(padre), db_(db), repositorio_(db) {
    // Modelo/Vista: la tabla lee directamente del modelo; no se rellenan celdas a mano.
    modelo_ = new QSqlQueryModel(this);
    filtro_ = new QSortFilterProxyModel(this);
    filtro_->setSourceModel(modelo_);
    filtro_->setFilterCaseSensitivity(Qt::CaseInsensitive);
    filtro_->setFilterKeyColumn(-1);  // Busca en todas las columnas

    tabla_ = new QTableView(this);
    tabla_->setModel(filtro_);
    tabla_->setSortingEnabled(true);
    tabla_->sortByColumn(1, Qt::AscendingOrder);  // Por nombre (la columna 0 es el id oculto)
    tabla_->setSelectionBehavior(QAbstractItemView::SelectRows);
    tabla_->setSelectionMode(QAbstractItemView::SingleSelection);
    tabla_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tabla_->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    tabla_->horizontalHeader()->setStretchLastSection(true);
    tabla_->verticalHeader()->hide();

    auto* buscador = new QLineEdit(this);
    buscador->setPlaceholderText(QStringLiteral("Buscar por nombre o DNI..."));
    buscador->setClearButtonEnabled(true);
    connect(buscador, &QLineEdit::textChanged, filtro_, &QSortFilterProxyModel::setFilterFixedString);

    auto* botonAnadir = new QPushButton(QStringLiteral("Añadir..."), this);
    auto* botonEditar = new QPushButton(QStringLiteral("Editar..."), this);
    auto* botonActivo = new QPushButton(QStringLiteral("Dar de baja / reactivar"), this);
    connect(botonAnadir, &QPushButton::clicked, this, &PestanaEmpleados::anadir);
    connect(botonEditar, &QPushButton::clicked, this, &PestanaEmpleados::editar);
    connect(botonActivo, &QPushButton::clicked, this, &PestanaEmpleados::cambiarActivo);
    connect(tabla_, &QTableView::doubleClicked, this, &PestanaEmpleados::editar);

    auto* barra = new QHBoxLayout;
    barra->addWidget(buscador, 1);
    barra->addWidget(botonAnadir);
    barra->addWidget(botonEditar);
    barra->addWidget(botonActivo);

    auto* capa = new QVBoxLayout(this);
    capa->addLayout(barra);
    capa->addWidget(tabla_, 1);
    capa->addWidget(new QLabel(QStringLiteral("Los empleados no se borran: sus fichajes deben conservarse "
                                              "cuatro años. Al darlos de baja dejan de aparecer para fichar."),
                               this));

    recargar();
}

void PestanaEmpleados::recargar() {
    QSqlQuery consulta(db_);
    consulta.exec(QStringLiteral(
        "SELECT id, nombre AS Nombre, dni AS DNI, "
        "replace(printf('%.1f h', jornada_semanal_minutos / 60.0), '.', ',') AS 'Jornada semanal', "
        "CASE activo WHEN 1 THEN 'Sí' ELSE 'No' END AS Activo "
        "FROM empleado ORDER BY nombre COLLATE NOCASE"));
    modelo_->setQuery(std::move(consulta));
    tabla_->hideColumn(0);  // El id es interno
}

qint64 PestanaEmpleados::idSeleccionado() const {
    const QModelIndexList filas = tabla_->selectionModel()->selectedRows(0);
    if (filas.isEmpty()) {
        return 0;
    }
    return filas.first().data().toLongLong();
}

void PestanaEmpleados::anadir() {
    const auto nuevo = pedirEmpleado(this, QStringLiteral("Nuevo empleado"), Empleado{});
    if (!nuevo) {
        return;
    }
    if (!repositorio_.crear(*nuevo)) {
        QMessageBox::warning(this, QStringLiteral("Error"), QStringLiteral("No se ha podido guardar el empleado."));
        return;
    }
    recargar();
    emit empleadosCambiados();
}

void PestanaEmpleados::editar() {
    const auto actual = repositorio_.buscar(idSeleccionado());
    if (!actual) {
        QMessageBox::information(this, QStringLiteral("Editar"), QStringLiteral("Selecciona un empleado."));
        return;
    }
    const auto editado = pedirEmpleado(this, QStringLiteral("Editar empleado"), *actual);
    if (editado && repositorio_.actualizar(*editado)) {
        recargar();
        emit empleadosCambiados();
    }
}

void PestanaEmpleados::cambiarActivo() {
    const auto actual = repositorio_.buscar(idSeleccionado());
    if (!actual) {
        QMessageBox::information(this, QStringLiteral("Baja"), QStringLiteral("Selecciona un empleado."));
        return;
    }
    if (repositorio_.cambiarActivo(actual->id, !actual->activo)) {
        recargar();
        emit empleadosCambiados();
    }
}

}  // namespace rj
