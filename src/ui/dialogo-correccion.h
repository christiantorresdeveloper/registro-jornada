#pragma once

#include "core/tipos.h"

#include <QDialog>

class QComboBox;
class QDateTimeEdit;
class QPlainTextEdit;
class QPushButton;

namespace rj {

// Sirve para dos cosas: corregir la hora de un fichaje existente (modo Corregir)
// o añadir uno olvidado (modo Anadir, que además deja elegir el tipo).
class DialogoCorreccion : public QDialog {
    Q_OBJECT

public:
    enum class Modo { Corregir, Anadir };

    DialogoCorreccion(Modo modo, const QDateTime& instanteLocal, TipoFichaje tipo, QWidget* padre = nullptr);

    QDateTime instanteUtc() const;
    TipoFichaje tipo() const;
    QString motivo() const;

private:
    QComboBox* tipo_ = nullptr;
    QDateTimeEdit* instante_ = nullptr;
    QPlainTextEdit* motivo_ = nullptr;
};

}  // namespace rj
