#ifndef TASK_ITEM_DELEGATE_HPP
#define TASK_ITEM_DELEGATE_HPP

#include "Task.hpp"

#include <QStyledItemDelegate>

class QListWidgetItem;

/**
 * @brief Draws one task of the list: title, description and a status pill.
 *
 * It inherits from QStyledItemDelegate and overrides the virtual paint() and
 * sizeHint(). The pill shows a colored dot with the status and, when the task
 * has one, a second part with its priority or its due date.
 *
 * The data of each row is stored in the item with fill(), using the roles below.
 */
class TaskItemDelegate : public QStyledItemDelegate {
public:
    /** @brief Item data roles read by paint(). */
    enum Role {
        TitleRole = Qt::UserRole + 1,
        DescriptionRole,
        StatusRole,
        DetailRole,
        DetailColorRole
    };

    using QStyledItemDelegate::QStyledItemDelegate;

    /**
     * @brief Stores in the item everything paint() needs to draw the task.
     *
     * @param item Row of the list.
     * @param task Task shown in that row.
     */
    static void fill(QListWidgetItem* item, const Task& task);

    void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override;
    QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override;
};

#endif  // TASK_ITEM_DELEGATE_HPP
