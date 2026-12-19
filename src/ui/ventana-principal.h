#pragma once

#include <QMainWindow>
#include <QSqlDatabase>

namespace rj {

class PestanaFichar;
class PestanaEmpleados;
class PestanaInforme;

class VentanaPrincipal : public QMainWindow {
    Q_OBJECT

public:
    VentanaPrincipal(QSqlDatabase db, const QString& nombreNegocio, QWidget* padre = nullptr);

private:
    void crearMenus();

    // Punteros "observadores": el dueño es Qt (sistema padre/hijo), no esta clase.
    // Por eso no hay delete en ningún sitio.
    PestanaFichar* fichar_ = nullptr;
    PestanaEmpleados* empleados_ = nullptr;
    PestanaInforme* informe_ = nullptr;
};

}  // namespace rj
