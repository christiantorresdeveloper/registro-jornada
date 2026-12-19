#include "core/tipos.h"

namespace rj {

QString aCodigo(TipoFichaje tipo) {
    switch (tipo) {
    case TipoFichaje::Entrada: return QStringLiteral("ENTRADA");
    case TipoFichaje::InicioPausa: return QStringLiteral("INICIO_PAUSA");
    case TipoFichaje::FinPausa: return QStringLiteral("FIN_PAUSA");
    case TipoFichaje::Salida: return QStringLiteral("SALIDA");
    }
    return {};
}

std::optional<TipoFichaje> desdeCodigo(const QString& codigo) {
    if (codigo == u"ENTRADA") return TipoFichaje::Entrada;
    if (codigo == u"INICIO_PAUSA") return TipoFichaje::InicioPausa;
    if (codigo == u"FIN_PAUSA") return TipoFichaje::FinPausa;
    if (codigo == u"SALIDA") return TipoFichaje::Salida;
    return std::nullopt;
}

QString aTextoVisible(TipoFichaje tipo) {
    switch (tipo) {
    case TipoFichaje::Entrada: return QStringLiteral("Entrada");
    case TipoFichaje::InicioPausa: return QStringLiteral("Inicio de pausa");
    case TipoFichaje::FinPausa: return QStringLiteral("Fin de pausa");
    case TipoFichaje::Salida: return QStringLiteral("Salida");
    }
    return {};
}

QString aTextoVisible(EstadoEmpleado estado) {
    switch (estado) {
    case EstadoEmpleado::Fuera: return QStringLiteral("Fuera");
    case EstadoEmpleado::Trabajando: return QStringLiteral("Trabajando");
    case EstadoEmpleado::EnPausa: return QStringLiteral("En pausa");
    }
    return {};
}

}  // namespace rj
