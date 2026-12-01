#ifndef APP_STYLE_HPP
#define APP_STYLE_HPP

#include <QString>

class QApplication;

/**
 * @brief Loads the style sheet of the app from styles/main.qss.
 *
 * The file is read at runtime, so the look of the app can be changed by
 * editing the .qss file, without recompiling. While the app is open the file
 * is watched and applied again every time it is saved.
 */
namespace AppStyle {

/**
 * @brief Finds styles/main.qss, applies it to the whole app and watches it for changes.
 *
 * It looks next to the executable, then in the working folder, and finally in
 * the source folder of the project. If no file is found the app keeps the
 * default Qt look and a warning is printed in the console.
 *
 * @param app Application that receives the style sheet.
 */
void install(QApplication& app);

/**
 * @brief Gives the path of the style file that install() found.
 *
 * @return Absolute path of main.qss, or an empty text if it was not found.
 */
QString filePath();

}  // namespace AppStyle

#endif  // APP_STYLE_HPP
