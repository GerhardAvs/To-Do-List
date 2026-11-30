#include "TaskItemDelegate.hpp"

#include "PriorityTask.hpp"
#include "TaskWithDate.hpp"
#include "Theme.hpp"
#include "UiText.hpp"

#include <QListWidgetItem>
#include <QPainter>
#include <QPainterPath>

namespace {

/** @brief Space between the border of the row and its content. */
constexpr int rowPadding = 16;
/** @brief Space between the title and the description. */
constexpr int lineGap = 4;
/** @brief Height of the status pill. */
constexpr int pillHeight = 34;
/** @brief Diameter of the colored dot of the pill. */
constexpr int dotSize = 10;
/** @brief Horizontal padding inside each part of the pill. */
constexpr int pillPadding = 16;
/** @brief Width of the accent bar of the selected row. */
constexpr int accentBarWidth = 4;
/** @brief Corner radius of the selected and hovered row. */
constexpr qreal rowRadius = 10.0;

/**
 * @brief Font of the task title: bigger and bold.
 *
 * @param base Font of the list.
 * @return Title font.
 */
QFont titleFont(const QFont& base) {
    QFont font = base;
    font.setPointSizeF(base.pointSizeF() * 1.3);
    font.setBold(true);
    return font;
}

/**
 * @brief Font of the status text inside the pill.
 *
 * @param base Font of the list.
 * @return Semi-bold font.
 */
QFont statusFont(const QFont& base) {
    QFont font = base;
    font.setWeight(QFont::DemiBold);
    return font;
}

}  // namespace

/**
 * @brief Stores in the item everything paint() needs to draw the task.
 *
 * Only the extra part of the pill depends on the real type, so it is the only
 * place that asks for it with dynamic_cast.
 *
 * @param item Row of the list.
 * @param task Task shown in that row.
 */
void TaskItemDelegate::fill(QListWidgetItem* item, const Task& task) {
    item->setData(TitleRole, QString::fromStdString(task.getTitle()));
    item->setData(DescriptionRole, QString::fromStdString(task.getDescription()));
    item->setData(StatusRole, static_cast<int>(task.getStatus()));
    item->setToolTip(QString::fromStdString(task.getDescription()));

    QString detail;
    QColor detailColor = Theme::mutedText;

    if (const auto* priorityTask = dynamic_cast<const PriorityTask*>(&task)) {
        detail = QStringLiteral("Prioridad ") + UiText::priorityLabel(priorityTask->getPriority()).toLower();
        if (priorityTask->getPriority() == TaskPriority::High && task.getStatus() != TaskStatus::Completed) {
            detailColor = Theme::danger;
        }
    }

    if (const auto* dateTask = dynamic_cast<const TaskWithDate*>(&task)) {
        const QDate due(dateTask->getYear(), dateTask->getMonth(), dateTask->getDay());
        const QDate today = QDate::currentDate();
        const bool open = task.getStatus() != TaskStatus::Completed;

        if (open && due < today) {
            detail = QStringLiteral("Venció el ") + UiText::shortDate(due);
            detailColor = Theme::danger;
        } else if (open && due == today) {
            detail = QStringLiteral("Vence hoy");
            detailColor = Theme::pending;
        } else {
            detail = QStringLiteral("Vence el ") + UiText::shortDate(due);
        }
    }

    item->setData(DetailRole, detail);
    item->setData(DetailColorRole, detailColor);
}

/**
 * @brief Gives every row the height of a title line plus a description line.
 *
 * @param option Style options of the list.
 * @param index Row being measured.
 * @return Size of the row.
 */
QSize TaskItemDelegate::sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const {
    const QFontMetrics titleMetrics(titleFont(option.font));
    const QFontMetrics descriptionMetrics(option.font);

    int height = rowPadding + titleMetrics.height() + rowPadding;
    if (!index.data(DescriptionRole).toString().isEmpty()) {
        height += lineGap + descriptionMetrics.height();
    }

    return QSize(option.rect.width(), qMax(height, pillHeight + 2 * rowPadding));
}

/**
 * @brief Draws the row: background, separator, pill, title and description.
 *
 * @param painter Painter of the list.
 * @param option Style options (rectangle, selected, hovered).
 * @param index Row being drawn.
 */
void TaskItemDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const {
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);

    const QRect rect = option.rect;
    const bool selected = option.state.testFlag(QStyle::State_Selected);
    const bool hovered = option.state.testFlag(QStyle::State_MouseOver);

    // Separator line under every row.
    painter->setPen(QPen(Theme::border, 1));
    painter->drawLine(rect.left() + 8, rect.bottom(), rect.right() - 8, rect.bottom());

    // Background of the selected or hovered row, with the accent bar on the left.
    if (selected || hovered) {
        const QRectF card = QRectF(rect).adjusted(0, 2, 0, -2);
        QPainterPath path;
        path.addRoundedRect(card, rowRadius, rowRadius);

        painter->setPen(Qt::NoPen);
        painter->fillPath(path, selected ? Theme::selectedRow : Theme::hoverRow);

        if (selected) {
            painter->setClipPath(path);
            painter->fillRect(QRectF(card.left(), card.top(), accentBarWidth, card.height()), Theme::accent);
            painter->setClipping(false);
        }
    }

    // Pill on the right: [dot status | detail].
    const auto status = static_cast<TaskStatus>(index.data(StatusRole).toInt());
    const QString statusText = UiText::statusLabel(status);
    const QString detail = index.data(DetailRole).toString();

    const QFont pillStatusFont = statusFont(option.font);
    const QFontMetrics statusMetrics(pillStatusFont);
    const QFontMetrics detailMetrics(option.font);

    const int statusWidth = pillPadding + dotSize + 10 + statusMetrics.horizontalAdvance(statusText) + pillPadding;
    const int detailWidth = detail.isEmpty() ? 0 : pillPadding + detailMetrics.horizontalAdvance(detail) + pillPadding;
    const QRectF pill(rect.right() - rowPadding - statusWidth - detailWidth,
                      rect.center().y() - pillHeight / 2.0 + 0.5,
                      statusWidth + detailWidth, pillHeight);

    painter->setPen(QPen(Theme::pillBorder, 1));
    painter->setBrush(Qt::NoBrush);
    painter->drawRoundedRect(pill, pillHeight / 2.0, pillHeight / 2.0);

    painter->setPen(Qt::NoPen);
    painter->setBrush(Theme::statusColor(status));
    painter->drawEllipse(QRectF(pill.left() + pillPadding, pill.center().y() - dotSize / 2.0, dotSize, dotSize));

    painter->setFont(pillStatusFont);
    painter->setPen(Theme::text);
    painter->drawText(QRectF(pill.left() + pillPadding + dotSize + 10, pill.top(),
                             statusMetrics.horizontalAdvance(statusText) + 2, pill.height()),
                      Qt::AlignVCenter | Qt::AlignLeft, statusText);

    if (!detail.isEmpty()) {
        const qreal dividerX = pill.left() + statusWidth;
        painter->setPen(QPen(Theme::pillBorder, 1));
        painter->drawLine(QPointF(dividerX, pill.top()), QPointF(dividerX, pill.bottom()));

        painter->setFont(option.font);
        painter->setPen(index.data(DetailColorRole).value<QColor>());
        painter->drawText(QRectF(dividerX, pill.top(), detailWidth, pill.height()), Qt::AlignCenter, detail);
    }

    // Title and description on the left, cut with "..." if they reach the pill.
    const int textLeft = rect.left() + rowPadding + (selected ? accentBarWidth + 4 : 4);
    const int textWidth = qMax(0, static_cast<int>(pill.left()) - 24 - textLeft);
    const QString description = index.data(DescriptionRole).toString().simplified();

    const QFont taskTitleFont = titleFont(option.font);
    const QFontMetrics titleMetrics(taskTitleFont);
    const QFontMetrics descriptionMetrics(option.font);

    int blockHeight = titleMetrics.height();
    if (!description.isEmpty()) {
        blockHeight += lineGap + descriptionMetrics.height();
    }
    int y = rect.top() + (rect.height() - blockHeight) / 2;

    const bool done = status == TaskStatus::Completed;

    painter->setFont(taskTitleFont);
    painter->setPen(done ? Theme::mutedText : Theme::text);
    painter->drawText(QRect(textLeft, y, textWidth, titleMetrics.height()), Qt::AlignLeft | Qt::AlignVCenter,
                      titleMetrics.elidedText(index.data(TitleRole).toString(), Qt::ElideRight, textWidth));

    if (!description.isEmpty()) {
        y += titleMetrics.height() + lineGap;
        painter->setFont(option.font);
        painter->setPen(Theme::mutedText);
        painter->drawText(QRect(textLeft, y, textWidth, descriptionMetrics.height()), Qt::AlignLeft | Qt::AlignVCenter,
                          descriptionMetrics.elidedText(description, Qt::ElideRight, textWidth));
    }

    painter->restore();
}
