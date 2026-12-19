#include "datos/repositorio-empleados.h"

#include <QSqlQuery>
#include <QVariant>

namespace rj {

namespace {

Empleado leerEmpleado(const QSqlQuery& q) {
    Empleado e;
    e.id = q.value(0).toLongLong();
    e.nombre = q.value(1).toString();
    e.dni = q.value(2).toString();
    e.jornadaSemanalMinutos = q.value(3).toInt();
    e.activo = q.value(4).toBool();
    return e;
}

bool esValido(const Empleado& e) {
    return !e.nombre.trimmed().isEmpty() && e.jornadaSemanalMinutos > 0;
}

}  // namespace

std::optional<qint64> RepositorioEmpleados::crear(const Empleado& empleado) {
    if (!esValido(empleado)) {
        return std::nullopt;
    }
    QSqlQuery q(db_);
    q.prepare(QStringLiteral("INSERT INTO empleado (nombre, dni, jornada_semanal_minutos, activo) "
                             "VALUES (?, ?, ?, ?)"));
    q.addBindValue(empleado.nombre.trimmed());
    q.addBindValue(empleado.dni.trimmed());
    q.addBindValue(empleado.jornadaSemanalMinutos);
    q.addBindValue(empleado.activo ? 1 : 0);
    if (!q.exec()) {
        return std::nullopt;
    }
    return q.lastInsertId().toLongLong();
}

bool RepositorioEmpleados::actualizar(const Empleado& empleado) {
    if (!esValido(empleado)) {
        return false;
    }
    QSqlQuery q(db_);
    q.prepare(QStringLiteral("UPDATE empleado SET nombre = ?, dni = ?, jornada_semanal_minutos = ?, "
                             "activo = ? WHERE id = ?"));
    q.addBindValue(empleado.nombre.trimmed());
    q.addBindValue(empleado.dni.trimmed());
    q.addBindValue(empleado.jornadaSemanalMinutos);
    q.addBindValue(empleado.activo ? 1 : 0);
    q.addBindValue(empleado.id);
    return q.exec() && q.numRowsAffected() == 1;
}

bool RepositorioEmpleados::cambiarActivo(qint64 id, bool activo) {
    QSqlQuery q(db_);
    q.prepare(QStringLiteral("UPDATE empleado SET activo = ? WHERE id = ?"));
    q.addBindValue(activo ? 1 : 0);
    q.addBindValue(id);
    return q.exec() && q.numRowsAffected() == 1;
}

std::optional<Empleado> RepositorioEmpleados::buscar(qint64 id) const {
    QSqlQuery q(db_);
    q.prepare(QStringLiteral("SELECT id, nombre, dni, jornada_semanal_minutos, activo FROM empleado WHERE id = ?"));
    q.addBindValue(id);
    if (q.exec() && q.next()) {
        return leerEmpleado(q);
    }
    return std::nullopt;
}

QList<Empleado> RepositorioEmpleados::listar(bool soloActivos) const {
    QSqlQuery q(db_);
    q.exec(soloActivos
               ? QStringLiteral("SELECT id, nombre, dni, jornada_semanal_minutos, activo FROM empleado "
                                "WHERE activo = 1 ORDER BY nombre COLLATE NOCASE")
               : QStringLiteral("SELECT id, nombre, dni, jornada_semanal_minutos, activo FROM empleado "
                                "ORDER BY nombre COLLATE NOCASE"));
    QList<Empleado> resultado;
    while (q.next()) {
        resultado.append(leerEmpleado(q));
    }
    return resultado;
}

}  // namespace rj
