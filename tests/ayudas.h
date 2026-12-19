#pragma once

#include "core/tipos.h"

#include <QList>
#include <QTimeZone>

#include <initializer_list>
#include <utility>

namespace prueba {

inline QTimeZone madrid() {
    return QTimeZone(QByteArrayLiteral("Europe/Madrid"));
}

// Instante a partir de una fecha y hora de Madrid, por ejemplo local(2026, 3, 29, 1, 30).
inline QDateTime local(int anio, int mes, int dia, int hora, int minuto) {
    return QDateTime(QDate(anio, mes, dia), QTime(hora, minuto), madrid()).toUTC();
}

inline rj::Fichaje fichaje(rj::TipoFichaje tipo, const QDateTime& utc) {
    rj::Fichaje f;
    f.tipo = tipo;
    f.instanteUtc = utc;
    return f;
}

}  // namespace prueba
