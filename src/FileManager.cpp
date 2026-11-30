#include "FileManager.hpp"

#include "FileException.hpp"
#include "PriorityTask.hpp"
#include "TaskWithDate.hpp"
#include "ValidationException.hpp"

#include <algorithm>
#include <cctype>
#include <ctime>
#include <fstream>
#include <sstream>

namespace {

/** @brief Size of the buffer used to format "YYYY-MM-DD HH:MM:SS". */
constexpr std::size_t timestampBufferSize = 20;

/** @brief Bytes that mark a UTF-8 file, so Excel reads accents correctly. */
const char* const utf8Bom = "\xEF\xBB\xBF";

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
 * @brief Prepares a value to be written as one CSV field.
 *
 * Fields with commas, quotes or line breaks go between quotes and their
 * quotes are doubled, as the CSV format requires.
 *
 * @param value Raw text.
 * @return Text ready to be placed between commas.
 */
std::string csvField(const std::string& value) {
    if (value.find_first_of(",\"\n\r") == std::string::npos) {
        return value;
    }

    std::string escaped = "\"";
    for (const char character : value) {
        if (character == '"') {
            escaped += "\"\"";
        } else {
            escaped += character;
        }
    }
    escaped += '"';

    return escaped;
}

/**
 * @brief Splits the text of a CSV file into rows of fields.
 *
 * Understands quoted fields with commas, doubled quotes and line breaks,
 * and both \r\n and \n line endings. Empty lines are skipped.
 *
 * @param text Whole content of the file, without the BOM.
 * @param filePath Path of the file, for the error message.
 * @return Every row with its fields.
 * @throws FileException If a quoted field never closes.
 */
std::vector<std::vector<std::string>> parseCsv(const std::string& text, const std::string& filePath) {
    std::vector<std::vector<std::string>> rows;
    std::vector<std::string> row;
    std::string field;
    bool inQuotes = false;

    const auto endRow = [&]() {
        row.push_back(field);
        field.clear();

        const bool isEmptyLine = row.size() == 1 && row[0].empty();
        if (!isEmptyLine) {
            rows.push_back(row);
        }
        row.clear();
    };

    for (std::size_t i = 0; i < text.size(); ++i) {
        const char character = text[i];

        if (inQuotes) {
            if (character == '"' && i + 1 < text.size() && text[i + 1] == '"') {
                field += '"';
                ++i;
            } else if (character == '"') {
                inQuotes = false;
            } else {
                field += character;
            }
        } else if (character == '"') {
            inQuotes = true;
        } else if (character == ',') {
            row.push_back(field);
            field.clear();
        } else if (character == '\r') {
            // Ignored: the \n that follows ends the row.
        } else if (character == '\n') {
            endRow();
        } else {
            field += character;
        }
    }

    if (inQuotes) {
        throw FileException(filePath, "The CSV file has a quoted field that never closes");
    }

    if (!field.empty() || !row.empty()) {
        endRow();
    }

    return rows;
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

    file << utf8Bom << "Type,Title,Description,Status,Created,Priority,Due date\r\n";

    for (const auto& task : tasks) {
        std::string priority;
        std::string dueDate;

        if (const auto* priorityTask = dynamic_cast<const PriorityTask*>(task.get())) {
            priority = priorityToString(priorityTask->getPriority());
        }

        if (const auto* dateTask = dynamic_cast<const TaskWithDate*>(task.get())) {
            dueDate = dateTask->getDate();
        }

        file << csvField(task->getTypeName()) << ','
             << csvField(task->getTitle()) << ','
             << csvField(task->getDescription()) << ','
             << csvField(statusToString(task->getStatus())) << ','
             << csvField(task->getCreationDate()) << ','
             << csvField(priority) << ','
             << csvField(dueDate) << "\r\n";
    }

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

    std::ostringstream content;
    content << file.rdbuf();
    if (file.bad()) {
        throw FileException(filePath, "Could not read the CSV file");
    }

    std::string text = content.str();
    if (text.rfind(utf8Bom, 0) == 0) {
        text.erase(0, std::char_traits<char>::length(utf8Bom));
    }

    const std::vector<std::vector<std::string>> rows = parseCsv(text, filePath);
    std::vector<std::unique_ptr<Task>> tasks;

    for (std::size_t i = 0; i < rows.size(); ++i) {
        const bool isHeader = i == 0 && normalized(rows[i][0]) == "type";
        if (isHeader) {
            continue;
        }

        try {
            tasks.push_back(taskFromCsvRow(rows[i]));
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
