#pragma once

#include <QDateTime>
#include <QString>

#include <optional>

namespace rj {

enum class TipoFichaje { Entrada, InicioPausa, FinPausa, Salida };

// Texto que se guarda en la base de datos ("ENTRADA"...) y su lectura.
QString aCodigo(TipoFichaje tipo);
std::optional<TipoFichaje> desdeCodigo(const QString& codigo);

// Texto para mostrar al usuario ("Entrada", "Inicio de pausa"...).
QString aTextoVisible(TipoFichaje tipo);

enum class EstadoEmpleado { Fuera, Trabajando, EnPausa };

QString aTextoVisible(EstadoEmpleado estado);

struct Empleado {
    qint64 id = 0;
    QString nombre;
    QString dni;
    int jornadaSemanalMinutos = 40 * 60;
    bool activo = true;
};

struct Fichaje {
    qint64 id = 0;
    qint64 empleadoId = 0;
    TipoFichaje tipo = TipoFichaje::Entrada;
    // Siempre en UTC. Se convierte a hora local solo al mostrarlo: así el cambio de hora
    // de marzo y octubre no descuadra las horas trabajadas.
    QDateTime instanteUtc;
    QString origen;        // "terminal" (fichaje normal) o "manual" (añadido por corrección)
    bool corregido = false;  // Tiene al menos una corrección en el historial
};

}  // namespace rj
