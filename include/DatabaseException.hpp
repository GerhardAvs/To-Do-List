#ifndef DATABASE_EXCEPTION_HPP
#define DATABASE_EXCEPTION_HPP

#include <stdexcept>
#include <string>

/**
 * @brief Error thrown when the database cannot be opened or a query fails.
 *
 * The window catches it and shows what() in a message box, so a database
 * problem never closes the application.
 */
class DatabaseException : public std::runtime_error {
private:
    std::string operation;

public:
    /**
     * @brief Builds the exception for a database operation that failed.
     *
     * @param operation What the program was trying to do (for example "save the task").
     * @param detail Error text given by the database driver.
     */
    DatabaseException(const std::string& operation, const std::string& detail)
        : std::runtime_error("Could not " + operation + (detail.empty() ? "." : ": " + detail)),
          operation(operation) {
    }

    /**
     * @brief Gets the operation that failed.
     *
     * @return Operation description.
     */
    const std::string& getOperation() const {
        return this->operation;
    }
};

#endif  // DATABASE_EXCEPTION_HPP
