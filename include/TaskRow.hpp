#ifndef TASK_ROW_HPP
#define TASK_ROW_HPP

#include "Task.hpp"

#include <QWidget>

class QLabel;
class QFrame;

/**
 * @brief Widget shown in one row of the task list: title, description and status pill.
 *
 * It is built only with normal widgets (QLabel and QFrame) that have an
 * objectName and dynamic properties, so every color, size and padding is
 * defined in styles/main.qss and not in the code:
 *
 *   QLabel#taskTitle, QLabel#taskDescription, QFrame#statusPill,
 *   QLabel#statusDot[status="pending" | "inProgress" | "completed"],
 *   QLabel#statusText, QFrame#pillDivider, QLabel#detailText[tone="danger" | "warning"].
 *
 * The row lets the mouse go through it, so clicks and double clicks reach
 * the list as if the row were not there.
 */
class TaskRow : public QWidget {
public:
    /**
     * @brief Builds the row for a task.
     *
     * @param task Task shown in the row.
     * @param parent Parent widget (the viewport of the list).
     */
    explicit TaskRow(const Task& task, QWidget* parent = nullptr);

protected:
    /**
     * @brief Cuts the title and the description with "..." when the row gets narrower.
     *
     * @param event Resize information.
     */
    void resizeEvent(QResizeEvent* event) override;

private:
    QString fullTitle;
    QString fullDescription;

    QLabel* titleLabel = nullptr;
    QLabel* descriptionLabel = nullptr;

    /**
     * @brief Builds the pill with the status and, if the task has one, its priority or due date.
     *
     * @param task Task shown in the row.
     * @return The pill.
     */
    QFrame* buildPill(const Task& task);

    /**
     * @brief Puts the text in the label, cut with "..." if it does not fit.
     *
     * @param label Label to fill.
     * @param text Full text.
     */
    static void setElidedText(QLabel* label, const QString& text);
};

#endif  // TASK_ROW_HPP
