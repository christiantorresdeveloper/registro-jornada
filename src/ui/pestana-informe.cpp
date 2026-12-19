#include "ui/pestana-informe.h"

#include "core/calculadora-jornada.h"
#include "ui/dialogo-correccion.h"
#include "ui/modelo-resumen-mes.h"

#include <QComboBox>
#include <QDateEdit>
#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QStandardItemModel>
#include <QStandardPaths>
#include <QTableView>
#include <QTimeZone>
#include <QUrl>
#include <QVBoxLayout>
#include <QtConcurrent/QtConcurrentRun>

namespace rj {

namespace {

constexpr int kRolId = Qt::UserRole + 1;

QTableView* crearTabla(QAbstractItemModel* modelo, QWidget* padre) {
    auto* tabla = new QTableView(padre);
    tabla->setModel(modelo);
    tabla->setSelectionBehavior(QAbstractItemView::SelectRows);
    tabla->setSelectionMode(QAbstractItemView::SingleSelection);
    tabla->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tabla->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    tabla->horizontalHeader()->setStretchLastSection(true);
    tabla->verticalHeader()->hide();
    return tabla;
}

QDateTime inicioDeMesUtc(const QDate& dia) {
    return QDate(dia.year(), dia.month(), 1).startOfDay(QTimeZone::systemTimeZone()).toUTC();
}

}  // namespace

PestanaInforme::PestanaInforme(QSqlDatabase db, const QString& nombreNegocio, QWidget* padre)
    : QWidget(padre), empleados_(db), fichajes_(db), nombreNegocio_(nombreNegocio) {
    selector_ = new QComboBox(this);
    mes_ = new QDateEdit(QDate::currentDate(), this);
    mes_->setDisplayFormat(QStringLiteral("MM/yyyy"));
    mes_->setCalendarPopup(true);

    modeloJornadas_ = new ModeloResumenMes(this);
    modeloFichajes_ = new QStandardItemModel(this);
    auto* tablaJornadas = crearTabla(modeloJornadas_, this);
    tablaFichajes_ = crearTabla(modeloFichajes_, this);

    totales_ = new QLabel(this);
    QFont fuente = totales_->font();
    fuente.setPointSize(fuente.pointSize() + 2);
    totales_->setFont(fuente);

    progreso_ = new QProgressBar(this);
    progreso_->setRange(0, 0);  // Barra "ocupado" sin porcentaje
    progreso_->setMaximumWidth(160);
    progreso_->hide();

    auto* botonCorregir = new QPushButton(QStringLiteral("Corregir hora..."), this);
    auto* botonOlvidado = new QPushButton(QStringLiteral("Añadir fichaje olvidado..."), this);
    auto* botonHistorial = new QPushButton(QStringLiteral("Ver historial"), this);
    botonPdf_ = new QPushButton(QStringLiteral("Exportar PDF..."), this);
    botonCsv_ = new QPushButton(QStringLiteral("Exportar CSV..."), this);

    auto* filtros = new QHBoxLayout;
    filtros->addWidget(new QLabel(QStringLiteral("Empleado:"), this));
    filtros->addWidget(selector_, 1);
    filtros->addWidget(new QLabel(QStringLiteral("Mes:"), this));
    filtros->addWidget(mes_);
    filtros->addWidget(progreso_);
    filtros->addWidget(botonPdf_);
    filtros->addWidget(botonCsv_);

    auto* grupoJornadas = new QGroupBox(QStringLiteral("Jornadas del mes"), this);
    auto* capaJornadas = new QVBoxLayout(grupoJornadas);
    capaJornadas->addWidget(tablaJornadas);
    capaJornadas->addWidget(totales_);

    auto* grupoFichajes = new QGroupBox(QStringLiteral("Fichajes"), this);
    auto* capaFichajes = new QVBoxLayout(grupoFichajes);
    capaFichajes->addWidget(tablaFichajes_);
    auto* accionesFichajes = new QHBoxLayout;
    accionesFichajes->addWidget(botonCorregir);
    accionesFichajes->addWidget(botonOlvidado);
    accionesFichajes->addWidget(botonHistorial);
    capaFichajes->addLayout(accionesFichajes);

    auto* tablas = new QHBoxLayout;
    tablas->addWidget(grupoJornadas, 3);
    tablas->addWidget(grupoFichajes, 2);

    auto* capa = new QVBoxLayout(this);
    capa->addLayout(filtros);
    capa->addLayout(tablas, 1);

    vigilante_ = new QFutureWatcher<ResultadoExportacion>(this);
    connect(vigilante_, &QFutureWatcher<ResultadoExportacion>::finished, this, &PestanaInforme::exportacionTerminada);

    connect(selector_, &QComboBox::currentIndexChanged, this, &PestanaInforme::recargar);
    connect(mes_, &QDateEdit::dateChanged, this, &PestanaInforme::recargar);
    connect(botonCorregir, &QPushButton::clicked, this, &PestanaInforme::corregirSeleccionado);
    connect(botonOlvidado, &QPushButton::clicked, this, &PestanaInforme::anadirOlvidado);
    connect(botonHistorial, &QPushButton::clicked, this, &PestanaInforme::verHistorial);
    connect(tablaFichajes_, &QTableView::doubleClicked, this, &PestanaInforme::corregirSeleccionado);
    connect(botonPdf_, &QPushButton::clicked, this, [this] { exportar(Formato::Pdf); });
    connect(botonCsv_, &QPushButton::clicked, this, [this] { exportar(Formato::Csv); });

    recargarEmpleados();
}

void PestanaInforme::recargarEmpleados() {
    const qint64 anterior = selector_->currentData().toLongLong();
    {
        const QSignalBlocker bloqueo(selector_);
        selector_->clear();
        // También los dados de baja: sus informes deben poder consultarse.
        for (const Empleado& e : empleados_.listar(false)) {
            selector_->addItem(e.activo ? e.nombre : QStringLiteral("%1 (baja)").arg(e.nombre), e.id);
        }
        const int indice = selector_->findData(anterior);
        if (indice >= 0) {
            selector_->setCurrentIndex(indice);
        }
    }
    recargar();
}

DatosInforme PestanaInforme::prepararDatos() const {
    DatosInforme datos;
    datos.nombreNegocio = nombreNegocio_;
    datos.zona = QTimeZone::systemTimeZone();
    datos.generadoUtc = QDateTime::currentDateTimeUtc();

    const auto empleado = empleados_.buscar(selector_->currentData().toLongLong());
    if (!empleado) {
        return datos;
    }
    datos.empleado = *empleado;

    // Se carga un día más para cerrar jornadas que empiezan el último día y acaban el siguiente.
    const QDateTime desde = inicioDeMesUtc(mes_->date());
    const QDateTime hasta = inicioDeMesUtc(mes_->date().addMonths(1)).addDays(1);
    const QList<Fichaje> fichajes = fichajes_.listar(empleado->id, desde, hasta);
    datos.resumen = resumirMes(fichajes, datos.zona, mes_->date().year(), mes_->date().month(),
                               empleado->jornadaSemanalMinutos);
    return datos;
}

void PestanaInforme::recargar() {
    const DatosInforme datos = prepararDatos();
    modeloJornadas_->establecer(datos.resumen.jornadas, datos.zona);

    modeloFichajes_->clear();
    modeloFichajes_->setHorizontalHeaderLabels(
        {QStringLiteral("Fecha y hora"), QStringLiteral("Tipo"), QStringLiteral("Observaciones")});
    if (datos.empleado.id != 0) {
        const QDateTime desde = inicioDeMesUtc(mes_->date());
        const QDateTime hasta = inicioDeMesUtc(mes_->date().addMonths(1));
        for (const Fichaje& f : fichajes_.listar(datos.empleado.id, desde, hasta)) {
            auto* fecha = new QStandardItem(f.instanteUtc.toLocalTime().toString(QStringLiteral("dd/MM/yyyy HH:mm")));
            fecha->setData(f.id, kRolId);
            QStringList notas;
            if (f.origen == u"manual") notas << QStringLiteral("añadido a mano");
            if (f.corregido) notas << QStringLiteral("corregido");
            modeloFichajes_->appendRow(
                {fecha, new QStandardItem(aTextoVisible(f.tipo)), new QStandardItem(notas.join(QStringLiteral(", ")))});
        }
    }

    const ResumenMes& r = datos.resumen;
    totales_->setText(QStringLiteral("Trabajado: <b>%1 h</b> · Previsto: %2 h · Saldo: <b>%3 h</b>%4")
                          .arg(formatearDuracion(r.segundosTrabajados), formatearDuracion(r.segundosPrevistos),
                               formatearDuracion(r.saldoSegundos),
                               r.jornadasIncompletas > 0
                                   ? QStringLiteral(" · <span style='color:#b00020'>%1 sin salida</span>")
                                         .arg(r.jornadasIncompletas)
                                   : QString()));
}

qint64 PestanaInforme::fichajeSeleccionado() const {
    const QModelIndexList filas = tablaFichajes_->selectionModel()->selectedRows(0);
    return filas.isEmpty() ? 0 : filas.first().data(kRolId).toLongLong();
}

void PestanaInforme::corregirSeleccionado() {
    const qint64 id = fichajeSeleccionado();
    if (id == 0) {
        QMessageBox::information(this, QStringLiteral("Corregir"), QStringLiteral("Selecciona un fichaje de la lista."));
        return;
    }
    const QList<Fichaje> todos = fichajes_.listarTodos(selector_->currentData().toLongLong());
    const auto it = std::find_if(todos.begin(), todos.end(), [id](const Fichaje& f) { return f.id == id; });
    if (it == todos.end()) {
        return;
    }

    DialogoCorreccion dialogo(DialogoCorreccion::Modo::Corregir, it->instanteUtc.toLocalTime(), it->tipo, this);
    if (dialogo.exec() != QDialog::Accepted) {
        return;
    }
    const ResultadoOperacion r =
        fichajes_.corregir(id, dialogo.instanteUtc(), dialogo.motivo(), QDateTime::currentDateTimeUtc());
    if (!r.ok) {
        QMessageBox::warning(this, QStringLiteral("No se ha podido corregir"), r.error);
        return;
    }
    emit mensaje(QStringLiteral("Fichaje corregido. El valor original queda en el historial."));
    recargar();
    emit fichajesModificados();
}

void PestanaInforme::anadirOlvidado() {
    const qint64 empleadoId = selector_->currentData().toLongLong();
    if (empleadoId == 0) {
        return;
    }
    DialogoCorreccion dialogo(DialogoCorreccion::Modo::Anadir, QDateTime::currentDateTime(), TipoFichaje::Salida,
                              this);
    if (dialogo.exec() != QDialog::Accepted) {
        return;
    }
    const ResultadoOperacion r = fichajes_.anadirOlvidado(empleadoId, dialogo.tipo(), dialogo.instanteUtc(),
                                                          dialogo.motivo(), QDateTime::currentDateTimeUtc());
    if (!r.ok) {
        QMessageBox::warning(this, QStringLiteral("No se ha podido añadir"), r.error);
        return;
    }
    emit mensaje(QStringLiteral("Fichaje añadido y anotado en el historial."));
    recargar();
    emit fichajesModificados();
}

void PestanaInforme::verHistorial() {
    const qint64 id = fichajeSeleccionado();
    if (id == 0) {
        QMessageBox::information(this, QStringLiteral("Historial"), QStringLiteral("Selecciona un fichaje de la lista."));
        return;
    }
    const QList<Correccion> cambios = fichajes_.historial(id);
    if (cambios.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("Historial"), QStringLiteral("Este fichaje no se ha modificado."));
        return;
    }
    QString texto;
    for (const Correccion& c : cambios) {
        const QString formato = QStringLiteral("dd/MM/yyyy HH:mm");
        texto += QStringLiteral("<p><b>%1</b><br>%2 → %3<br>Motivo: %4</p>")
                     .arg(c.instanteUtc.toLocalTime().toString(formato),
                          c.valorAnteriorUtc.isValid() ? c.valorAnteriorUtc.toLocalTime().toString(formato)
                                                       : QStringLiteral("(añadido a mano)"),
                          c.valorNuevoUtc.toLocalTime().toString(formato), c.motivo.toHtmlEscaped());
    }
    QMessageBox::information(this, QStringLiteral("Historial de cambios"), texto);
}

void PestanaInforme::exportar(Formato formato) {
    if (vigilante_->isRunning()) {
        return;  // Ya hay una exportación en marcha
    }
    const DatosInforme datos = prepararDatos();
    if (datos.empleado.id == 0) {
        return;
    }

    const bool esPdf = formato == Formato::Pdf;
    QString nombre = QStringLiteral("jornada %1 %2-%3.%4")
                         .arg(datos.empleado.nombre)
                         .arg(datos.resumen.anio)
                         .arg(datos.resumen.mes, 2, 10, QLatin1Char('0'))
                         .arg(esPdf ? QStringLiteral("pdf") : QStringLiteral("csv"));
    const QString carpeta = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    const QString ruta = QFileDialog::getSaveFileName(
        this, esPdf ? QStringLiteral("Guardar PDF") : QStringLiteral("Guardar CSV"), QDir(carpeta).filePath(nombre),
        esPdf ? QStringLiteral("PDF (*.pdf)") : QStringLiteral("CSV (*.csv)"));
    if (ruta.isEmpty()) {
        return;
    }

    botonPdf_->setEnabled(false);
    botonCsv_->setEnabled(false);
    progreso_->show();

    // El trabajo pesado va a un hilo del pool: la ventana sigue respondiendo.
    // Se captura `datos` por valor: el hilo no toca la base de datos ni ningún widget.
    vigilante_->setFuture(QtConcurrent::run([datos, ruta, esPdf] {
        return esPdf ? exportarPdf(datos, ruta) : exportarCsv(datos, ruta);
    }));
}

void PestanaInforme::exportacionTerminada() {
    progreso_->hide();
    botonPdf_->setEnabled(true);
    botonCsv_->setEnabled(true);

    const ResultadoExportacion r = vigilante_->result();
    if (!r.ok) {
        QMessageBox::warning(this, QStringLiteral("Error al exportar"), r.error);
        return;
    }
    emit mensaje(QStringLiteral("Informe guardado en %1").arg(QDir::toNativeSeparators(r.ruta)));
    if (QMessageBox::question(this, QStringLiteral("Informe exportado"), QStringLiteral("¿Abrir el archivo ahora?")) ==
        QMessageBox::Yes) {
        QDesktopServices::openUrl(QUrl::fromLocalFile(r.ruta));
    }
}

}  // namespace rj
