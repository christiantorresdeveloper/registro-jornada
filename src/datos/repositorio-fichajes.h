#pragma once

#include "core/tipos.h"

#include <QList>
#include <QSqlDatabase>

namespace rj {

struct Correccion {
    qint64 id = 0;
    qint64 fichajeId = 0;
    QDateTime valorAnteriorUtc;  // Inválido si el fichaje se añadió a mano
    QDateTime valorNuevoUtc;
    QString motivo;
    QDateTime instanteUtc;
};

struct ResultadoOperacion {
    bool ok = false;
    QString error;
    qint64 id = 0;
};

class RepositorioFichajes {
public:
    explicit RepositorioFichajes(QSqlDatabase db) : db_(std::move(db)) {}

    // Fichaje normal desde la pantalla de fichar. Comprueba que la secuencia es válida
    // (no se puede salir sin haber entrado, etc.) y que no es anterior al último fichaje.
    ResultadoOperacion fichar(qint64 empleadoId, TipoFichaje tipo, const QDateTime& instanteUtc);

    // Cambia la hora de un fichaje. Se guarda el valor anterior y el motivo, en una sola
    // transacción. Se rechaza si la secuencia resultante deja de ser válida.
    ResultadoOperacion corregir(qint64 fichajeId, const QDateTime& nuevoInstanteUtc, const QString& motivo,
                                const QDateTime& ahoraUtc);

    // Añade un fichaje olvidado (origen "manual") con su motivo en el historial.
    ResultadoOperacion anadirOlvidado(qint64 empleadoId, TipoFichaje tipo, const QDateTime& instanteUtc,
                                      const QString& motivo, const QDateTime& ahoraUtc);

    // Fichajes de un empleado entre dos instantes [desde, hasta), en orden cronológico.
    QList<Fichaje> listar(qint64 empleadoId, const QDateTime& desdeUtc, const QDateTime& hastaUtc) const;
    QList<Fichaje> listarTodos(qint64 empleadoId) const;
    QList<Correccion> historial(qint64 fichajeId) const;

private:
    ResultadoOperacion insertar(qint64 empleadoId, TipoFichaje tipo, const QDateTime& instanteUtc,
                                const QString& origen);

    QSqlDatabase db_;
};

// Formato con el que se guardan los instantes. Siempre igual, para que el orden
// alfabético en SQLite coincida con el cronológico.
QString instanteATexto(const QDateTime& utc);
QDateTime textoAInstante(const QString& texto);

}  // namespace rj
