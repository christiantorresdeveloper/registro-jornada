#include "ui/dialogo-correccion.h"

#include <QComboBox>
#include <QDateTimeEdit>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>

namespace rj {

DialogoCorreccion::DialogoCorreccion(Modo modo, const QDateTime& instanteLocal, TipoFichaje tipo, QWidget* padre)
    : QDialog(padre) {
    setWindowTitle(modo == Modo::Corregir ? QStringLiteral("Corregir fichaje")
                                          : QStringLiteral("Añadir fichaje olvidado"));

    tipo_ = new QComboBox(this);
    for (TipoFichaje t : {TipoFichaje::Entrada, TipoFichaje::InicioPausa, TipoFichaje::FinPausa, TipoFichaje::Salida}) {
        tipo_->addItem(aTextoVisible(t), static_cast<int>(t));
    }
    tipo_->setCurrentIndex(tipo_->findData(static_cast<int>(tipo)));
    tipo_->setEnabled(modo == Modo::Anadir);

    instante_ = new QDateTimeEdit(instanteLocal, this);
    instante_->setDisplayFormat(QStringLiteral("dd/MM/yyyy HH:mm"));
    instante_->setCalendarPopup(true);
    instante_->setMaximumDateTime(QDateTime::currentDateTime());

    motivo_ = new QPlainTextEdit(this);
    motivo_->setPlaceholderText(QStringLiteral("Obligatorio. Ejemplo: olvidó fichar la salida, confirmado con el encargado."));
    motivo_->setMaximumHeight(80);

    auto* botones = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    QPushButton* aceptar = botones->button(QDialogButtonBox::Ok);
    aceptar->setEnabled(false);
    connect(motivo_, &QPlainTextEdit::textChanged, aceptar,
            [this, aceptar] { aceptar->setEnabled(!motivo_->toPlainText().trimmed().isEmpty()); });
    connect(botones, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(botones, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto* formulario = new QFormLayout(this);
    formulario->addRow(QStringLiteral("Tipo:"), tipo_);
    formulario->addRow(QStringLiteral("Fecha y hora:"), instante_);
    formulario->addRow(QStringLiteral("Motivo:"), motivo_);
    auto* nota = new QLabel(QStringLiteral("El valor original y el motivo quedan guardados en el historial "
                                           "y no se pueden borrar."),
                            this);
    nota->setWordWrap(true);
    formulario->addRow(nota);
    formulario->addRow(botones);
}

QDateTime DialogoCorreccion::instanteUtc() const {
    return instante_->dateTime().toUTC();
}

TipoFichaje DialogoCorreccion::tipo() const {
    return static_cast<TipoFichaje>(tipo_->currentData().toInt());
}

QString DialogoCorreccion::motivo() const {
    return motivo_->toPlainText().trimmed();
}

}  // namespace rj
