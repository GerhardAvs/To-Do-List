#ifndef VALIDATION_EXCEPTION_HPP
#define VALIDATION_EXCEPTION_HPP

#include <stdexcept>
#include <string>

/**
 * @brief Error thrown when a value given by the user is not valid.
 *
 * Used for an empty title, an unknown priority or a date that does not exist.
 * The dialog catches it and shows what() in a message box, so invalid data
 * never closes the application.
 */
class ValidationException : public std::runtime_error {
private:
    std::string field;

public:
    /**
     * @brief Builds the exception for a field with an invalid value.
     *
     * @param field Name of the field that failed (for example "title").
     * @param message Text shown to the user.
     */
    ValidationException(const std::string& field, const std::string& message)
        : std::runtime_error(message),
          field(field) {
    }

    /**
     * @brief Gets the name of the field that failed.
     *
     * @return Field name.
     */
    const std::string& getField() const {
        return this->field;
    }
};

#endif  // VALIDATION_EXCEPTION_HPP
