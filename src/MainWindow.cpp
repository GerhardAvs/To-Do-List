#include "MainWindow.hpp"

#include "DatabaseException.hpp"
#include "FileException.hpp"
#include "TaskDialog.hpp"

#include <QFileDialog>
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
        this->showError(tr("Database error"),
                        std::string(error.what()) + "\n\nThe tasks will be kept only until you close the app.");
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
        this->showError(tr("Log error"), error.what());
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
 */
void MainWindow::buildUi() {
    this->setWindowTitle(tr("C++ To Do List Manager"));
    this->resize(640, 480);

    auto* central = new QWidget(this);

    this->taskListWidget = new QListWidget(central);
    this->taskListWidget->setSelectionMode(QAbstractItemView::SingleSelection);
    this->taskListWidget->setAlternatingRowColors(true);
    this->taskListWidget->setWordWrap(true);

    this->emptyLabel = new QLabel(tr("No tasks yet. Press \"Add\" to create one."), central);
    this->emptyLabel->setAlignment(Qt::AlignCenter);

    this->addButton = new QPushButton(tr("Add"), central);
    this->editButton = new QPushButton(tr("Edit"), central);
    this->deleteButton = new QPushButton(tr("Delete"), central);
    this->exportButton = new QPushButton(tr("Export CSV"), central);

    auto* buttonRow = new QHBoxLayout();
    buttonRow->addWidget(this->addButton);
    buttonRow->addWidget(this->editButton);
    buttonRow->addWidget(this->deleteButton);
    buttonRow->addStretch();
    buttonRow->addWidget(this->exportButton);

    auto* layout = new QVBoxLayout(central);
    layout->addWidget(this->taskListWidget);
    layout->addWidget(this->emptyLabel);
    layout->addLayout(buttonRow);

    this->setCentralWidget(central);

    connect(this->addButton, &QPushButton::clicked, this, &MainWindow::addTask);
    connect(this->editButton, &QPushButton::clicked, this, &MainWindow::editTask);
    // Double-clicking a task also opens it for editing.
    connect(this->taskListWidget, &QListWidget::itemDoubleClicked, this, &MainWindow::editTask);
    connect(this->deleteButton, &QPushButton::clicked, this, &MainWindow::deleteTask);
    connect(this->exportButton, &QPushButton::clicked, this, &MainWindow::exportCsv);
    connect(this->taskListWidget, &QListWidget::currentRowChanged, this, &MainWindow::updateButtons);
}

/**
 * @brief Clears the list widget and fills it again from the TaskList.
 *
 * Each row is built only with virtual methods: getTypeName() and toString()
 * run the version of the real type (Task, PriorityTask or TaskWithDate).
 */
void MainWindow::refreshList() {
    const int previousRow = this->taskListWidget->currentRow();

    this->taskListWidget->clear();

    int number = 1;
    for (const auto& task : this->taskList.getTasks()) {
        const std::string text =
            "[" + std::to_string(number) + "] " + task->getTitle() +
            "  (" + task->getTypeName() + ")\n" + task->toString();

        this->taskListWidget->addItem(QString::fromStdString(text));
        ++number;
    }

    const int count = this->taskList.getTaskCount();
    if (count > 0) {
        this->taskListWidget->setCurrentRow(previousRow < count ? previousRow : count - 1);
    }

    this->taskListWidget->setVisible(count > 0);
    this->emptyLabel->setVisible(count == 0);
    this->statusBar()->showMessage(tr("%n task(s)", "", count));

    this->updateButtons();
}

/**
 * @brief Opens TaskDialog and stores the new task when the user presses OK.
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
            this->showError(tr("Database error"), error.what());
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
            this->showError(tr("Database error"), error.what());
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

    const auto answer = QMessageBox::question(
        this,
        tr("Delete task"),
        tr("Delete \"%1\"?").arg(QString::fromStdString(task->getTitle())));

    if (answer != QMessageBox::Yes) {
        return;
    }

    if (this->database.isOpen()) {
        try {
            this->database.deleteTask(task->getId());
        } catch (const DatabaseException& error) {
            this->showError(tr("Database error"), error.what());
            return;
        }
    }

    // Log before deleting: after deleteTask() the pointer is no longer valid.
    this->writeLog(LogAction::Deleted, *task);
    this->taskList.deleteTask(index);
    this->refreshList();
}

/**
 * @brief Asks for a file name and exports every task to CSV.
 */
void MainWindow::exportCsv() {
    const QString path = QFileDialog::getSaveFileName(
        this, tr("Export tasks"), QStringLiteral("tasks.csv"), tr("CSV files (*.csv)"));

    if (path.isEmpty()) {
        return;
    }

    try {
        this->files.exportToCsv(this->taskList.getTasks(), path.toStdString());
        this->statusBar()->showMessage(tr("Exported to %1").arg(path), 5000);
    } catch (const FileException& error) {
        this->showError(tr("Export error"), error.what());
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
