#ifndef THEME_HPP
#define THEME_HPP

#include "Task.hpp"

#include <QColor>
#include <QString>

/**
 * @brief Colors and style sheet of the dark theme used by the Qt windows.
 *
 * Kept in one place so the main window, the dialog and the task rows look
 * the same and a color only has to be changed once.
 */
namespace Theme {

inline const QColor background{0x1b, 0x1a, 0x19};
inline const QColor text{0xf2, 0xf1, 0xef};
inline const QColor mutedText{0xa8, 0xa4, 0x9f};
inline const QColor border{0x33, 0x31, 0x2f};
inline const QColor pillBorder{0x48, 0x46, 0x43};
inline const QColor hoverRow{0x23, 0x22, 0x21};
inline const QColor selectedRow{0x2b, 0x2b, 0x31};
inline const QColor accent{0x8f, 0x97, 0xff};
inline const QColor pending{0xf5, 0xb9, 0x42};
inline const QColor inProgress{0x7f, 0x89, 0xff};
inline const QColor completed{0x4c, 0xc4, 0x6a};
inline const QColor danger{0xff, 0x7b, 0x72};

/**
 * @brief Color of the dot shown next to a status.
 *
 * @param status Status of the task.
 * @return Yellow for pending, blue for in progress, green for completed.
 */
inline QColor statusColor(TaskStatus status) {
    switch (status) {
        case TaskStatus::InProgress:
            return inProgress;
        case TaskStatus::Completed:
            return completed;
        case TaskStatus::Pending:
        default:
            return pending;
    }
}

/**
 * @brief Style sheet applied to the main window; dialogs and message boxes inherit it.
 *
 * @return Qt style sheet text.
 */
inline QString styleSheet() {
    return QStringLiteral(R"(
        QMainWindow, QDialog, QMessageBox { background: #1b1a19; }
        QWidget { color: #f2f1ef; font-size: 10.5pt; }

        QLabel#titleLabel { font-size: 24pt; font-weight: 700; }
        QLabel#countPill {
            color: #d4d1cd; background: #232221;
            border: 1px solid #3d3b39; border-radius: 12px; padding: 0px 12px;
        }
        QLabel#emptyLabel { color: #a8a49f; font-size: 11pt; }
        QFrame#separator { background: #33312f; border: none; }

        QPushButton {
            background: transparent; color: #f2f1ef;
            border: 1px solid #4a4845; border-radius: 10px; padding: 8px 18px;
        }
        QPushButton:hover { background: #2a2928; }
        QPushButton:pressed { background: #33312f; }
        QPushButton:disabled { color: #6f6b67; border-color: #33312f; background: transparent; }

        QPushButton#primaryButton {
            background: #8f97ff; color: #15152e; border: none; font-weight: 600; padding: 9px 20px;
        }
        QPushButton#primaryButton:hover { background: #a4abff; }
        QPushButton#primaryButton:pressed { background: #7c85f5; }

        QPushButton#secondaryButton { background: #3a3a42; border: 1px solid #3a3a42; }
        QPushButton#secondaryButton:hover { background: #45454f; }
        QPushButton#secondaryButton:disabled { background: #26252a; border-color: #26252a; color: #6f6b67; }

        QPushButton#dangerButton:hover { color: #ff7b72; border-color: #ff7b72; background: transparent; }

        QListWidget { background: transparent; border: none; outline: 0; }

        QLineEdit, QPlainTextEdit, QComboBox, QDateEdit {
            background: #252423; color: #f2f1ef;
            border: 1px solid #3d3b39; border-radius: 8px; padding: 6px 8px; min-height: 22px;
            selection-background-color: #8f97ff; selection-color: #15152e;
        }
        QLineEdit:focus, QPlainTextEdit:focus, QComboBox:focus, QDateEdit:focus { border-color: #8f97ff; }
        QComboBox:disabled { color: #8a8681; background: #201f1e; }
        QComboBox::drop-down, QDateEdit::drop-down { border: none; width: 24px; }
        QComboBox QAbstractItemView {
            background: #252423; border: 1px solid #3d3b39; outline: 0;
            selection-background-color: #3a3a42; selection-color: #f2f1ef;
        }

        QCalendarWidget QWidget#qt_calendar_navigationbar { background: #2a2928; }
        QCalendarWidget QToolButton { color: #f2f1ef; background: transparent; padding: 4px; }
        QCalendarWidget QAbstractItemView {
            background: #252423; color: #f2f1ef; outline: 0;
            selection-background-color: #8f97ff; selection-color: #15152e;
        }

        QScrollBar:vertical { background: transparent; width: 10px; margin: 2px; }
        QScrollBar::handle:vertical { background: #3d3b39; border-radius: 4px; min-height: 30px; }
        QScrollBar::handle:vertical:hover { background: #4d4b48; }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
        QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: transparent; }

        QStatusBar { color: #a8a49f; }
        QStatusBar::item { border: none; }
        QToolTip { background: #2a2928; color: #f2f1ef; border: 1px solid #3d3b39; }
    )");
}

}  // namespace Theme

#endif  // THEME_HPP
