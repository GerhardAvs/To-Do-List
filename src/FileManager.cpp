#include "FileManager.hpp"

#include "FileException.hpp"
#include "PriorityTask.hpp"
#include "TaskWithDate.hpp"
#include "ValidationException.hpp"

#include <rapidcsv.h>

#include <algorithm>
#include <cctype>
#include <ctime>
#include <exception>
#include <fstream>
#include <sstream>

namespace {

/** @brief Size of the buffer used to format "YYYY-MM-DD HH:MM:SS". */
constexpr std::size_t timestampBufferSize = 20;

/** @brief Bytes that mark a UTF-8 file, so Excel reads accents correctly. */
const char* const utf8Bom = "\xEF\xBB\xBF";

/**
 * @brief rapidcsv settings shared by export and import.
 *
 * No row or column is treated as a label (the header is handled here), cells
 * are quoted automatically when needed, rows end with \r\n, and line breaks
 * inside quoted cells are allowed.
 */
const rapidcsv::LabelParams noLabels(-1, -1);
const rapidcsv::SeparatorParams csvFormat(',', false, true, true, true);

/**
 * @brief Builds the current local date and time as text.
 *
 * @return Timestamp formatted as "YYYY-MM-DD HH:MM:SS".
 */
std::string currentTimestamp() {
    const std::time_t now = std::time(nullptr);
    const std::tm* local = std::localtime(&now);

    if (local == nullptr) {
        return "Unknown time";
    }

    char buffer[timestampBufferSize] = { 0 };
    std::strftime(buffer, timestampBufferSize, "%Y-%m-%d %H:%M:%S", local);

    return std::string(buffer);
}

/**
 * @brief Removes surrounding spaces and converts the text to lower case.
 *
 * @param text Raw text.
 * @return Clean text, ready to compare.
 */
std::string normalized(const std::string& text) {
    const auto isNotSpace = [](unsigned char c) {
        return !std::isspace(c);
    };

    std::string result = text;
    result.erase(result.begin(), std::find_if(result.begin(), result.end(), isNotSpace));
    result.erase(std::find_if(result.rbegin(), result.rend(), isNotSpace).base(), result.end());
    std::transform(result.begin(), result.end(), result.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });

    return result;
}

/**
 * @brief Converts the text of the Status column into a TaskStatus.
 *
 * @param text "Pending", "In progress", "Completed" or the Spanish names.
 * @return Matching status.
 * @throws ValidationException If the text is not a known status.
 */
TaskStatus statusFromCsv(const std::string& text) {
    const std::string value = normalized(text);

    if (value.empty() || value == "pending" || value == "pendiente" || value == "1") {
        return TaskStatus::Pending;
    }

    if (value == "in progress" || value == "en curso" || value == "en progreso" || value == "2") {
        return TaskStatus::InProgress;
    }

    if (value == "completed" || value == "completada" || value == "completado" || value == "3") {
        return TaskStatus::Completed;
    }

    throw ValidationException("status", "Invalid status: \"" + text + "\"");
}

/**
 * @brief Builds the task of one CSV row.
 *
 * @param fields Fields of the row (Type, Title, Description, Status, Created, Priority, Due date).
 * @return The new task.
 * @throws ValidationException If a value is not valid.
 */
std::unique_ptr<Task> taskFromCsvRow(const std::vector<std::string>& fields) {
    const auto column = [&fields](std::size_t index) {
        return index < fields.size() ? fields[index] : std::string();
    };

    const std::string type = normalized(column(0));
    const std::string title = column(1);
    const std::string description = column(2);
    const TaskStatus status = statusFromCsv(column(3));

    if (normalized(title).empty()) {
        throw ValidationException("title", "The title cannot be empty");
    }

    if (type == "normal" || type.empty()) {
        return std::make_unique<Task>(title, description, status);
    }

    if (type == "priority" || type == "prioridad") {
        auto task = std::make_unique<PriorityTask>(title, description, status, TaskPriority::Medium);
        task->setPriority(column(5));   // throws ValidationException for an unknown priority
        return task;
    }

    if (type == "with due date" || type == "withdate" || type == "con fecha limite" ||
        type == "con fecha límite") {
        int year = 0;
        int month = 0;
        int day = 0;
        char dash1 = 0;
        char dash2 = 0;
        std::istringstream date(normalized(column(6)));

        if (!(date >> year >> dash1 >> month >> dash2 >> day) || dash1 != '-' || dash2 != '-') {
            throw ValidationException("date", "Invalid due date: \"" + column(6) + "\" (use YYYY-MM-DD)");
        }

        return std::make_unique<TaskWithDate>(title, description, status, day, month, year);
    }

    throw ValidationException("type", "Invalid task type: \"" + column(0) + "\"");
}

}  // namespace

/**
 * @brief Creates the manager with the path of the log file.
 *
 * @param logPath Path of the log.
 */
FileManager::FileManager(const std::string& logPath)
    : logPath(logPath) {
}

/**
 * @brief Saves every task in a .csv file that Excel can open.
 *
 * Priority and due date are filled only for the types that have them.
 *
 * @param tasks Tasks to export.
 * @param filePath Path of the .csv file to create or overwrite.
 * @throws FileException If the file cannot be opened or written.
 */
void FileManager::exportToCsv(const std::vector<std::unique_ptr<Task>>& tasks, const std::string& filePath) const {
    std::ofstream file(filePath, std::ios::out | std::ios::trunc | std::ios::binary);

    if (!file.is_open()) {
        throw FileException(filePath, "Could not open the CSV file");
    }

    rapidcsv::Document document("", noLabels, csvFormat);
    document.InsertRow<std::string>(0, {"Type", "Title", "Description", "Status", "Created", "Priority", "Due date"});

    std::size_t row = 1;
    for (const auto& task : tasks) {
        std::string priority;
        std::string dueDate;

        if (const auto* priorityTask = dynamic_cast<const PriorityTask*>(task.get())) {
            priority = priorityToString(priorityTask->getPriority());
        }

        if (const auto* dateTask = dynamic_cast<const TaskWithDate*>(task.get())) {
            dueDate = dateTask->getDate();
        }

        document.InsertRow<std::string>(row++, {task->getTypeName(), task->getTitle(), task->getDescription(),
                                                statusToString(task->getStatus()), task->getCreationDate(),
                                                priority, dueDate});
    }

    // rapidcsv writes the rows (quoting the cells that need it); the BOM goes first for Excel.
    file << utf8Bom;
    document.Save(file);

    file.flush();
    if (!file) {
        throw FileException(filePath, "Could not write the CSV file");
    }
}

/**
 * @brief Reads a .csv file with the same columns that exportToCsv() writes.
 *
 * @param filePath Path of the .csv file to read.
 * @return The tasks of the file, in the same order.
 * @throws FileException If the file cannot be opened or a row is not valid.
 */
std::vector<std::unique_ptr<Task>> FileManager::importFromCsv(const std::string& filePath) const {
    std::ifstream file(filePath, std::ios::in | std::ios::binary);

    if (!file.is_open()) {
        throw FileException(filePath, "Could not open the CSV file");
    }

    // rapidcsv reads the rows, skips the UTF-8 BOM and empty lines, and removes the quotes.
    rapidcsv::Document document;
    try {
        document = rapidcsv::Document(file, noLabels, csvFormat, rapidcsv::ConverterParams(),
                                      rapidcsv::LineReaderParams(false, '#', true));
    } catch (const std::exception& error) {
        throw FileException(filePath, std::string("Could not read the CSV file (") + error.what() + ")");
    }

    std::vector<std::unique_ptr<Task>> tasks;

    for (std::size_t i = 0; i < document.GetRowCount(); ++i) {
        const std::vector<std::string> row = document.GetRow<std::string>(i);

        const bool isHeader = i == 0 && !row.empty() && normalized(row[0]) == "type";
        if (isHeader) {
            continue;
        }

        try {
            tasks.push_back(taskFromCsvRow(row));
        } catch (const ValidationException& error) {
            throw FileException(filePath, "Row " + std::to_string(i + 1) + " is not valid (" + error.what() + ")");
        }
    }

    return tasks;
}

/**
 * @brief Appends one line with date, time, action and task to the log file.
 *
 * @param action What happened to the task.
 * @param task Task the action was applied to.
 * @throws FileException If the log file cannot be opened or written.
 */
void FileManager::logAction(LogAction action, const Task& task) const {
    std::ofstream file(this->logPath, std::ios::out | std::ios::app);

    if (!file.is_open()) {
        throw FileException(this->logPath, "Could not open the log file");
    }

    file << currentTimestamp() << " | " << logActionToString(action) << " | "
         << task.getTitle() << " (" << task.getTypeName() << ")\n";

    if (!file) {
        throw FileException(this->logPath, "Could not write the log file");
    }
}

/**
 * @brief Gets the path of the log file.
 *
 * @return Log file path.
 */
const std::string& FileManager::getLogPath() const {
    return this->logPath;
}

/**
 * @brief Converts a LogAction into the word written in the log.
 *
 * @param action Action to convert.
 * @return "ADDED", "COMPLETED", "REOPENED" or "DELETED".
 */
std::string logActionToString(LogAction action) {
    switch (action) {
        case LogAction::Added:
            return "ADDED";
        case LogAction::Completed:
            return "COMPLETED";
        case LogAction::Reopened:
            return "REOPENED";
        case LogAction::Edited:
            return "EDITED";
        case LogAction::Deleted:
            return "DELETED";
    }

    return "UNKNOWN";
}
