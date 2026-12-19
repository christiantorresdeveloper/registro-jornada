#pragma once

#include "core/tipos.h"

#include <QDate>
#include <QList>
#include <QTimeZone>

namespace rj {

// Una jornada: desde una Entrada hasta su Salida. Se asigna al día local de la entrada,
// así un turno de noche (22:00 a 06:00) cuenta entero en el día en que empezó.
struct ResumenDia {
    QDate fecha;
    qint64 segundosTrabajados = 0;
    qint64 segundosPausa = 0;
    QDateTime entradaUtc;
    QDateTime salidaUtc;    // Inválido si la jornada no tiene salida
    bool incompleta = false;  // Falta la salida (o el fin de una pausa)
};

struct ResumenMes {
    int anio = 0;
    int mes = 0;
    QList<ResumenDia> jornadas;
    qint64 segundosTrabajados = 0;
    qint64 segundosPrevistos = 0;  // Según la jornada semanal pactada, de lunes a viernes
    qint64 saldoSegundos = 0;      // Positivo: horas de más; negativo: horas de menos
    int jornadasIncompletas = 0;
};

// Agrupa los fichajes (ordenados cronológicamente) en jornadas.
// Los intervalos se miden en UTC, por lo que una jornada que cruza el cambio de hora
// dura lo que realmente se ha trabajado (no una hora de más o de menos).
QList<ResumenDia> calcularJornadas(const QList<Fichaje>& fichajesOrdenados, const QTimeZone& zona);

// Resumen de un mes para un empleado. Solo cuenta las jornadas que empiezan en ese mes.
ResumenMes resumirMes(const QList<Fichaje>& fichajesOrdenados, const QTimeZone& zona, int anio,
                      int mes, int jornadaSemanalMinutos);

// Días de lunes a viernes de un mes.
int diasLaborables(int anio, int mes);

// "7:30", "-1:05", "0:00"
QString formatearDuracion(qint64 segundos);

}  // namespace rj
