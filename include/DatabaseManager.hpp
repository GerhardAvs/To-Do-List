#ifndef DATABASE_MANAGER_HPP
#define DATABASE_MANAGER_HPP

#include "DatabaseException.hpp"
#include "Task.hpp"
#include "TaskList.hpp"

#include <QSqlDatabase>
#include <QString>

#include <string>

/**
 * @brief Saves and loads the tasks in a SQLite database (tasks.db).
 *
 * Every operation that can fail throws DatabaseException with the error
 * given by the driver, so the caller decides how to show it.
 */
class DatabaseManager {
private:
    QSqlDatabase db;
    QString connectionName;

    void requireOpen(const std::string& operation) const;

public:
    explicit DatabaseManager(const QString& dbPath = "tasks.db",
                             const QString& connName = "ToDoConnection");
    ~DatabaseManager();

    /**
     * @brief Opens the database file.
     *
     * @throws DatabaseException If the file cannot be opened.
     */
    void connect();
    void disconnect();
    bool isOpen() const;

    /**
     * @brief Creates the tasks table if it does not exist yet.
     *
     * @throws DatabaseException If the database is closed or the query fails.
     */
    void createTable();

    /**
     * @brief Adds every saved task to the list.
     *
     * @param taskList List that receives the tasks.
     * @throws DatabaseException If the database is closed or the query fails.
     */
    void loadTasks(TaskList& taskList) const;

    /**
     * @brief Inserts a new task of any type and stores the new id inside it (Daniel).
     *
     * @param task Task to save; after the call task.getId() returns its row id.
     * @throws DatabaseException If the database is closed or the insert fails.
     */
    void saveTask(Task& task);

    /**
     * @brief Changes the status of a saved task (Daniel).
     *
     * @param taskId Row id of the task (Task::getId()).
     * @param status New status.
     * @throws DatabaseException If the query fails or no row has that id.
     */
    void updateStatus(int taskId, TaskStatus status);

    /**
     * @brief Overload: saves the current status of a task already in the database (Daniel).
     *
     * @param task Task whose getId() and getStatus() are used.
     * @throws DatabaseException If the query fails or no row has that id.
     */
    void updateStatus(const Task& task);

    /**
     * @brief Saves every field of a task already in the database.
     *
     * Updates title, description, status, priority and due date, so an
     * edited task looks the same after reopening the application.
     *
     * @param task Task whose getId() points to its row.
     * @throws DatabaseException If the query fails or no row has that id.
     */
    void updateTask(const Task& task);

    /**
     * @brief Deletes a saved task (Daniel).
     *
     * @param taskId Row id of the task (Task::getId()).
     * @throws DatabaseException If the query fails or no row has that id.
     */
    void deleteTask(int taskId);

    QString lastError() const;
};

#endif  // DATABASE_MANAGER_HPP
