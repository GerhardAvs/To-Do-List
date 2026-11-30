#include "TaskDialog.hpp"

#include "PriorityTask.hpp"
#include "TaskWithDate.hpp"
#include "Theme.hpp"
#include "UiText.hpp"
#include "ValidationException.hpp"

#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include <utility>

namespace {

/** @brief Values stored in the type combo box (same names as Task::getType()). */
const QString typeNormal = QStringLiteral("normal");
const QString typePriority = QStringLiteral("priority");
const QString typeDate = QStringLiteral("date");

}  // namespace

/**
 * @brief Builds an empty dialog to create a task of any type.
 *
 * @param parent Parent window.
 */
TaskDialog::TaskDialog(QWidget* parent)
    : QDialog(parent) {
    this->buildUi();
    this->setWindowTitle(tr("Nueva tarea"));
}

/**
 * @brief Overload: builds the dialog filled with an existing task.
 *
 * @param task Task to edit.
 * @param parent Parent window.
 */
TaskDialog::TaskDialog(const Task& task, QWidget* parent)
    : QDialog(parent) {
    this->buildUi();
    this->setWindowTitle(tr("Editar tarea"));

    const int typeIndex = this->typeCombo->findData(QString::fromStdString(task.getType()));
    this->typeCombo->setCurrentIndex(typeIndex < 0 ? 0 : typeIndex);
    this->typeCombo->setEnabled(false);

    this->titleEdit->setText(QString::fromStdString(task.getTitle()));
    this->descriptionEdit->setPlainText(QString::fromStdString(task.getDescription()));
    this->statusCombo->setCurrentIndex(this->statusCombo->findData(static_cast<int>(task.getStatus())));

    if (const auto* priorityTask = dynamic_cast<const PriorityTask*>(&task)) {
        this->priorityCombo->setCurrentIndex(
            this->priorityCombo->findData(static_cast<int>(priorityTask->getPriority())));
    }

    if (const auto* dateTask = dynamic_cast<const TaskWithDate*>(&task)) {
        this->dateEdit->setDate(QDate(dateTask->getYear(), dateTask->getMonth(), dateTask->getDay()));
    }
}

/**
 * @brief Creates the widgets and the layout.
 */
void TaskDialog::buildUi() {
    this->typeCombo = new QComboBox(this);
    this->typeCombo->addItem(tr("Normal"), typeNormal);
    this->typeCombo->addItem(tr("Con prioridad"), typePriority);
    this->typeCombo->addItem(tr("Con fecha límite"), typeDate);

    this->titleEdit = new QLineEdit(this);
    this->titleEdit->setPlaceholderText(tr("Nombre corto de la tarea"));

    this->descriptionEdit = new QPlainTextEdit(this);
    this->descriptionEdit->setPlaceholderText(tr("Detalles (opcional)"));
    this->descriptionEdit->setMinimumHeight(80);
    this->descriptionEdit->setMaximumHeight(110);

    this->statusCombo = new QComboBox(this);
    for (int value = 1; value <= taskStatusCount; ++value) {
        this->statusCombo->addItem(UiText::statusLabel(statusFromInt(value)), value);
    }

    this->priorityLabel = new QLabel(tr("Prioridad:"), this);
    this->priorityCombo = new QComboBox(this);
    for (int value = 1; value <= taskPriorityCount; ++value) {
        this->priorityCombo->addItem(UiText::priorityLabel(priorityFromInt(value)), value);
    }
    this->priorityCombo->setCurrentIndex(this->priorityCombo->findData(static_cast<int>(TaskPriority::Medium)));

    this->dateLabel = new QLabel(tr("Fecha límite:"), this);
    this->dateEdit = new QDateEdit(QDate::currentDate(), this);
    this->dateEdit->setCalendarPopup(true);
    this->dateEdit->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    this->dateEdit->setMinimumDate(QDate(minYear, 1, 1));
    this->dateEdit->setMaximumDate(QDate(maxYear, 12, 31));

    auto* form = new QFormLayout();
    form->setSpacing(12);
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->addRow(tr("Tipo:"), this->typeCombo);
    form->addRow(tr("Título:"), this->titleEdit);
    form->addRow(tr("Descripción:"), this->descriptionEdit);
    form->addRow(tr("Estado:"), this->statusCombo);
    form->addRow(this->priorityLabel, this->priorityCombo);
    form->addRow(this->dateLabel, this->dateEdit);

    // Own buttons (no style icons) so "Guardar" can use the accent color of the theme.
    auto* saveButton = new QPushButton(tr("Guardar"), this);
    saveButton->setObjectName(QStringLiteral("primaryButton"));
    saveButton->setDefault(true);
    auto* cancelButton = new QPushButton(tr("Cancelar"), this);

    this->buttons = new QDialogButtonBox(this);
    this->buttons->addButton(cancelButton, QDialogButtonBox::RejectRole);
    this->buttons->addButton(saveButton, QDialogButtonBox::AcceptRole);
    connect(this->buttons, &QDialogButtonBox::accepted, this, &TaskDialog::accept);
    connect(this->buttons, &QDialogButtonBox::rejected, this, &TaskDialog::reject);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 24, 24, 20);
    layout->setSpacing(20);
    layout->addLayout(form);
    layout->addWidget(this->buttons);

    // Same dark theme as the main window, also when the dialog is opened alone (demo).
    if (this->parentWidget() == nullptr) {
        this->setStyleSheet(Theme::styleSheet());
    }

    connect(this->typeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &TaskDialog::onTypeChanged);
    this->onTypeChanged(this->typeCombo->currentIndex());

    this->setMinimumWidth(440);
}

/**
 * @brief Shows only the fields that belong to the selected type.
 *
 * @param index Index selected in the type combo box.
 */
void TaskDialog::onTypeChanged(int index) {
    const QString type = this->typeCombo->itemData(index).toString();
    const bool showPriority = type == typePriority;
    const bool showDate = type == typeDate;

    this->priorityLabel->setVisible(showPriority);
    this->priorityCombo->setVisible(showPriority);
    this->dateLabel->setVisible(showDate);
    this->dateEdit->setVisible(showDate);

    this->adjustSize();
}

/**
 * @brief Builds the task from the current fields.
 *
 * @return The new task.
 * @throws ValidationException If any value is not valid.
 */
std::unique_ptr<Task> TaskDialog::buildTaskFromFields() const {
    const std::string title = this->titleEdit->text().trimmed().toStdString();
    const std::string description = this->descriptionEdit->toPlainText().trimmed().toStdString();
    const TaskStatus status = statusFromInt(this->statusCombo->currentData().toInt());
    const QString type = this->typeCombo->currentData().toString();

    if (title.empty()) {
        throw ValidationException("title", "El título no puede estar vacío.");
    }

    if (type == typePriority) {
        const TaskPriority priority = priorityFromInt(this->priorityCombo->currentData().toInt());
        return std::make_unique<PriorityTask>(title, description, status, priority);
    }

    if (type == typeDate) {
        const QDate date = this->dateEdit->date();
        // The TaskWithDate constructor throws ValidationException for an invalid date.
        return std::make_unique<TaskWithDate>(title, description, status, date.day(), date.month(), date.year());
    }

    return std::make_unique<Task>(title, description, status);
}

/**
 * @brief Validates the data; the dialog only closes when everything is valid.
 */
void TaskDialog::accept() {
    try {
        this->createdTask = this->buildTaskFromFields();
    } catch (const ValidationException& error) {
        QMessageBox::warning(this, tr("Datos inválidos"), QString::fromStdString(error.what()));
        this->titleEdit->setFocus();
        return;  // Stay open.
    }

    QDialog::accept();
}

/**
 * @brief Gives the task created when the user pressed OK.
 *
 * @return The new task, or nullptr.
 */
std::unique_ptr<Task> TaskDialog::takeTask() {
    return std::move(this->createdTask);
}

/**
 * @brief Copies the validated data into an existing task (edit mode).
 *
 * @param task Task to update.
 */
void TaskDialog::applyTo(Task& task) const {
    if (!this->createdTask) {
        return;
    }

    copyData(*this->createdTask, task);
}

/**
 * @brief Copies the editable data of a task into another one.
 *
 * @param source Task with the new values.
 * @param target Task that receives them; its id and creation date are kept.
 */
void TaskDialog::copyData(const Task& source, Task& target) {
    target.setTitle(source.getTitle());
    target.setDescription(source.getDescription());
    target.setStatus(source.getStatus());

    auto* priorityTarget = dynamic_cast<PriorityTask*>(&target);
    const auto* prioritySource = dynamic_cast<const PriorityTask*>(&source);
    if (priorityTarget != nullptr && prioritySource != nullptr) {
        priorityTarget->setPriority(prioritySource->getPriority());
    }

    auto* dateTarget = dynamic_cast<TaskWithDate*>(&target);
    const auto* dateSource = dynamic_cast<const TaskWithDate*>(&source);
    if (dateTarget != nullptr && dateSource != nullptr) {
        dateTarget->setDate(dateSource->getDay(), dateSource->getMonth(), dateSource->getYear());
    }
}
