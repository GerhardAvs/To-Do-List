#include "AppStyle.hpp"
#include "MainWindow.hpp"

#include <QApplication>
#include <QMessageBox>

#include <exception>

/**
 * @brief Entry point of the Qt version: opens the main window.
 *
 * Expected errors (database, file, validation) are caught inside the window.
 * The catch here is the last resort for something unexpected, such as running
 * out of memory: it shows the error instead of closing without a message.
 *
 * @param argc Argument count.
 * @param argv Argument values.
 * @return Exit code returned by the Qt event loop, or 1 on an unexpected error.
 */
int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    // Colors, paddings and fonts come from styles/main.qss (no recompilation needed to change them).
    AppStyle::install(app);

    try {
        MainWindow window;
        window.show();

        return app.exec();
    } catch (const std::exception& error) {
        QMessageBox::critical(nullptr, QObject::tr("Unexpected error"),
                              QObject::tr("The application found an unexpected error:\n%1")
                                  .arg(QString::fromStdString(error.what())));
        return 1;
    }
}
