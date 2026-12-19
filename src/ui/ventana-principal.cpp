#include "ui/ventana-principal.h"

#include "ui/pestana-empleados.h"
#include "ui/pestana-fichar.h"
#include "ui/pestana-informe.h"

#include <QApplication>
#include <QMenuBar>
#include <QMessageBox>
#include <QStatusBar>
#include <QTabWidget>

namespace rj {

VentanaPrincipal::VentanaPrincipal(QSqlDatabase db, const QString& nombreNegocio, QWidget* padre)
    : QMainWindow(padre) {
    setWindowTitle(QStringLiteral("Registro de jornada · %1").arg(nombreNegocio));
    resize(960, 640);

    auto* pestanas = new QTabWidget(this);  // El padre se encarga de liberarlo
    fichar_ = new PestanaFichar(db, pestanas);
    empleados_ = new PestanaEmpleados(db, pestanas);
    informe_ = new PestanaInforme(db, nombreNegocio, pestanas);
    pestanas->addTab(fichar_, QStringLiteral("Fichar"));
    pestanas->addTab(informe_, QStringLiteral("Informe mensual"));
    pestanas->addTab(empleados_, QStringLiteral("Empleados"));
    setCentralWidget(pestanas);

    // Sintaxis moderna de conexión: si la señal o el slot no existen, no compila.
    connect(empleados_, &PestanaEmpleados::empleadosCambiados, fichar_, &PestanaFichar::recargarEmpleados);
    connect(empleados_, &PestanaEmpleados::empleadosCambiados, informe_, &PestanaInforme::recargarEmpleados);
    connect(fichar_, &PestanaFichar::fichajeRegistrado, informe_, &PestanaInforme::recargar);
    connect(fichar_, &PestanaFichar::mensaje, statusBar(),
            [this](const QString& texto) { statusBar()->showMessage(texto, 5000); });
    connect(informe_, &PestanaInforme::mensaje, statusBar(),
            [this](const QString& texto) { statusBar()->showMessage(texto, 8000); });
    connect(informe_, &PestanaInforme::fichajesModificados, fichar_, &PestanaFichar::recargarEstado);

    crearMenus();
}

void VentanaPrincipal::crearMenus() {
    QMenu* archivo = menuBar()->addMenu(QStringLiteral("&Archivo"));
    archivo->addAction(QStringLiteral("&Salir"), QKeySequence::Quit, this, &QWidget::close);

    QMenu* ayuda = menuBar()->addMenu(QStringLiteral("A&yuda"));
    ayuda->addAction(QStringLiteral("&Acerca de"), this, [this] {
        QMessageBox::about(this, QStringLiteral("Acerca de"),
                           QStringLiteral("<b>Registro de jornada %1</b><br>"
                                          "Fichaje sencillo para pequeños negocios.<br>"
                                          "Hecho con C++ y Qt %2.")
                               .arg(QApplication::applicationVersion(), QString::fromLatin1(qVersion())));
    });
}

}  // namespace rj
