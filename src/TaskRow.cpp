#include "TaskRow.hpp"

#include "PriorityTask.hpp"
#include "TaskWithDate.hpp"
#include "UiText.hpp"

#include <QDate>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

namespace {

/**
 * @brief Value of the "status" property used by the style sheet.
 *
 * @param status Status of the task.
 * @return "pending", "inProgress" or "completed".
 */
QString statusProperty(TaskStatus status) {
    switch (status) {
        case TaskStatus::InProgress:
            return QStringLiteral("inProgress");
        case TaskStatus::Completed:
            return QStringLiteral("completed");
        case TaskStatus::Pending:
        default:
            return QStringLiteral("pending");
    }
}

/**
 * @brief Creates a label with an objectName so the style sheet can find it.
 *
 * @param name objectName used in main.qss.
 * @param parent Parent widget.
 * @return The label.
 */
QLabel* namedLabel(const QString& name, QWidget* parent) {
    auto* label = new QLabel(parent);
    label->setObjectName(name);
    return label;
}

}  // namespace

/**
 * @brief Builds the row for a task.
 *
 * @param task Task shown in the row.
 * @param parent Parent widget.
 */
TaskRow::TaskRow(const Task& task, QWidget* parent)
    : QWidget(parent),
      fullTitle(QString::fromStdString(task.getTitle())),
      fullDescription(QString::fromStdString(task.getDescription()).simplified()) {
    this->setObjectName(QStringLiteral("taskRow"));
    this->setAttribute(Qt::WA_TransparentForMouseEvents);
    this->setToolTip(QString::fromStdString(task.getDescription()));

    const QString status = statusProperty(task.getStatus());

    this->titleLabel = namedLabel(QStringLiteral("taskTitle"), this);
    this->titleLabel->setProperty("status", status);
    this->titleLabel->setProperty("compact", this->fullDescription.isEmpty());

    this->descriptionLabel = namedLabel(QStringLiteral("taskDescription"), this);
    this->descriptionLabel->setVisible(!this->fullDescription.isEmpty());

    // The labels may shrink below their text; resizeEvent() adds the "...".
    for (QLabel* label : {this->titleLabel, this->descriptionLabel}) {
        label->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    }

    auto* textColumn = new QVBoxLayout();
    textColumn->setContentsMargins(0, 0, 0, 0);
    textColumn->setSpacing(0);
    textColumn->addWidget(this->titleLabel);
    textColumn->addWidget(this->descriptionLabel);

    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(24);
    layout->addLayout(textColumn, 1);
    layout->addWidget(this->buildPill(task), 0, Qt::AlignVCenter);

    setElidedText(this->titleLabel, this->fullTitle);
    setElidedText(this->descriptionLabel, this->fullDescription);
}

/**
 * @brief Builds the pill: [dot status | detail].
 *
 * Only the detail depends on the real type of the task, so it is the only
 * part that asks for it with dynamic_cast.
 *
 * @param task Task shown in the row.
 * @return The pill.
 */
QFrame* TaskRow::buildPill(const Task& task) {
    auto* pill = new QFrame(this);
    pill->setObjectName(QStringLiteral("statusPill"));

    QLabel* dot = namedLabel(QStringLiteral("statusDot"), pill);
    dot->setProperty("status", statusProperty(task.getStatus()));

    QLabel* statusText = namedLabel(QStringLiteral("statusText"), pill);
    statusText->setText(UiText::statusLabel(task.getStatus()));

    auto* layout = new QHBoxLayout(pill);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(dot, 0, Qt::AlignVCenter);
    layout->addWidget(statusText);

    QString detail;
    QString tone;
    const bool open = task.getStatus() != TaskStatus::Completed;

    if (const auto* priorityTask = dynamic_cast<const PriorityTask*>(&task)) {
        detail = QStringLiteral("Prioridad ") + UiText::priorityLabel(priorityTask->getPriority()).toLower();
        if (open && priorityTask->getPriority() == TaskPriority::High) {
            tone = QStringLiteral("danger");
        }
    }

    if (const auto* dateTask = dynamic_cast<const TaskWithDate*>(&task)) {
        const QDate due(dateTask->getYear(), dateTask->getMonth(), dateTask->getDay());
        const QDate today = QDate::currentDate();

        if (open && due < today) {
            detail = QStringLiteral("Venció el ") + UiText::shortDate(due);
            tone = QStringLiteral("danger");
        } else if (open && due == today) {
            detail = QStringLiteral("Vence hoy");
            tone = QStringLiteral("warning");
        } else {
            detail = QStringLiteral("Vence el ") + UiText::shortDate(due);
        }
    }

    if (!detail.isEmpty()) {
        auto* divider = new QFrame(pill);
        divider->setObjectName(QStringLiteral("pillDivider"));

        QLabel* detailText = namedLabel(QStringLiteral("detailText"), pill);
        detailText->setText(detail);
        detailText->setProperty("tone", tone);

        layout->addWidget(divider);
        layout->addWidget(detailText);
    }

    return pill;
}

/**
 * @brief Cuts the title and the description with "..." when the row gets narrower.
 *
 * @param event Resize information.
 */
void TaskRow::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    setElidedText(this->titleLabel, this->fullTitle);
    setElidedText(this->descriptionLabel, this->fullDescription);
}

/**
 * @brief Puts the text in the label, cut with "..." if it does not fit.
 *
 * @param label Label to fill.
 * @param text Full text.
 */
void TaskRow::setElidedText(QLabel* label, const QString& text) {
    const int width = label->contentsRect().width();
    label->setText(width > 0 ? label->fontMetrics().elidedText(text, Qt::ElideRight, width) : text);
}
