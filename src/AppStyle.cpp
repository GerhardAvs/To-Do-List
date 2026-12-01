#include "AppStyle.hpp"

#include <QApplication>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QStringList>

namespace {

/** @brief Path of the style file relative to the project or the executable. */
const QString relativeStylePath = QStringLiteral("styles/main.qss");

/** @brief Path found by install(). */
QString foundPath;

/**
 * @brief Lists the places where main.qss is searched, in order.
 *
 * @return Candidate paths.
 */
QStringList candidatePaths() {
    QStringList paths;
    paths << QDir(QCoreApplication::applicationDirPath()).filePath(relativeStylePath)
          << QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("../") + relativeStylePath)
          << QDir::current().filePath(relativeStylePath);

#ifdef TODO_STYLE_FILE
    // Set by CMake: the styles/main.qss of the source folder.
    paths << QStringLiteral(TODO_STYLE_FILE);
#endif

    return paths;
}

/**
 * @brief Reads the style file and applies it to the application.
 *
 * @param app Application that receives the style sheet.
 * @param path Path of the .qss file.
 */
void apply(QApplication& app, const QString& path) {
    QFile file(path);

    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "Could not open the style file" << path;
        return;
    }

    app.setStyleSheet(QString::fromUtf8(file.readAll()));
}

}  // namespace

/**
 * @brief Finds styles/main.qss, applies it to the whole app and watches it for changes.
 *
 * @param app Application that receives the style sheet.
 */
void AppStyle::install(QApplication& app) {
    for (const QString& candidate : candidatePaths()) {
        if (QFileInfo::exists(candidate)) {
            foundPath = QFileInfo(candidate).canonicalFilePath();
            break;
        }
    }

    if (foundPath.isEmpty()) {
        qWarning() << "Style file not found:" << relativeStylePath << "- using the default look.";
        return;
    }

    apply(app, foundPath);

    // Apply the file again every time it is saved, without closing the app.
    auto* watcher = new QFileSystemWatcher(QStringList{foundPath}, &app);
    QObject::connect(watcher, &QFileSystemWatcher::fileChanged, &app, [&app, watcher](const QString& path) {
        // Many editors save by replacing the file, which removes it from the watcher.
        if (!watcher->files().contains(path) && QFileInfo::exists(path)) {
            watcher->addPath(path);
        }
        apply(app, path);
    });
}

/**
 * @brief Gives the path of the style file that install() found.
 *
 * @return Absolute path of main.qss, or an empty text.
 */
QString AppStyle::filePath() {
    return foundPath;
}
