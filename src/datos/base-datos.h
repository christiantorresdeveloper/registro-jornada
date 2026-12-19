#pragma once

#include <QSqlDatabase>
#include <QString>

namespace rj {

// Abre (o crea) la base de datos SQLite y aplica las migraciones pendientes.
// Cada hilo necesita su propia conexión: Qt no permite usar una QSqlDatabase desde
// un hilo distinto del que la creó. Por eso las conexiones llevan nombre.
class BaseDatos {
public:
    // ruta ":memory:" crea una base de datos en memoria (útil en las pruebas).
    BaseDatos(const QString& ruta, const QString& nombreConexion);
    ~BaseDatos();

    BaseDatos(const BaseDatos&) = delete;
    BaseDatos& operator=(const BaseDatos&) = delete;

    bool abrir();
    QString ultimoError() const { return error_; }
    QSqlDatabase conexion() const;

    static constexpr int kVersionEsquema = 1;

private:
    bool migrar();

    QString nombreConexion_;
    QString error_;
};

}  // namespace rj
