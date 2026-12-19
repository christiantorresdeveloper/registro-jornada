#pragma once

#include "core/tipos.h"

#include <QList>
#include <QSqlDatabase>

#include <optional>

namespace rj {

class RepositorioEmpleados {
public:
    explicit RepositorioEmpleados(QSqlDatabase db) : db_(std::move(db)) {}

    // Devuelve el id nuevo, o vacío si falla (nombre vacío, jornada no válida...).
    std::optional<qint64> crear(const Empleado& empleado);
    bool actualizar(const Empleado& empleado);
    // Los empleados no se borran (sus fichajes deben conservarse): se desactivan.
    bool cambiarActivo(qint64 id, bool activo);

    std::optional<Empleado> buscar(qint64 id) const;
    QList<Empleado> listar(bool soloActivos) const;

private:
    QSqlDatabase db_;
};

}  // namespace rj
