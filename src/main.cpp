#include "datos/base-datos.h"
#include "ui/ventana-principal.h"

#include <QApplication>
#include <QDir>
#include <QInputDialog>
#include <QMessageBox>
#include <QSettings>
#include <QStandardPaths>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QApplication::setOrganizationName(QStringLiteral("christiantorresdeveloper"));
    QApplication::setApplicationName(QStringLiteral("registro-jornada"));
    QApplication::setApplicationDisplayName(QStringLiteral("Registro de jornada"));
    QApplication::setApplicationVersion(QStringLiteral("1.0.0"));

    // La base de datos va en la carpeta de datos del usuario (en Windows, %APPDATA%),
    // no junto al .exe, donde un usuario normal no suele tener permiso de escritura.
    const QString carpeta = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(carpeta);
    const QString rutaBd = QDir(carpeta).filePath(QStringLiteral("registro-jornada.db"));

    rj::BaseDatos baseDatos(rutaBd, QStringLiteral("principal"));
    if (!baseDatos.abrir()) {
        QMessageBox::critical(nullptr, QStringLiteral("Registro de jornada"),
                              QStringLiteral("No se puede abrir la base de datos:\n%1\n\n%2")
                                  .arg(rutaBd, baseDatos.ultimoError()));
        return 1;
    }

    QSettings ajustes;
    QString negocio = ajustes.value(QStringLiteral("negocio")).toString();
    if (negocio.isEmpty()) {
        bool aceptado = false;
        negocio = QInputDialog::getText(nullptr, QStringLiteral("Bienvenida"),
                                        QStringLiteral("Nombre del negocio (aparecerá en los informes):"),
                                        QLineEdit::Normal, QString(), &aceptado)
                      .trimmed();
        if (!aceptado || negocio.isEmpty()) {
            negocio = QStringLiteral("Mi negocio");
        }
        ajustes.setValue(QStringLiteral("negocio"), negocio);
    }

    rj::VentanaPrincipal ventana(baseDatos.conexion(), negocio);
    ventana.show();
    return QApplication::exec();
}
