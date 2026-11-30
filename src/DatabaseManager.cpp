#include "DatabaseManager.hpp"

#include "DatabaseException.hpp"
#include "PriorityTask.hpp"
#include "TaskWithDate.hpp"

#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>
#include <QVariant>

using namespace std;

namespace {

TaskStatus statusFromDbValue(int dbStatus) {
    switch (dbStatus) {
        case 1:
            return TaskStatus::InProgress;
        case 2:
            return TaskStatus::Completed;
        case 0:
        default:
            return TaskStatus::Pending;
    }
}

/**
 * @brief Converts a TaskStatus into the number stored in the completed column.
 *
 * Inverse of statusFromDbValue(): 0 Pending, 1 In progress, 2 Completed.
 *
 * @param status Status to convert.
 * @return Value for the completed column.
 */
int statusToDbValue(TaskStatus status) {
    switch (status) {
        case TaskStatus::InProgress:
            return 1;
        case TaskStatus::Completed:
            return 2;
        case TaskStatus::Pending:
        default:
            return 0;
    }
}

TaskPriority priorityFromDbValue(int dbPriority) {
    switch (dbPriority) {
        case static_cast<int>(TaskPriority::Low):
            return TaskPriority::Low;
        case static_cast<int>(TaskPriority::High):
            return TaskPriority::High;
        case static_cast<int>(TaskPriority::Medium):
        default:
            return TaskPriority::Medium;
    }
}

bool parseIsoDate(const QString& dateStr, int& day, int& month, int& year) {
    const QStringList parts = dateStr.split('-');
    if (parts.size() != 3) {
        return false;
    }

    bool okYear = false;
    bool okMonth = false;
    bool okDay = false;

    year = parts[0].toInt(&okYear);
    month = parts[1].toInt(&okMonth);
    day = parts[2].toInt(&okDay);

    if (!okYear || !okMonth || !okDay) {
        return false;
    }

    return isValidDate(day, month, year);
}

/**
 * @brief Throws DatabaseException with the error text of a failed query.
 *
 * @param operation What was being done (for example "save the task").
 * @param query Query that failed.
 * @throws DatabaseException Always.
 */
[[noreturn]] void throwQueryError(const string& operation, const QSqlQuery& query) {
    throw DatabaseException(operation, query.lastError().text().trimmed().toStdString());
}

/**
 * @brief Throws DatabaseException when an UPDATE or DELETE touched no row.
 *
 * @param operation What was being done.
 * @param query Query already executed.
 * @param taskId Id that was searched.
 * @throws DatabaseException If no row was affected.
 */
void requireAffectedRow(const string& operation, const QSqlQuery& query, int taskId) {
    if (query.numRowsAffected() <= 0) {
        throw DatabaseException(operation, "there is no task with id " + to_string(taskId));
    }
}

}  // namespace

DatabaseManager::DatabaseManager(const QString& dbPath, const QString& connName)
    : connectionName(connName) {
    if (QSqlDatabase::contains(connectionName)) {
        db = QSqlDatabase::database(connectionName);
    } else {
        db = QSqlDatabase::addDatabase("QSQLITE", connectionName);
    }
    db.setDatabaseName(dbPath);
}

DatabaseManager::~DatabaseManager() {
    disconnect();
}

void DatabaseManager::connect() {
    if (db.isOpen()) {
        return;
    }

    if (!db.open()) {
        throw DatabaseException("open the database " + db.databaseName().toStdString(),
                                db.lastError().text().trimmed().toStdString());
    }
}

void DatabaseManager::disconnect() {
    if (db.isOpen()) {
        db.close();
    }
}

bool DatabaseManager::isOpen() const {
    return db.isOpen();
}

/**
 * @brief Throws DatabaseException when the database is not open.
 *
 * @param operation What was going to be done.
 * @throws DatabaseException If the database is closed.
 */
void DatabaseManager::requireOpen(const string& operation) const {
    if (!db.isOpen()) {
        throw DatabaseException(operation, "the database is not open");
    }
}

void DatabaseManager::createTable() {
    connect();

    QSqlQuery query(db);
    const QString sql = R"(
        CREATE TABLE IF NOT EXISTS tasks (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            type TEXT NOT NULL,
            title TEXT NOT NULL,
            description TEXT,
            completed INTEGER DEFAULT 0,
            due_date TEXT,
            priority INTEGER
        );
    )";

    if (!query.exec(sql)) {
        throwQueryError("create the tasks table", query);
    }
}

void DatabaseManager::loadTasks(TaskList& taskList) const {
    requireOpen("load the saved tasks");

    QSqlQuery query(db);
    if (!query.exec("SELECT id, type, title, description, completed, due_date, priority FROM tasks ORDER BY id ASC")) {
        throwQueryError("load the saved tasks", query);
    }

    while (query.next()) {
        const QString type = query.value(1).toString().trimmed();
        const string title = query.value(2).toString().toStdString();
        const string description = query.value(3).toString().toStdString();
        const TaskStatus status = statusFromDbValue(query.value(4).toInt());

        if (type.compare("Priority", Qt::CaseInsensitive) == 0) {
            const TaskPriority priority = priorityFromDbValue(query.value(6).toInt());
            taskList.addTask(title, description, status, priority);
        } else if (type.compare("WithDate", Qt::CaseInsensitive) == 0 ||
                   type.compare("With due date", Qt::CaseInsensitive) == 0) {
            int day = 1;
            int month = 1;
            int year = minYear;
            const QString dueDate = query.value(5).toString().trimmed();

            if (parseIsoDate(dueDate, day, month, year)) {
                taskList.addTask(title, description, status, day, month, year);
            } else {
                taskList.addTask(title, description, status);
            }
        } else {
            taskList.addTask(title, description, status);
        }

        // Keep the row id so updateStatus() and deleteTask() can find the task later.
        taskList.getTasks().back()->setId(query.value(0).toInt());
    }

    if (query.lastError().type() != QSqlError::NoError) {
        throwQueryError("load the saved tasks", query);
    }
}

QString DatabaseManager::lastError() const {
    return db.lastError().text();
}

// =====================================================================
// Daniel: saveTask(), updateStatus() and deleteTask().
// Every query uses prepare() + bindValue(), never text concatenation.
// =====================================================================

/**
 * @brief Inserts a new task of any type and stores the new id inside it.
 *
 * The type column gets getTypeName() ("Normal", "Priority" or "With due date"),
 * the same names loadTasks() recognizes. Priority and due date are saved only
 * for the types that have them; the others store NULL. This is the database
 * layer, so checking the real type with dynamic_cast is allowed here.
 *
 * @param task Task to save; after the call task.getId() returns its row id.
 * @throws DatabaseException If the database is closed or the insert fails.
 */
void DatabaseManager::saveTask(Task& task) {
    requireOpen("save the task");

    QSqlQuery query(db);
    query.prepare(
        "INSERT INTO tasks (type, title, description, completed, due_date, priority) "
        "VALUES (:type, :title, :description, :completed, :due_date, :priority)");

    QVariant dueDate(QMetaType::fromType<QString>());   // NULL by default
    QVariant priority(QMetaType::fromType<int>());      // NULL by default

    if (const auto* dateTask = dynamic_cast<const TaskWithDate*>(&task)) {
        dueDate = QString::fromStdString(dateTask->getDate());
    }

    if (const auto* priorityTask = dynamic_cast<const PriorityTask*>(&task)) {
        priority = static_cast<int>(priorityTask->getPriority());
    }

    query.bindValue(":type", QString::fromStdString(task.getTypeName()));
    query.bindValue(":title", QString::fromStdString(task.getTitle()));
    query.bindValue(":description", QString::fromStdString(task.getDescription()));
    query.bindValue(":completed", statusToDbValue(task.getStatus()));
    query.bindValue(":due_date", dueDate);
    query.bindValue(":priority", priority);

    if (!query.exec()) {
        throwQueryError("save the task", query);
    }

    task.setId(query.lastInsertId().toInt());
}

/**
 * @brief Changes the status of a saved task.
 *
 * @param taskId Row id of the task (Task::getId()).
 * @param status New status.
 * @throws DatabaseException If the query fails or no row has that id.
 */
void DatabaseManager::updateStatus(int taskId, TaskStatus status) {
    const string operation = "update the status of the task";
    requireOpen(operation);

    QSqlQuery query(db);
    query.prepare("UPDATE tasks SET completed = :completed WHERE id = :id");
    query.bindValue(":completed", statusToDbValue(status));
    query.bindValue(":id", taskId);

    if (!query.exec()) {
        throwQueryError(operation, query);
    }
    requireAffectedRow(operation, query, taskId);
}

/**
 * @brief Overload: saves the current status of a task already in the database.
 *
 * @param task Task whose getId() and getStatus() are used.
 * @throws DatabaseException If the query fails or no row has that id.
 */
void DatabaseManager::updateStatus(const Task& task) {
    updateStatus(task.getId(), task.getStatus());
}

/**
 * @brief Saves every field of a task already in the database.
 *
 * @param task Task whose getId() points to its row.
 * @throws DatabaseException If the query fails or no row has that id.
 */
void DatabaseManager::updateTask(const Task& task) {
    const string operation = "update the task";
    requireOpen(operation);

    QSqlQuery query(db);
    query.prepare(
        "UPDATE tasks SET title = :title, description = :description, completed = :completed, "
        "due_date = :due_date, priority = :priority WHERE id = :id");

    QVariant dueDate(QMetaType::fromType<QString>());   // NULL by default
    QVariant priority(QMetaType::fromType<int>());      // NULL by default

    if (const auto* dateTask = dynamic_cast<const TaskWithDate*>(&task)) {
        dueDate = QString::fromStdString(dateTask->getDate());
    }

    if (const auto* priorityTask = dynamic_cast<const PriorityTask*>(&task)) {
        priority = static_cast<int>(priorityTask->getPriority());
    }

    query.bindValue(":title", QString::fromStdString(task.getTitle()));
    query.bindValue(":description", QString::fromStdString(task.getDescription()));
    query.bindValue(":completed", statusToDbValue(task.getStatus()));
    query.bindValue(":due_date", dueDate);
    query.bindValue(":priority", priority);
    query.bindValue(":id", task.getId());

    if (!query.exec()) {
        throwQueryError(operation, query);
    }
    requireAffectedRow(operation, query, task.getId());
}

/**
 * @brief Deletes a saved task.
 *
 * @param taskId Row id of the task (Task::getId()).
 * @throws DatabaseException If the query fails or no row has that id.
 */
void DatabaseManager::deleteTask(int taskId) {
    const string operation = "delete the task";
    requireOpen(operation);

    QSqlQuery query(db);
    query.prepare("DELETE FROM tasks WHERE id = :id");
    query.bindValue(":id", taskId);

    if (!query.exec()) {
        throwQueryError(operation, query);
    }
    requireAffectedRow(operation, query, taskId);
}
