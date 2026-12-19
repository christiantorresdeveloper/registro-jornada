#pragma once

#include "core/tipos.h"

#include <QList>
#include <QString>

#include <optional>

namespace rj {

// Estado de un empleado después de aplicar sus fichajes en orden cronológico.
EstadoEmpleado estadoTras(const QList<Fichaje>& fichajesOrdenados);

// Estado al que se pasa con un fichaje, o el motivo por el que no está permitido.
// Reglas: Fuera -> Entrada; Trabajando -> Inicio de pausa o Salida; En pausa -> Fin de pausa.
struct Transicion {
    std::optional<EstadoEmpleado> nuevoEstado;
    QString error;
};
Transicion aplicar(EstadoEmpleado actual, TipoFichaje tipo);

// Comprueba que una lista completa de fichajes (por ejemplo, tras una corrección)
// sigue una secuencia válida y en orden cronológico. Devuelve el primer error o vacío.
std::optional<QString> validarSecuencia(const QList<Fichaje>& fichajesOrdenados);

}  // namespace rj
