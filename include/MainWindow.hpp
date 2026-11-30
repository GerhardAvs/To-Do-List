#ifndef MAIN_WINDOW_HPP
#define MAIN_WINDOW_HPP

#include "DatabaseManager.hpp"
#include "FileManager.hpp"
#include "TaskList.hpp"

#include <QMainWindow>

#include <string>

class QLabel;
class QListWidget;
class QPushButton;

/**
 * @brief Main screen of the application. Shows every task of every type.
 *
 * It inherits from QMainWindow. Each task is shown through its virtual
 * methods (getTypeName() and toString()), so the window never checks the
 * task type with if or switch: polymorphism picks the right text.
 *
 * Every change is saved in the SQLite database (tasks.db) and written to the
 * log (log.txt). Errors are shown in a QMessageBox and never close the app.
 */
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    /**
     * @brief Builds the window, opens the database and loads the saved tasks.
     *
     * @param parent Parent widget (normally nullptr for the main window).
     */
    explicit MainWindow(QWidget* parent = nullptr);

    /**
     * @brief Clears the list widget and fills it again from the TaskList.
     *
     * Called after every change so the screen always matches the data.
     */
    void refreshList();

private slots:
    /**
     * @brief Opens TaskDialog and stores the new task when the user presses OK.
     */
    void addTask();

    /**
     * @brief Marks the selected task as completed, or as pending if it was completed.
     */
    void toggleStatus();

    /**
     * @brief Deletes the selected task after asking for confirmation.
     */
    void deleteTask();

    /**
     * @brief Asks for a file name and exports every task to CSV.
     */
    void exportCsv();

    /**
     * @brief Enables the buttons that need a selected task only when there is one.
     */
    void updateButtons();

private:
    TaskList taskList;
    DatabaseManager database;
    FileManager files;

    QListWidget* taskListWidget = nullptr;
    QPushButton* addButton = nullptr;
    QPushButton* toggleStatusButton = nullptr;
    QPushButton* deleteButton = nullptr;
    QPushButton* exportButton = nullptr;
    QLabel* emptyLabel = nullptr;

    /**
     * @brief Creates the widgets, the layout and the signal connections.
     */
    void buildUi();

    /**
     * @brief Opens the database, creates the table and loads the saved tasks.
     *
     * If something fails it shows the error and the app keeps working in memory.
     */
    void loadFromDatabase();

    /**
     * @brief Throws DatabaseException when a database call returned false.
     *
     * @param ok Result of the database call.
     * @param operation What was being done, for the error message.
     * @throws DatabaseException If ok is false.
     */
    void requireDatabase(bool ok, const std::string& operation) const;

    /**
     * @brief Writes one line in the log; a FileException is shown, not propagated.
     *
     * @param action What happened to the task.
     * @param task Task the action was applied to.
     */
    void writeLog(LogAction action, const Task& task);

    /**
     * @brief Shows an error message box.
     *
     * @param title Title of the message box.
     * @param message Text of the error.
     */
    void showError(const QString& title, const std::string& message);

    /**
     * @brief Gets the row selected in the list.
     *
     * @return Zero-based index of the selected task, or -1 when nothing is selected.
     */
    int selectedIndex() const;
};

#endif  // MAIN_WINDOW_HPP
