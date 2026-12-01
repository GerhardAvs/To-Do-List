# 📝 C++ To-Do List

Application developed in **C++** to manage a task list using object-oriented programming. It has a **console** version and a **Qt 6 desktop** version that share the same model classes.

This project is developed throughout the semester in **3 phases**, progressively incorporating concepts such as OOP, inheritance, polymorphism, data persistence, file handling, databases, and exception handling.

---

## 🚀 Overview

The project consists of building a **To-Do List application** that allows users to manage their activities through a console interface and, since Phase 3, through a Qt window.

### Project Phases

| Phase       | Content                                    | Status         | Limit date (2026) | Score |
| ----------- | ------------------------------------------ | -------------- | ----------------- | ----- |
| **Phase 1** | OOP fundamentals and in-memory CRUD        | 🟢 Done        | Sep 18th          | 94%   |
| **Phase 2** | Inheritance, polymorphism, and overloading | 🟢 Done        | Oct 22nd          | 96%   |
| **Phase 3** | Database, file handling, and exceptions    | 🟢 Done        | Nov 26th          | —     |

---

# 📌 Phase 1 — Fundamentals

The first version of the application manages tasks stored **in memory**, using classes and objects.

## Features

* ➕ Add a task.
* 📋 List all tasks.
* 🔄 Update a task (title, description, and status).
* 🗑️ Delete a task.
* ✅ Validate user input.
* 💻 Interact through a console menu.

---

# 📌 Phase 2 — Inheritance and Polymorphism

In the second phase, the application supports **different types of tasks** that share a common base class.

## Features

* 🏷️ Choose the task type when creating it: **Normal**, **With priority**, or **With due date**.
* ⚡ Priority tasks have a level: **Low**, **Medium**, or **High**.
* 📅 Tasks with a due date store a validated date (`YYYY-MM-DD`).
* ✏️ When updating a task, the program asks for the extra fields that belong to its type.
* 🖨️ Each task type prints its own details through polymorphism.

---

# 📌 Phase 3 — Qt, Database, Files, and Exceptions

In the third phase, the model is separated from the console and new classes add a graphical interface, a database, and file handling.

## Features

* 🪟 Qt desktop window (`MainWindow`) with a dark theme: each task is a row with its title, description and a pill with the status and the priority or due date. It lets you add, edit, delete, import and export tasks.
* 📝 Dialog to create or edit a task (`TaskDialog`), showing the priority or due date field only for the type that has it.
* 🗄️ SQLite database (`DatabaseManager`): creates the `tasks` table, loads every task with its type, and saves, updates the status of, and deletes tasks.
* 📄 CSV export that Excel can open (`FileManager::exportToCsv()`) and CSV import into the database (`FileManager::importFromCsv()`).
* 🧾 Action log in `log.txt` with date, time, action, and task (`FileManager::logAction()`).
* ⚠️ `FileException` and `DatabaseException` when a file or the database fails. The window shows the error in a `QMessageBox` and keeps running.

## Persistence

Both programs use the same `tasks.db`:

* When the app opens, it loads every saved task with its type, status, priority, and due date.
* Adding, changing the status of, and deleting a task updates the database at once, so closing and reopening the app keeps every change.
* The console also saves the edited title, description, priority, and due date (`DatabaseManager::updateTask()`).

---

# 🏗️ Project Design

### Class Hierarchy

```text
            Task
             ▲
     ┌───────┴────────┐
PriorityTask     TaskWithDate
```

### `Task` (base class)

Represents an individual task.

Its main attributes are private in order to apply **encapsulation**:

* Title.
* Description.
* Status.
* Creation date (generated automatically, format `YYYY-MM-DD HH:MM`).

It declares the virtual methods `getTypeName()`, `getType()` and `toString()`, which the derived classes override, and a virtual destructor for correct polymorphic cleanup.

The model never prints: `toString()` returns the text and each interface (console or Qt window) decides where to show it. Since Phase 3 each task also stores its database `id` (`-1` while it is not saved).

### `PriorityTask` (derived from `Task`)

Adds a **priority level** (`Low`, `Medium`, `High`).

The priority can be set with the enum value or with text (`"low"`, `"medium"`, `"high"`, or in Spanish `"baja"`, `"media"`, `"alta"`). Invalid text throws `ValidationException` and leaves the priority unchanged.

### `TaskWithDate` (derived from `Task`)

Adds a **target due date** (day, month, and year). The date is validated, including the number of days in each month and leap years. Accepted years go from **2024 to 2100**.

### `TaskList`

Manages the collection of tasks using `std::vector<std::unique_ptr<Task>>`, so it can store any task type in the same list.

Its responsibilities include:

* Adding tasks (one `addTask()` overload for each task type).
* Updating title, description, status, priority, and date.
* Deleting tasks.
* Checking the type of a stored task.
* Storing an already built task (`addTask(std::unique_ptr<Task>)`), used by the Qt window.

### `Menu`

Console interface of the application. It handles every prompt and every print. Each option is registered with a label and the action it runs.

### `InputValidator`

Helper class that reads console input and never returns invalid data (numbers out of range, empty text, letters instead of numbers, etc.). If the input is closed (`Ctrl+D` / `Ctrl+Z`), it throws `InputClosedError` so the program exits cleanly.

### `MainWindow` (derived from `QMainWindow`)

Main screen of the Qt version (in Spanish). Each row is a `TaskRow` widget (labels and frames with an `objectName`): title, description, and a pill with a colored dot for the status plus the priority or the due date. Overdue dates are shown in red. Buttons: **Nueva tarea**, **Editar** (opens the selected task in `TaskDialog`; double-clicking a task does the same), **Eliminar** (asks for confirmation), **Importar CSV** and **Exportar CSV**. Colors, fonts, sizes and paddings live in **`styles/main.qss`** (Qt Style Sheet, similar to CSS). `AppStyle` loads it when the app starts and applies it again every time the file is saved, so the look can be changed without recompiling. The Spanish labels are in `UiText.hpp`.

Each action is saved in the database first; the list changes only if the database accepted it. Then the action is written to `log.txt`. If the database cannot be opened when the app starts, the window shows the error and keeps working with the tasks in memory.

### `TaskDialog` (derived from `QDialog`)

Form to create or edit a task. It overrides `accept()` to validate the data: if the title is empty or the date is invalid, it shows a warning and stays open. `takeTask()` returns the new task and `applyTo()` copies the changes to an existing one.

### `DatabaseManager`

Uses **QtSql** with **SQLite** (`tasks.db`). Every query uses `prepare()` + `bindValue()`, never text concatenation.

* `connect()` / `createTable()`: opens the database and creates the `tasks` table.
* `loadTasks()`: rebuilds each task with its real type, status, priority, due date, and id.
* `saveTask()`, `updateStatus()`, `updateTask()`, `deleteTask()`: insert, change the status or every field of, and delete a task by its id.

### `FileManager` and `FileException`

`FileManager` uses `std::ofstream`, so it has no Qt dependency.

* `exportToCsv()`: writes every task to a `.csv` file with a UTF-8 BOM. The rows are written with **rapidcsv**, which quotes the fields that need it.
* `importFromCsv()`: reads a `.csv` with the same columns using **rapidcsv** (header and BOM optional, English or Spanish names). If any row is invalid it throws `FileException` and nothing is imported.
* `logAction()`: appends a line like `2026-11-25 20:31:07 | ADDED | Buy bread (Normal)` to `log.txt`.

Both throw `FileException` (derived from `std::runtime_error`) with the path of the file that failed.

### `DatabaseException`

Derived from `std::runtime_error`. `DatabaseManager` throws it when the connection or a query fails, with the operation and the SQLite error; `MainWindow` catches it to show the message in a `QMessageBox`.

### `ValidationException`

Derived from `std::runtime_error`. Thrown by `PriorityTask`, `TaskWithDate` and `TaskDialog` when a value is not valid (empty title, unknown priority, date that does not exist).

---

# 📂 Project Structure

```text
To-Do-List/
│
├── README.md
├── LICENSE
├── .gitignore
├── CMakeLists.txt
│
├── docs/
│   ├── documentation/
│   │   └── Bitacora-POO-To-Do-List-Final.pdf
│   └── rol-structure/
│       ├── Bitacora-POO-To-Do-List-Actualizada.pdf
│       ├── Trello.png
│       └── kanban.md
│
├── include/
│   ├── AppStyle.hpp
│   ├── DatabaseException.hpp
│   ├── DatabaseManager.hpp
│   ├── FileException.hpp
│   ├── FileManager.hpp
│   ├── InputValidator.hpp
│   ├── MainWindow.hpp
│   ├── Menu.hpp
│   ├── PriorityTask.hpp
│   ├── Task.hpp
│   ├── TaskDialog.hpp
│   ├── TaskList.hpp
│   ├── TaskRow.hpp
│   ├── TaskWithDate.hpp
│   ├── UiText.hpp
│   └── ValidationException.hpp
│
├── src/
│   ├── AppStyle.cpp
│   ├── DatabaseManager.cpp
│   ├── FileManager.cpp
│   ├── InputValidator.cpp
│   ├── MainWindow.cpp
│   ├── Menu.cpp
│   ├── PriorityTask.cpp
│   ├── Task.cpp
│   ├── TaskDialog.cpp
│   ├── TaskList.cpp
│   ├── TaskRow.cpp
│   ├── TaskWithDate.cpp
│   ├── main.cpp          (console program)
│   └── mainGui.cpp       (Qt program)
│
├── styles/
│   └── main.qss          (look of the Qt windows, loaded at runtime)
│
├── third_party/
│   └── rapidcsv/         (CSV library, header-only)
│
└── tests/
    ├── DatabaseManagerTest.cpp
    ├── FileManagerTest.cpp
    ├── PriorityTaskTest.cpp
    └── TaskDialogDemo.cpp
```

### Folder Description

| Folder/File           | Description                                          |
| --------------------- | ---------------------------------------------------- |
| `include/`            | Header files (`.hpp`) with class declarations.       |
| `src/`                | Source files (`.cpp`) with the implementations.      |
| `tests/`              | Test programs.                                       |
| `docs/documentation/` | Final project log (bitácora).                        |
| `docs/rol-structure/` | Team organization, Kanban log, and Trello board.     |
| `build/`              | Compiled files (created locally, ignored by Git).    |

---

# 🛠️ Technologies

* **C++17**
* **g++**
* **CMake** (3.16 or newer)
* **Qt 6** (Widgets and Sql)
* **SQLite** (through the Qt `QSQLITE` driver)
* **rapidcsv** (header-only CSV library, BSD-3, in `third_party/rapidcsv/`) for reading and writing CSV files
* **Git**
* **GitHub**
* **Trello (Kanban)**

---

# ▶️ Compilation and Execution

### Requirements

* A C++17 compiler, CMake, and Qt 6 with the **Widgets** and **Sql** modules.
* Arch / CachyOS: `sudo pacman -S cmake qt6-base`
* Ubuntu / Debian: `sudo apt install cmake qt6-base-dev libqt6sql6-sqlite`
* Windows: install Qt 6 with the Qt Online Installer and open the project folder in Qt Creator.

### Build

From the project root (the `build` folder is ignored by Git):

```bash
cmake -S . -B build
cmake --build build
```

This creates the following programs inside `build/`:

| Program            | Description                                           |
| ------------------ | ----------------------------------------------------- |
| `todo-gui`         | Qt desktop version (main window).                     |
| `todo-console`     | Console version; uses the same `tasks.db`.            |
| `task-dialog-demo` | Opens only `TaskDialog`, to try it by itself.         |
| `priority-test`    | Tests of `PriorityTask`.                              |
| `file-test`        | Tests of `FileManager` and `FileException`.           |
| `database-test`    | Tests of `DatabaseManager`.                           |

### Run

```bash
./build/todo-gui
./build/todo-console
```

> The console menu uses box-drawing characters, so a terminal with UTF-8 support is recommended. `tasks.db` and `log.txt` are created in the folder where the program runs.

---

# 🎮 Usage

### Qt window (`todo-gui`)

* **Nueva tarea** opens `TaskDialog`: choose the type (Normal, Con prioridad, Con fecha límite), write the title and description, choose the status, and press **Guardar**.
* **Editar** opens the selected task (or double-click it) to change its title, description, status, priority or due date. The type cannot be changed.
* **Eliminar** removes the selected task after asking for confirmation.
* **Importar CSV** reads a `.csv` (for example one made with **Exportar CSV**) and saves its tasks in the database.
* **Exportar CSV** asks for a file name and saves every task in a `.csv` file.
* Close the window and open it again: the tasks are still there.

### Console (`todo-console`)

When the program starts, the following menu is displayed:

```text
╔══════════════════════════════════════════════╗
║         C++ To Do List Manager               ║
╚══════════════════════════════════════════════╝

  [1] Create a task
  [2] Read task/s
  [3] Update task
  [4] Delete a task

  [5] Exit
────────────────────────────────────────────────
Select an option: 
```

When creating a task, the program first asks for its type:

```text
  [1] Normal
  [2] With priority
  [3] With due date
Select task type: 
```

Then it asks for the title, description, and status. Depending on the type, it also asks for the priority level or the due date.

Example of the task list:

```text
--- TASK LIST (1) ---
  [1] Buy groceries (Priority)
      Description: Milk and bread
      Status: Pending | Created: 2026-10-25 22:28 | Priority: High
```

---

# 📊 Task Values

### Status

```text
PENDING     = 1
IN PROGRESS = 2
COMPLETED   = 3
```

### Priority (only for priority tasks)

```text
LOW    = 1
MEDIUM = 2
HIGH   = 3
```

### Due date (only for tasks with due date)

```text
Format: YYYY-MM-DD
Years:  2024 - 2100
```

---

# 🧪 Validation

The program prevents invalid input from causing errors or unexpectedly terminating the application.

Handled cases include:

* Non-existent menu options.
* Task numbers that do not exist.
* Empty title or description.
* Letters or symbols where a number is expected.
* Dates that do not exist (for example, February 30th).
* Priority text that is not recognized.
* Closed input stream (`Ctrl+D` / `Ctrl+Z`).
* Empty title in `TaskDialog` (the dialog shows a warning and stays open).
* CSV or log file that cannot be opened (`FileException`, shown in a `QMessageBox`).
* Database that cannot be opened or a query that fails (`DatabaseException`, shown in a `QMessageBox`; the app keeps running).

---

# 📐 Object-Oriented Programming

The project applies the fundamental principles of **Object-Oriented Programming**.

### Phase 1

* Classes and objects.
* Encapsulation.
* Constructors.
* Methods, getters, and setters.
* Composition between classes (`TaskList` contains `Task` objects).

### Phase 2

* **Inheritance:** `PriorityTask` and `TaskWithDate` derive from `Task`.
* **Polymorphism:** `getTypeName()`, `getType()` and `toString()` are virtual and overridden; tasks are stored as `std::unique_ptr<Task>`.
* **Overloading:**
  * Constructors of `Task`, `PriorityTask`, and `TaskWithDate`.
  * `TaskList::addTask()` (one version per task type).
  * `PriorityTask::setPriority()` (enum or text).
  * `operator<<` to print any task.

### Phase 3

* **Separation of model and interface:** the model classes do not print; `toString()` returns text for the console or the window.
* **Inheritance from Qt classes:** `MainWindow` derives from `QMainWindow` and `TaskDialog` from `QDialog` (overrides `accept()`).
* **Polymorphism in the window:** each task is shown with `getTypeName()` and `toString()`.
* **Exceptions:** `FileException`, `DatabaseException` and `ValidationException` derive from `std::runtime_error`. `DatabaseManager` throws `DatabaseException` when the connection or a query fails, `FileManager` throws `FileException`, and the task classes and `TaskDialog` throw `ValidationException` for invalid data. The window catches each one by type and shows it in a `QMessageBox`; `mainGui.cpp` has a last-resort `catch` that shows any unexpected error with `QMessageBox::critical`.
* **Overloading:** `DatabaseManager::updateStatus()` (by id or by `Task`), `TaskList::addTask(std::unique_ptr<Task>)`.
* **Persistence:** SQLite database and CSV / log files.

---

# 📋 Team Organization

Development is organized using a **Kanban** board in **Trello**.

### Columns

```text
To Do → In Progress → Done
```

Tasks are distributed among team members and updated as the project progresses.

The board documentation and weekly reviews can be found at:

```text
docs/rol-structure/kanban.md
docs/rol-structure/Trello.png
```

---

# 🔄 Git Workflow

Each team member works on their own branch and makes commits as the project progresses.

### Example

```bash
git add .
git commit -m "feature/task: add TaskWithDate class"
git push
```

Small and descriptive commits are recommended.

### Commit Examples

```text
feature/task: create Task class
feature/task: implement TaskList
feature/priority: add PriorityTask class
feature/date: add TaskWithDate class
feature/menu: ask for task type
feature/menu: validate task number
test: add PriorityTask tests
docs: update README
```

---

# 🌿 Branches

Nobody works directly on `main`. Features are developed in their own branch, merged into `dev`, and once `dev` is stable it is merged into `main` through a Pull Request.

```text
main
│
└── dev
    ├── model               (Phase 3: model separated from the console)
    ├── dialog              (Phase 3: TaskDialog)
    ├── WindowManagement    (Phase 3: MainWindow)
    ├── DatabaseManagement  (Phase 3: DatabaseManager)
    └── files               (Phase 3: FileManager and FileException)
```

---

# 🗺️ Roadmap

## 🟢 Phase 1 — Fundamentals

* [x] Create `Task` class.
* [x] Create `TaskList` class.
* [x] Implement task creation.
* [x] Implement task listing.
* [x] Implement task updates.
* [x] Implement task deletion.
* [x] Implement menu.
* [x] Add input validation.
* [ ] Create UML diagram.
* [x] Document Kanban board.

## 🟢 Phase 2 — Inheritance and Polymorphism

* [x] Create a task type hierarchy.
* [x] Implement inheritance (`PriorityTask`, `TaskWithDate`).
* [x] Implement polymorphism.
* [x] Implement overloading.
* [x] Move headers to `include/`.
* [x] Add `PriorityTask` tests.
* [ ] Update UML diagram.
* [x] Update documentation.

## 🟢 Phase 3 — Persistence

* [x] Separate the model from the console.
* [x] Set up Qt 6 and CMake.
* [x] Create the main window (`MainWindow`).
* [x] Create the task dialog (`TaskDialog`).
* [x] Integrate a database (`DatabaseManager` with SQLite).
* [x] Implement file handling (CSV export and log).
* [x] Implement exception handling (`FileException`).
* [x] Add tests for files and database.
* [x] Save every change in the database from the console and the window.
* [x] Add CSV export and the log to the window.
* [x] Update documentation.

---

# 🧪 Testing

### Running the tests

After building with CMake:

```bash
./build/priority-test
./build/file-test
./build/database-test
```

Each check prints `OK` or `FAIL`. The program returns `0` when every check passes.

### What is tested

| Test                                   | Expected Result                                  |
| -------------------------------------- | ------------------------------------------------ |
| `PriorityTask` constructors            | The priority is stored (default is `Medium`)     |
| `setPriority()` with enum              | The priority is updated                          |
| `setPriority()` with text              | Accepts English/Spanish, ignores case and spaces |
| `setPriority()` with invalid text      | Throws an exception and keeps the old priority   |
| `exportToCsv()`                        | Header, quotes, priority and due date columns    |
| `logAction()`                          | One line per action with date and time           |
| File that cannot be opened             | Throws `FileException`                           |
| `saveTask()` / `updateStatus()`        | Rows are saved and updated; each gets its id     |
| `updateTask()`                         | Edited title and priority come back on reopening |
| `deleteTask()` with unknown id         | Returns `false`                                  |
| `loadTasks()` after reopening          | Tasks come back with type, status, and id        |

### Manual tests

| Test                    | Expected Result                         |
| ----------------------- | --------------------------------------- |
| Add valid task          | The task is added successfully          |
| List tasks              | Existing tasks are displayed            |
| Update task             | The task data is updated                |
| Delete task             | The task is removed from the list       |
| Non-existent task       | The program asks for a valid number     |
| Invalid option          | The program requests a valid option     |
| Empty description       | The input is rejected                   |
| Invalid date            | Only valid days for that month are asked |
| Add tasks in the window, close, reopen | The tasks, their type, and status are still there |
| Empty title in the dialog | A warning appears and the dialog stays open |
| `tasks.db` cannot be opened | A warning appears and the window keeps working |

---

# 👥 Team

| Member   | Role / Responsibilities |
| -------- | ----------------------- |
| Gerardo  | Main developer; `MainWindow` and merges into `dev` |
| Daniel   | `TaskWithDate`; database operations, `FileManager`, and `FileException` |
| Isacar   | Menu, polymorphism, and `DatabaseManager` (connection and loading) |
| Ruben    | Documentation; model separation and `TaskDialog` |

---

# 📚 Documentation

Additional documentation can be found in the `docs/` folder:

* `docs/documentation/Bitacora-POO-To-Do-List-Final.pdf` — final project log (Phases 1 to 3).
* `docs/rol-structure/Bitacora-POO-To-Do-List-Actualizada.pdf` — updated log with roles.
* `docs/rol-structure/kanban.md` — Kanban organization and weekly reviews.
* `docs/rol-structure/Trello.png` — screenshot of the Trello board.

---

# 📄 License

This project was developed for **academic purposes** and is distributed under the **MIT License**. See the `LICENSE` file for details.