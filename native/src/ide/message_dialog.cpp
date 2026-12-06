#include "message_dialog.hpp"
#include "theme.hpp"
#include <QApplication>
#include <QMessageBox>
#include <QStringView>
#ifdef Q_OS_WIN
#include <QDir>
#include <QStandardPaths>
#endif
#include <iostream>

namespace abc {
void ensure_qt_application(SourceLocation location,std::string_view feature) {
    const auto unavailable=[&]{
        throw Error("E_UI",location,std::string(feature)+" cannot open a graphical display",
            std::string(feature)+" не может открыть графический экран");
    };
    if(qobject_cast<QApplication*>(QCoreApplication::instance()))return;
    if(QCoreApplication::instance())unavailable();
#ifdef Q_OS_LINUX
    if(qEnvironmentVariableIsEmpty("DISPLAY") && qEnvironmentVariableIsEmpty("WAYLAND_DISPLAY")
        && qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM"))unavailable();
#endif
#ifdef Q_OS_WIN
    // The Windows offscreen plugin uses a directory-based font database.
    const auto platform=qEnvironmentVariable("QT_QPA_PLATFORM").section(u':',0,0);
    if(platform=="offscreen" && qEnvironmentVariableIsEmpty("QT_QPA_FONTDIR")){
        const auto fonts=QStandardPaths::writableLocation(QStandardPaths::FontsLocation);
        if(!fonts.isEmpty() && QDir(fonts).exists())qputenv("QT_QPA_FONTDIR",fonts.toUtf8());
    }
#endif
    struct Application {
        int argc=1;
        char name[11]="ABC Native";
        char* argv[2]{name,nullptr};
        QApplication app{argc,argv};
        Application(){applyNightTheme(app);}
    };
    static Application application;
}
void show_qt_message(std::u16string_view text,std::u16string_view title,SourceLocation location) {
    ensure_qt_application(location);
    std::cout.flush();
    QMessageBox dialog;
    dialog.setTextFormat(Qt::PlainText);
    dialog.setWindowTitle(QStringView(title).toString());
    dialog.setText(QStringView(text).toString());
    dialog.setStandardButtons(QMessageBox::Ok);
    dialog.exec();
}
} // namespace abc
