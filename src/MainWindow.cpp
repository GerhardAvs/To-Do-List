#include "MainWindow.hpp"

#include "DatabaseException.hpp"
#include "FileException.hpp"
#include "TaskDialog.hpp"
#include "TaskRow.hpp"
#include "UiText.hpp"

#include <QFileDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QStatusBar>
#include <QVBoxLayout>
#include <QWidget>

#include <exception>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace {

/**
 * @brief Creates a thin horizontal line used to separate the parts of the window.
 *
 * @param parent Parent widget.
 * @return The line.
 */
QFrame* makeSeparator(QWidget* parent) {
    auto* line = new QFrame(parent);
    line->setObjectName(QStringLiteral("separator"));
    line->setFixedHeight(1);
    return line;
}

}  // namespace

/**
 * @brief Builds the window, opens the database and loads the saved tasks.
 *
 * @param parent Parent widget.
 */
MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent),
      database("tasks.db"),
      files("log.txt") {
    this->buildUi();
    this->loadFromDatabase();
    this->refreshList();
}

/**
 * @brief Opens the database, creates the table and loads the saved tasks.
 */
void MainWindow::loadFromDatabase() {
    try {
        this->database.connect();
        this->database.createTable();
        this->database.loadTasks(this->taskList);
    } catch (const DatabaseException& error) {
        this->showError(tr("Error de base de datos"),
                        std::string(error.what()) + "\n\nLas tareas solo se guardarán hasta que cierres la app.");
    }
}

/**
 * @brief Writes one line in the log; a FileException is shown, not propagated.
 *
 * @param action What happened to the task.
 * @param task Task the action was applied to.
 */
void MainWindow::writeLog(LogAction action, const Task& task) {
    try {
        this->files.logAction(action, task);
    } catch (const FileException& error) {
        this->showError(tr("Error del registro"), error.what());
    }
}

/**
 * @brief Shows an error message box.
 *
 * @param title Title of the message box.
 * @param message Text of the error.
 */
void MainWindow::showError(const QString& title, const std::string& message) {
    QMessageBox::warning(this, title, QString::fromStdString(message));
}

/**
 * @brief Creates the widgets, the layout and the signal connections.
 *
 * Header: title, task counter and "Nueva tarea". Middle: the task list, one
 * TaskRow per task. Bottom: edit and delete on the left, CSV on the right.
 * The look (colors, paddings, fonts) comes from styles/main.qss, loaded by
 * AppStyle in mainGui.cpp; here each widget only gets its objectName.
 */
void MainWindow::buildUi() {
    this->setWindowTitle(tr("To-Do List"));
    this->resize(900, 640);
    this->setMinimumSize(720, 480);

    auto* central = new QWidget(this);

    // Header.
    auto* titleLabel = new QLabel(tr("To-Do List"), central);
    titleLabel->setObjectName(QStringLiteral("titleLabel"));

    this->countLabel = new QLabel(central);
    this->countLabel->setObjectName(QStringLiteral("countPill"));

    this->addButton = new QPushButton(tr("+  Nueva tarea"), central);
    this->addButton->setObjectName(QStringLiteral("primaryButton"));
    this->addButton->setCursor(Qt::PointingHandCursor);

    auto* header = new QHBoxLayout();
    header->setSpacing(14);
    header->addWidget(titleLabel);
    header->addWidget(this->countLabel, 0, Qt::AlignVCenter);
    header->addStretch();
    header->addWidget(this->addButton);

    // Task list.
    this->taskListWidget = new QListWidget(central);
    this->taskListWidget->setSelectionMode(QAbstractItemView::SingleSelection);
    this->taskListWidget->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    this->taskListWidget->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    this->taskListWidget->setMouseTracking(true);
    this->taskListWidget->viewport()->setAttribute(Qt::WA_Hover);
    this->taskListWidget->setFrameShape(QFrame::NoFrame);

    this->emptyLabel = new QLabel(tr("Aún no hay tareas.\nPresiona \"Nueva tarea\" o importa un CSV."), central);
    this->emptyLabel->setObjectName(QStringLiteral("emptyLabel"));
    this->emptyLabel->setAlignment(Qt::AlignCenter);

    // Bottom buttons.
    this->editButton = new QPushButton(tr("Editar"), central);
    this->editButton->setObjectName(QStringLiteral("secondaryButton"));
    this->deleteButton = new QPushButton(tr("Eliminar"), central);
    this->deleteButton->setObjectName(QStringLiteral("dangerButton"));
    this->importButton = new QPushButton(tr("Importar CSV"), central);
    this->exportButton = new QPushButton(tr("Exportar CSV"), central);

    for (QPushButton* button : {this->editButton, this->deleteButton, this->importButton, this->exportButton}) {
        button->setCursor(Qt::PointingHandCursor);
    }

    auto* buttonRow = new QHBoxLayout();
    buttonRow->setSpacing(12);
    buttonRow->addWidget(this->editButton);
    buttonRow->addWidget(this->deleteButton);
    buttonRow->addStretch();
    buttonRow->addWidget(this->importButton);
    buttonRow->addWidget(this->exportButton);

    auto* layout = new QVBoxLayout(central);
    layout->setContentsMargins(28, 24, 28, 16);
    layout->setSpacing(16);
    layout->addLayout(header);
    layout->addWidget(makeSeparator(central));
    layout->addWidget(this->taskListWidget, 1);
    layout->addWidget(this->emptyLabel, 1);
    layout->addWidget(makeSeparator(central));
    layout->addLayout(buttonRow);

    this->setCentralWidget(central);
    this->statusBar()->setSizeGripEnabled(false);

    connect(this->addButton, &QPushButton::clicked, this, &MainWindow::addTask);
    connect(this->editButton, &QPushButton::clicked, this, &MainWindow::editTask);
    connect(this->deleteButton, &QPushButton::clicked, this, &MainWindow::deleteTask);
    connect(this->importButton, &QPushButton::clicked, this, &MainWindow::importCsv);
    connect(this->exportButton, &QPushButton::clicked, this, &MainWindow::exportCsv);
    connect(this->taskListWidget, &QListWidget::currentRowChanged, this, &MainWindow::updateButtons);
    // Double-clicking a task also opens it for editing.
    connect(this->taskListWidget, &QListWidget::itemDoubleClicked, this, &MainWindow::editTask);
}

/**
 * @brief Clears the list widget and fills it again from the TaskList.
 *
 * Each row shows a TaskRow widget, styled by styles/main.qss.
 */
void MainWindow::refreshList() {
    const int previousRow = this->taskListWidget->currentRow();

    this->taskListWidget->clear();

    for (const auto& task : this->taskList.getTasks()) {
        auto* item = new QListWidgetItem(this->taskListWidget);
        auto* row = new TaskRow(*task);

        item->setSizeHint(row->sizeHint());
        this->taskListWidget->setItemWidget(item, row);
    }

    const int count = this->taskList.getTaskCount();
    if (count > 0) {
        this->taskListWidget->setCurrentRow(previousRow < count ? previousRow : count - 1);
    }

    this->taskListWidget->setVisible(count > 0);
    this->emptyLabel->setVisible(count == 0);
    this->countLabel->setText(UiText::taskCount(count));
    this->exportButton->setEnabled(count > 0);

    this->updateButtons();
}

/**
 * @brief Opens TaskDialog and stores the new task when the user presses Save.
 */
void MainWindow::addTask() {
    TaskDialog dialog(this);

    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    std::unique_ptr<Task> task = dialog.takeTask();
    if (!task) {
        return;
    }

    // Save first: the task only appears in the list if the database accepted it.
    if (this->database.isOpen()) {
        try {
            this->database.saveTask(*task);
        } catch (const DatabaseException& error) {
            this->showError(tr("Error de base de datos"), error.what());
            return;
        }
    }

    const Task& added = *task;
    this->taskList.addTask(std::move(task));
    this->writeLog(LogAction::Added, added);

    this->refreshList();
    this->taskListWidget->setCurrentRow(this->taskList.getTaskCount() - 1);
}

/**
 * @brief Opens TaskDialog filled with the selected task so every field can be changed.
 *
 * The task type cannot be changed. The edited copy is saved in the database
 * first, so the task in the list only changes if the database accepted it.
 */
void MainWindow::editTask() {
    Task* task = this->taskList.getTask(this->selectedIndex());

    if (task == nullptr) {
        return;
    }

    TaskDialog dialog(*task, this);

    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    std::unique_ptr<Task> edited = dialog.takeTask();
    if (!edited) {
        return;
    }

    // The copy must point to the same row so updateTask() changes this task.
    edited->setId(task->getId());

    if (this->database.isOpen()) {
        try {
            this->database.updateTask(*edited);
        } catch (const DatabaseException& error) {
            this->showError(tr("Error de base de datos"), error.what());
            return;
        }
    }

    TaskDialog::copyData(*edited, *task);
    this->writeLog(LogAction::Edited, *task);
    this->refreshList();
}

/**
 * @brief Deletes the selected task after asking for confirmation.
 */
void MainWindow::deleteTask() {
    const int index = this->selectedIndex();
    const Task* task = this->taskList.getTask(index);

    if (task == nullptr) {
        return;
    }

    QMessageBox question(QMessageBox::Question, tr("Eliminar tarea"),
                         tr("¿Eliminar \"%1\"?").arg(QString::fromStdString(task->getTitle())),
                         QMessageBox::NoButton, this);
    QPushButton* yesButton = question.addButton(tr("Eliminar"), QMessageBox::AcceptRole);
    question.addButton(tr("Cancelar"), QMessageBox::RejectRole);
    question.exec();

    if (question.clickedButton() != yesButton) {
        return;
    }

    if (this->database.isOpen()) {
        try {
            this->database.deleteTask(task->getId());
        } catch (const DatabaseException& error) {
            this->showError(tr("Error de base de datos"), error.what());
            return;
        }
    }

    // Log before deleting: after deleteTask() the pointer is no longer valid.
    this->writeLog(LogAction::Deleted, *task);
    this->taskList.deleteTask(index);
    this->refreshList();
}

/**
 * @brief Asks for a .csv file, reads its tasks and saves them in the database.
 *
 * The whole file is read first: if a row is invalid nothing is added. Then
 * each task is saved; if the database fails, the tasks saved before the error
 * stay and the rest are not added.
 */
void MainWindow::importCsv() {
    const QString path = QFileDialog::getOpenFileName(
        this, tr("Importar tareas"), QString(), tr("Archivos CSV (*.csv)"));

    if (path.isEmpty()) {
        return;
    }

    std::vector<std::unique_ptr<Task>> imported;
    try {
        imported = this->files.importFromCsv(path.toStdString());
    } catch (const FileException& error) {
        this->showError(tr("Error al importar"), error.what());
        return;
    }

    if (imported.empty()) {
        this->statusBar()->showMessage(tr("El archivo no tiene tareas."), 5000);
        return;
    }

    int added = 0;
    for (auto& task : imported) {
        if (this->database.isOpen()) {
            try {
                this->database.saveTask(*task);
            } catch (const DatabaseException& error) {
                this->showError(tr("Error de base de datos"),
                                std::string(error.what()) + "\n\nSe importaron " + std::to_string(added) + " de " +
                                    std::to_string(imported.size()) + " tareas.");
                break;
            }
        }

        const Task& saved = *task;
        this->taskList.addTask(std::move(task));
        this->writeLog(LogAction::Added, saved);
        ++added;
    }

    this->refreshList();
    if (added > 0) {
        this->taskListWidget->setCurrentRow(this->taskList.getTaskCount() - 1);
        this->statusBar()->showMessage(tr("Se importaron %1 de %2").arg(UiText::taskCount(added)).arg(path), 5000);
    }
}

/**
 * @brief Asks for a file name and exports every task to CSV.
 */
void MainWindow::exportCsv() {
    const QString path = QFileDialog::getSaveFileName(
        this, tr("Exportar tareas"), QStringLiteral("tasks.csv"), tr("Archivos CSV (*.csv)"));

    if (path.isEmpty()) {
        return;
    }

    try {
        this->files.exportToCsv(this->taskList.getTasks(), path.toStdString());
        this->statusBar()->showMessage(tr("Exportado a %1").arg(path), 5000);
    } catch (const FileException& error) {
        this->showError(tr("Error al exportar"), error.what());
    }
}

/**
 * @brief Enables the buttons that need a selected task only when there is one.
 */
void MainWindow::updateButtons() {
    const bool hasSelection = this->selectedIndex() >= 0;

    this->editButton->setEnabled(hasSelection);
    this->deleteButton->setEnabled(hasSelection);
}

/**
 * @brief Gets the row selected in the list.
 *
 * @return Zero-based index of the selected task, or -1 when nothing is selected.
 */
int MainWindow::selectedIndex() const {
    const int row = this->taskListWidget->currentRow();

    return row < this->taskList.getTaskCount() ? row : -1;
}
