#include "datos/base-datos.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>

namespace rj {

BaseDatos::BaseDatos(const QString& ruta, const QString& nombreConexion)
    : nombreConexion_(nombreConexion) {
    QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), nombreConexion_);
    db.setDatabaseName(ruta);
}

BaseDatos::~BaseDatos() {
    {
        // La copia local debe destruirse antes de removeDatabase, o Qt avisa de que
        // la conexión sigue en uso.
        QSqlDatabase db = QSqlDatabase::database(nombreConexion_, false);
        if (db.isOpen()) {
            db.close();
        }
    }
    QSqlDatabase::removeDatabase(nombreConexion_);
}

QSqlDatabase BaseDatos::conexion() const {
    return QSqlDatabase::database(nombreConexion_, false);
}

bool BaseDatos::abrir() {
    QSqlDatabase db = conexion();
    if (!db.isValid()) {
        error_ = QStringLiteral("No está disponible el driver de SQLite (QSQLITE).");
        return false;
    }
    if (!db.open()) {
        error_ = db.lastError().text();
        return false;
    }
    QSqlQuery q(db);
    q.exec(QStringLiteral("PRAGMA foreign_keys = ON"));
    return migrar();
}

bool BaseDatos::migrar() {
    QSqlDatabase db = conexion();
    QSqlQuery q(db);

    if (!q.exec(QStringLiteral("CREATE TABLE IF NOT EXISTS version_esquema (version INTEGER NOT NULL)"))) {
        error_ = q.lastError().text();
        return false;
    }
    int version = 0;
    if (q.exec(QStringLiteral("SELECT MAX(version) FROM version_esquema")) && q.next()) {
        version = q.value(0).toInt();
    }
    if (version >= kVersionEsquema) {
        return true;
    }

    // Migración 1: esquema inicial. Las siguientes versiones añadirán bloques "if (version < N)".
    const QStringList sentencias = {
        QStringLiteral(R"(CREATE TABLE empleado (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            nombre TEXT NOT NULL,
            dni TEXT,
            jornada_semanal_minutos INTEGER NOT NULL DEFAULT 2400 CHECK (jornada_semanal_minutos > 0),
            activo INTEGER NOT NULL DEFAULT 1))"),
        QStringLiteral(R"(CREATE TABLE fichaje (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            empleado_id INTEGER NOT NULL REFERENCES empleado(id),
            tipo TEXT NOT NULL CHECK (tipo IN ('ENTRADA', 'INICIO_PAUSA', 'FIN_PAUSA', 'SALIDA')),
            instante_utc TEXT NOT NULL,
            origen TEXT NOT NULL DEFAULT 'terminal'))"),
        QStringLiteral("CREATE INDEX idx_fichaje_empleado_instante ON fichaje(empleado_id, instante_utc)"),
        // Historial de correcciones: el valor original nunca se pierde.
        QStringLiteral(R"(CREATE TABLE correccion (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            fichaje_id INTEGER NOT NULL REFERENCES fichaje(id),
            valor_anterior TEXT,
            valor_nuevo TEXT NOT NULL,
            motivo TEXT NOT NULL CHECK (length(trim(motivo)) > 0),
            instante_utc TEXT NOT NULL))"),
        // Los fichajes no se pueden borrar: así lo exige la fiabilidad del registro.
        QStringLiteral(R"(CREATE TRIGGER fichaje_no_borrable BEFORE DELETE ON fichaje
            BEGIN SELECT RAISE(ABORT, 'Los fichajes no se pueden borrar'); END)"),
        QStringLiteral(R"(CREATE TRIGGER correccion_inalterable BEFORE UPDATE ON correccion
            BEGIN SELECT RAISE(ABORT, 'El historial de correcciones no se puede modificar'); END)"),
        QStringLiteral("INSERT INTO version_esquema (version) VALUES (1)"),
    };

    if (!db.transaction()) {
        error_ = db.lastError().text();
        return false;
    }
    for (const QString& sql : sentencias) {
        if (!q.exec(sql)) {
            error_ = q.lastError().text();
            db.rollback();
            return false;
        }
    }
    return db.commit();
}

}  // namespace rj
