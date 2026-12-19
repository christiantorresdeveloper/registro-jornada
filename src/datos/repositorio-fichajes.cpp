#include "datos/repositorio-fichajes.h"

#include "core/validador-fichajes.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

#include <algorithm>

namespace rj {

QString instanteATexto(const QDateTime& utc) {
    return utc.toUTC().toString(QStringLiteral("yyyy-MM-ddTHH:mm:ss.zzzZ"));
}

QDateTime textoAInstante(const QString& texto) {
    QDateTime resultado = QDateTime::fromString(texto, Qt::ISODateWithMs);
    return resultado.toUTC();
}

namespace {

const QString kColumnas = QStringLiteral(
    "SELECT f.id, f.empleado_id, f.tipo, f.instante_utc, f.origen, "
    "EXISTS (SELECT 1 FROM correccion c WHERE c.fichaje_id = f.id) FROM fichaje f ");

Fichaje leerFichaje(const QSqlQuery& q) {
    Fichaje f;
    f.id = q.value(0).toLongLong();
    f.empleadoId = q.value(1).toLongLong();
    f.tipo = desdeCodigo(q.value(2).toString()).value_or(TipoFichaje::Entrada);
    f.instanteUtc = textoAInstante(q.value(3).toString());
    f.origen = q.value(4).toString();
    f.corregido = q.value(5).toBool();
    return f;
}

void ordenar(QList<Fichaje>& fichajes) {
    std::stable_sort(fichajes.begin(), fichajes.end(),
                     [](const Fichaje& a, const Fichaje& b) { return a.instanteUtc < b.instanteUtc; });
}

ResultadoOperacion error(const QString& mensaje) {
    return {false, mensaje, 0};
}

}  // namespace

QList<Fichaje> RepositorioFichajes::listarTodos(qint64 empleadoId) const {
    QSqlQuery q(db_);
    q.prepare(kColumnas + QStringLiteral("WHERE f.empleado_id = ? ORDER BY f.instante_utc, f.id"));
    q.addBindValue(empleadoId);
    q.exec();
    QList<Fichaje> resultado;
    while (q.next()) {
        resultado.append(leerFichaje(q));
    }
    return resultado;
}

QList<Fichaje> RepositorioFichajes::listar(qint64 empleadoId, const QDateTime& desdeUtc,
                                           const QDateTime& hastaUtc) const {
    QSqlQuery q(db_);
    q.prepare(kColumnas + QStringLiteral("WHERE f.empleado_id = ? AND f.instante_utc >= ? AND f.instante_utc < ? "
                                         "ORDER BY f.instante_utc, f.id"));
    q.addBindValue(empleadoId);
    q.addBindValue(instanteATexto(desdeUtc));
    q.addBindValue(instanteATexto(hastaUtc));
    q.exec();
    QList<Fichaje> resultado;
    while (q.next()) {
        resultado.append(leerFichaje(q));
    }
    return resultado;
}

QList<Correccion> RepositorioFichajes::historial(qint64 fichajeId) const {
    QSqlQuery q(db_);
    q.prepare(QStringLiteral("SELECT id, fichaje_id, valor_anterior, valor_nuevo, motivo, instante_utc "
                             "FROM correccion WHERE fichaje_id = ? ORDER BY id"));
    q.addBindValue(fichajeId);
    q.exec();
    QList<Correccion> resultado;
    while (q.next()) {
        Correccion c;
        c.id = q.value(0).toLongLong();
        c.fichajeId = q.value(1).toLongLong();
        if (!q.value(2).isNull()) {
            c.valorAnteriorUtc = textoAInstante(q.value(2).toString());
        }
        c.valorNuevoUtc = textoAInstante(q.value(3).toString());
        c.motivo = q.value(4).toString();
        c.instanteUtc = textoAInstante(q.value(5).toString());
        resultado.append(c);
    }
    return resultado;
}

ResultadoOperacion RepositorioFichajes::insertar(qint64 empleadoId, TipoFichaje tipo,
                                                 const QDateTime& instanteUtc, const QString& origen) {
    QSqlQuery q(db_);
    q.prepare(QStringLiteral("INSERT INTO fichaje (empleado_id, tipo, instante_utc, origen) VALUES (?, ?, ?, ?)"));
    q.addBindValue(empleadoId);
    q.addBindValue(aCodigo(tipo));
    q.addBindValue(instanteATexto(instanteUtc));
    q.addBindValue(origen);
    if (!q.exec()) {
        return error(q.lastError().text());
    }
    return {true, {}, q.lastInsertId().toLongLong()};
}

ResultadoOperacion RepositorioFichajes::fichar(qint64 empleadoId, TipoFichaje tipo, const QDateTime& instanteUtc) {
    const QList<Fichaje> anteriores = listarTodos(empleadoId);
    if (!anteriores.isEmpty() && instanteUtc <= anteriores.last().instanteUtc) {
        return error(QStringLiteral("La hora es anterior al último fichaje. Revisa el reloj del equipo."));
    }
    const Transicion t = aplicar(estadoTras(anteriores), tipo);
    if (!t.nuevoEstado) {
        return error(t.error);
    }
    return insertar(empleadoId, tipo, instanteUtc, QStringLiteral("terminal"));
}

ResultadoOperacion RepositorioFichajes::corregir(qint64 fichajeId, const QDateTime& nuevoInstanteUtc,
                                                 const QString& motivo, const QDateTime& ahoraUtc) {
    if (motivo.trimmed().isEmpty()) {
        return error(QStringLiteral("El motivo de la corrección es obligatorio."));
    }
    if (nuevoInstanteUtc > ahoraUtc) {
        return error(QStringLiteral("No se puede fichar en el futuro."));
    }

    QSqlQuery q(db_);
    q.prepare(kColumnas + QStringLiteral("WHERE f.id = ?"));
    q.addBindValue(fichajeId);
    if (!q.exec() || !q.next()) {
        return error(QStringLiteral("El fichaje no existe."));
    }
    const Fichaje original = leerFichaje(q);

    // Comprobar la secuencia completa tal como quedaría.
    QList<Fichaje> todos = listarTodos(original.empleadoId);
    for (Fichaje& f : todos) {
        if (f.id == fichajeId) {
            f.instanteUtc = nuevoInstanteUtc;
        }
    }
    ordenar(todos);
    if (const auto problema = validarSecuencia(todos)) {
        return error(QStringLiteral("La corrección deja los fichajes en un estado no válido: %1").arg(*problema));
    }

    if (!db_.transaction()) {
        return error(db_.lastError().text());
    }
    QSqlQuery actualizar(db_);
    actualizar.prepare(QStringLiteral("UPDATE fichaje SET instante_utc = ? WHERE id = ?"));
    actualizar.addBindValue(instanteATexto(nuevoInstanteUtc));
    actualizar.addBindValue(fichajeId);

    QSqlQuery registrar(db_);
    registrar.prepare(QStringLiteral("INSERT INTO correccion (fichaje_id, valor_anterior, valor_nuevo, motivo, "
                                     "instante_utc) VALUES (?, ?, ?, ?, ?)"));
    registrar.addBindValue(fichajeId);
    registrar.addBindValue(instanteATexto(original.instanteUtc));
    registrar.addBindValue(instanteATexto(nuevoInstanteUtc));
    registrar.addBindValue(motivo.trimmed());
    registrar.addBindValue(instanteATexto(ahoraUtc));

    if (!actualizar.exec() || !registrar.exec()) {
        const QString mensaje = actualizar.lastError().isValid() ? actualizar.lastError().text()
                                                                 : registrar.lastError().text();
        db_.rollback();
        return error(mensaje);
    }
    if (!db_.commit()) {
        return error(db_.lastError().text());
    }
    return {true, {}, fichajeId};
}

ResultadoOperacion RepositorioFichajes::anadirOlvidado(qint64 empleadoId, TipoFichaje tipo,
                                                       const QDateTime& instanteUtc, const QString& motivo,
                                                       const QDateTime& ahoraUtc) {
    if (motivo.trimmed().isEmpty()) {
        return error(QStringLiteral("El motivo es obligatorio."));
    }
    if (instanteUtc > ahoraUtc) {
        return error(QStringLiteral("No se puede fichar en el futuro."));
    }

    QList<Fichaje> todos = listarTodos(empleadoId);
    Fichaje nuevo;
    nuevo.empleadoId = empleadoId;
    nuevo.tipo = tipo;
    nuevo.instanteUtc = instanteUtc;
    todos.append(nuevo);
    ordenar(todos);
    if (const auto problema = validarSecuencia(todos)) {
        return error(QStringLiteral("El fichaje no encaja con los demás: %1").arg(*problema));
    }

    if (!db_.transaction()) {
        return error(db_.lastError().text());
    }
    const ResultadoOperacion insertado = insertar(empleadoId, tipo, instanteUtc, QStringLiteral("manual"));
    if (!insertado.ok) {
        db_.rollback();
        return insertado;
    }
    QSqlQuery registrar(db_);
    registrar.prepare(QStringLiteral("INSERT INTO correccion (fichaje_id, valor_anterior, valor_nuevo, motivo, "
                                     "instante_utc) VALUES (?, NULL, ?, ?, ?)"));
    registrar.addBindValue(insertado.id);
    registrar.addBindValue(instanteATexto(instanteUtc));
    registrar.addBindValue(motivo.trimmed());
    registrar.addBindValue(instanteATexto(ahoraUtc));
    if (!registrar.exec()) {
        const QString mensaje = registrar.lastError().text();
        db_.rollback();
        return error(mensaje);
    }
    if (!db_.commit()) {
        return error(db_.lastError().text());
    }
    return insertado;
}

}  // namespace rj
