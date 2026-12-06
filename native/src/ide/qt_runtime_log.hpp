#pragma once

#include "../runtime_log.hpp"
#include <QString>
#include <QtLogging>
#include <cstdio>

namespace abc {

inline void write_qt_message(QtMsgType type,const QMessageLogContext& context,const QString& message) noexcept {
    try {
        const auto text=message.toUtf8();
        const std::string_view view(text.constData(),static_cast<std::size_t>(text.size()));
        if(type==QtFatalMsg)runtime_log::critical("FATAL Qt: "+std::string(view));
        else runtime_log::record("Qt message type="+std::to_string(type)+" "+std::string(view));
        if(context.file)runtime_log::record(std::string(context.file)+":"+std::to_string(context.line));
        std::fwrite(view.data(),1,view.size(),stderr);
        std::fputc('\n',stderr);
        std::fflush(stderr);
    }catch(...){
        if(type==QtFatalMsg)runtime_log::critical("FATAL Qt: unable to encode the diagnostic");
    }
}

inline void install_qt_runtime_log() noexcept {
    qInstallMessageHandler(write_qt_message);
    try { runtime_log::record(std::string("Qt runtime version=")+qVersion()); }
    catch(...) {}
}

} // namespace abc
