#ifndef UI_TEXT_HPP
#define UI_TEXT_HPP

#include "PriorityTask.hpp"
#include "Task.hpp"

#include <QDate>
#include <QString>
#include <QStringList>

/**
 * @brief Spanish texts shown by the Qt interface.
 *
 * The model keeps its English names (they are saved in the CSV and the log);
 * these functions only translate what the user sees on screen.
 */
namespace UiText {

/**
 * @brief Spanish name of a status.
 *
 * @param status Status to name.
 * @return "Pendiente", "En curso" or "Completada".
 */
inline QString statusLabel(TaskStatus status) {
    switch (status) {
        case TaskStatus::InProgress:
            return QStringLiteral("En curso");
        case TaskStatus::Completed:
            return QStringLiteral("Completada");
        case TaskStatus::Pending:
        default:
            return QStringLiteral("Pendiente");
    }
}

/**
 * @brief Spanish name of a priority, without the word "Prioridad".
 *
 * @param priority Priority to name.
 * @return "Baja", "Media" or "Alta".
 */
inline QString priorityLabel(TaskPriority priority) {
    switch (priority) {
        case TaskPriority::Low:
            return QStringLiteral("Baja");
        case TaskPriority::High:
            return QStringLiteral("Alta");
        case TaskPriority::Medium:
        default:
            return QStringLiteral("Media");
    }
}

/**
 * @brief Short date in Spanish, for example "3 dic" or "3 dic 2027".
 *
 * The year is shown only when it is not the current one.
 *
 * @param date Date to format.
 * @return Formatted date.
 */
inline QString shortDate(const QDate& date) {
    static const QStringList months = {
        QStringLiteral("ene"), QStringLiteral("feb"), QStringLiteral("mar"), QStringLiteral("abr"),
        QStringLiteral("may"), QStringLiteral("jun"), QStringLiteral("jul"), QStringLiteral("ago"),
        QStringLiteral("sep"), QStringLiteral("oct"), QStringLiteral("nov"), QStringLiteral("dic")};

    QString text = QString::number(date.day()) + QLatin1Char(' ') + months.at(date.month() - 1);

    if (date.year() != QDate::currentDate().year()) {
        text += QLatin1Char(' ') + QString::number(date.year());
    }

    return text;
}

/**
 * @brief Text for "N tareas", with the right singular or plural.
 *
 * @param count Number of tasks.
 * @return "1 tarea" or "N tareas".
 */
inline QString taskCount(int count) {
    return count == 1 ? QStringLiteral("1 tarea") : QStringLiteral("%1 tareas").arg(count);
}

}  // namespace UiText

#endif  // UI_TEXT_HPP
