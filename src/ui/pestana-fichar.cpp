#include "ui/pestana-fichar.h"

#include "core/validador-fichajes.h"

#include <QComboBox>
#include <QFont>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QStandardItemModel>
#include <QTableView>
#include <QTimeZone>
#include <QTimer>
#include <QVBoxLayout>

namespace rj {

namespace {

QPushButton* crearBoton(const QString& texto, const QString& color, QWidget* padre) {
    auto* boton = new QPushButton(texto, padre);
    boton->setMinimumHeight(64);
    boton->setStyleSheet(QStringLiteral("QPushButton { font-size: 16pt; background: %1; color: white; "
                                        "border-radius: 6px; } QPushButton:disabled { background: #bbb; }")
                             .arg(color));
    return boton;
}

}  // namespace

PestanaFichar::PestanaFichar(QSqlDatabase db, QWidget* padre)
    : QWidget(padre), empleados_(db), fichajes_(db) {
    selector_ = new QComboBox(this);
    selector_->setMinimumHeight(36);

    reloj_ = new QLabel(this);
    QFont fuenteReloj = reloj_->font();
    fuenteReloj.setPointSize(40);
    fuenteReloj.setBold(true);
    reloj_->setFont(fuenteReloj);
    reloj_->setAlignment(Qt::AlignCenter);

    estado_ = new QLabel(this);
    estado_->setAlignment(Qt::AlignCenter);
    QFont fuenteEstado = estado_->font();
    fuenteEstado.setPointSize(14);
    estado_->setFont(fuenteEstado);

    avisos_ = new QLabel(this);
    avisos_->setWordWrap(true);
    avisos_->setStyleSheet(QStringLiteral("color: #b00020; font-weight: bold;"));

    botonEntrada_ = crearBoton(QStringLiteral("Entrada"), QStringLiteral("#2e7d32"), this);
    botonPausa_ = crearBoton(QStringLiteral("Pausa"), QStringLiteral("#f9a825"), this);
    botonFinPausa_ = crearBoton(QStringLiteral("Fin de pausa"), QStringLiteral("#1565c0"), this);
    botonSalida_ = crearBoton(QStringLiteral("Salida"), QStringLiteral("#c62828"), this);

    modeloPlantilla_ = new QStandardItemModel(this);
    auto* tabla = new QTableView(this);
    tabla->setModel(modeloPlantilla_);
    tabla->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tabla->setSelectionMode(QAbstractItemView::NoSelection);
    tabla->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    tabla->horizontalHeader()->setStretchLastSection(true);
    tabla->verticalHeader()->hide();

    auto* botones = new QHBoxLayout;
    botones->addWidget(botonEntrada_);
    botones->addWidget(botonPausa_);
    botones->addWidget(botonFinPausa_);
    botones->addWidget(botonSalida_);

    auto* capa = new QVBoxLayout(this);
    capa->addWidget(new QLabel(QStringLiteral("¿Quién ficha?"), this));
    capa->addWidget(selector_);
    capa->addWidget(reloj_);
    capa->addWidget(estado_);
    capa->addLayout(botones);
    capa->addWidget(avisos_);
    capa->addWidget(new QLabel(QStringLiteral("Plantilla ahora mismo:"), this));
    capa->addWidget(tabla, 1);

    connect(botonEntrada_, &QPushButton::clicked, this, [this] { fichar(TipoFichaje::Entrada); });
    connect(botonPausa_, &QPushButton::clicked, this, [this] { fichar(TipoFichaje::InicioPausa); });
    connect(botonFinPausa_, &QPushButton::clicked, this, [this] { fichar(TipoFichaje::FinPausa); });
    connect(botonSalida_, &QPushButton::clicked, this, [this] { fichar(TipoFichaje::Salida); });
    connect(selector_, &QComboBox::currentIndexChanged, this, &PestanaFichar::actualizarBotones);

    // El temporizador tiene padre: se para y se libera solo al cerrar la ventana.
    auto* temporizador = new QTimer(this);
    connect(temporizador, &QTimer::timeout, this, &PestanaFichar::actualizarReloj);
    temporizador->start(1000);
    actualizarReloj();

    recargarEmpleados();
}

qint64 PestanaFichar::empleadoSeleccionado() const {
    return selector_->currentData().toLongLong();
}

void PestanaFichar::actualizarReloj() {
    const QDateTime ahora = QDateTime::currentDateTime();
    reloj_->setText(ahora.toString(QStringLiteral("HH:mm:ss")));
}

void PestanaFichar::recargarEmpleados() {
    const qint64 anterior = empleadoSeleccionado();
    {
        // Evita que cada addItem dispare currentIndexChanged y una consulta.
        const QSignalBlocker bloqueo(selector_);
        selector_->clear();
        for (const Empleado& e : empleados_.listar(true)) {
            selector_->addItem(e.nombre, e.id);
        }
        const int indice = selector_->findData(anterior);
        if (indice >= 0) {
            selector_->setCurrentIndex(indice);
        }
    }
    recargarEstado();
}

void PestanaFichar::recargarEstado() {
    const QList<Empleado> lista = empleados_.listar(true);
    modeloPlantilla_->clear();
    modeloPlantilla_->setHorizontalHeaderLabels(
        {QStringLiteral("Empleado"), QStringLiteral("Estado"), QStringLiteral("Último fichaje")});

    QStringList sinSalida;
    const QDate hoy = QDate::currentDate();
    for (const Empleado& e : lista) {
        const QList<Fichaje> todos = fichajes_.listarTodos(e.id);
        const EstadoEmpleado estado = estadoTras(todos);
        QString ultimo;
        if (!todos.isEmpty()) {
            const QDateTime local = todos.last().instanteUtc.toLocalTime();
            ultimo = QStringLiteral("%1 · %2").arg(aTextoVisible(todos.last().tipo),
                                                  local.toString(QStringLiteral("dd/MM HH:mm")));
            // Sigue "dentro" desde otro día: se olvidó de fichar la salida.
            if (estado != EstadoEmpleado::Fuera && local.date() < hoy) {
                sinSalida.append(e.nombre);
            }
        }
        modeloPlantilla_->appendRow({new QStandardItem(e.nombre), new QStandardItem(aTextoVisible(estado)),
                                     new QStandardItem(ultimo)});
    }

    avisos_->setText(sinSalida.isEmpty()
                         ? QString()
                         : QStringLiteral("Fichajes sin salida de días anteriores: %1. Corrígelos en "
                                          "«Informe mensual» → «Añadir fichaje olvidado».")
                               .arg(sinSalida.join(QStringLiteral(", "))));
    if (lista.isEmpty()) {
        estado_->setText(QStringLiteral("Da de alta a tu plantilla en la pestaña «Empleados»."));
    }
    actualizarBotones();
}

void PestanaFichar::actualizarBotones() {
    const qint64 id = empleadoSeleccionado();
    if (id == 0) {
        for (QPushButton* b : {botonEntrada_, botonPausa_, botonFinPausa_, botonSalida_}) {
            b->setEnabled(false);
        }
        return;
    }
    const EstadoEmpleado estado = estadoTras(fichajes_.listarTodos(id));
    estado_->setText(QStringLiteral("Estado: %1").arg(aTextoVisible(estado)));
    botonEntrada_->setEnabled(estado == EstadoEmpleado::Fuera);
    botonPausa_->setEnabled(estado == EstadoEmpleado::Trabajando);
    botonFinPausa_->setEnabled(estado == EstadoEmpleado::EnPausa);
    botonSalida_->setEnabled(estado == EstadoEmpleado::Trabajando);
}

void PestanaFichar::fichar(TipoFichaje tipo) {
    const qint64 id = empleadoSeleccionado();
    const ResultadoOperacion r = fichajes_.fichar(id, tipo, QDateTime::currentDateTimeUtc());
    if (!r.ok) {
        QMessageBox::warning(this, QStringLiteral("No se ha podido fichar"), r.error);
        return;
    }
    emit mensaje(QStringLiteral("%1 de %2 registrada a las %3")
                     .arg(aTextoVisible(tipo), selector_->currentText(),
                          QDateTime::currentDateTime().toString(QStringLiteral("HH:mm"))));
    recargarEstado();
    emit fichajeRegistrado();
}

}  // namespace rj
