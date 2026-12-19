#include "core/validador-fichajes.h"

namespace rj {

Transicion aplicar(EstadoEmpleado actual, TipoFichaje tipo) {
    switch (actual) {
    case EstadoEmpleado::Fuera:
        if (tipo == TipoFichaje::Entrada) return {EstadoEmpleado::Trabajando, {}};
        return {std::nullopt, QStringLiteral("No se puede fichar «%1»: el empleado no ha fichado la entrada.")
                                  .arg(aTextoVisible(tipo))};
    case EstadoEmpleado::Trabajando:
        if (tipo == TipoFichaje::InicioPausa) return {EstadoEmpleado::EnPausa, {}};
        if (tipo == TipoFichaje::Salida) return {EstadoEmpleado::Fuera, {}};
        if (tipo == TipoFichaje::Entrada)
            return {std::nullopt, QStringLiteral("El empleado ya ha fichado la entrada.")};
        return {std::nullopt, QStringLiteral("El empleado no está en pausa.")};
    case EstadoEmpleado::EnPausa:
        if (tipo == TipoFichaje::FinPausa) return {EstadoEmpleado::Trabajando, {}};
        return {std::nullopt, QStringLiteral("El empleado está en pausa: primero debe fichar el fin de la pausa.")};
    }
    return {std::nullopt, QStringLiteral("Estado desconocido.")};
}

EstadoEmpleado estadoTras(const QList<Fichaje>& fichajesOrdenados) {
    EstadoEmpleado estado = EstadoEmpleado::Fuera;
    for (const Fichaje& f : fichajesOrdenados) {
        const Transicion t = aplicar(estado, f.tipo);
        // Una secuencia inválida (datos antiguos o importados) no bloquea la aplicación:
        // se toma el estado que indica el último fichaje.
        if (t.nuevoEstado) {
            estado = *t.nuevoEstado;
        } else {
            switch (f.tipo) {
            case TipoFichaje::Entrada:
            case TipoFichaje::FinPausa: estado = EstadoEmpleado::Trabajando; break;
            case TipoFichaje::InicioPausa: estado = EstadoEmpleado::EnPausa; break;
            case TipoFichaje::Salida: estado = EstadoEmpleado::Fuera; break;
            }
        }
    }
    return estado;
}

std::optional<QString> validarSecuencia(const QList<Fichaje>& fichajesOrdenados) {
    EstadoEmpleado estado = EstadoEmpleado::Fuera;
    QDateTime anterior;
    for (const Fichaje& f : fichajesOrdenados) {
        if (anterior.isValid() && f.instanteUtc < anterior) {
            return QStringLiteral("Los fichajes no están en orden cronológico.");
        }
        if (anterior.isValid() && f.instanteUtc == anterior) {
            return QStringLiteral("Hay dos fichajes en el mismo instante.");
        }
        const Transicion t = aplicar(estado, f.tipo);
        if (!t.nuevoEstado) {
            return t.error;
        }
        estado = *t.nuevoEstado;
        anterior = f.instanteUtc;
    }
    return std::nullopt;
}

}  // namespace rj
