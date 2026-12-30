#include "abc/core.hpp"
#include "environment.hpp"
#include "file_encoding.hpp"
#include "type_names.hpp"
#include "runtime_log.hpp"
#ifdef ABC_QT_MESSAGE_HOST
#include "ide/message_dialog.hpp"
#include "ide/qt_graph_host.hpp"
#include "ide/qt_runtime_log.hpp"
#endif

#include <charconv>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

namespace {
void initialize_runner_log() noexcept {
    abc::runtime_log::initialize("runner");
#ifdef ABC_QT_MESSAGE_HOST
    abc::install_qt_runtime_log();
#endif
}

int command_error(std::string_view filename,std::string code,std::string english,std::string russian) {
    const auto diagnostic=abc::format_diagnostic(abc::Error(std::move(code),{},std::move(english),std::move(russian)),filename);
    abc::runtime_log::record(diagnostic);std::cerr << diagnostic;
    return 2;
}
int cli(const std::vector<std::string>& arguments,const std::vector<std::u16string>& raw = {}) {
    if(arguments.size()>=2)abc::runtime_log::record("Command: "+arguments[1]);
    if(arguments.size()>=3)abc::runtime_log::record("Source: "+arguments[2]);
    if(arguments.size()==2 && arguments[1]=="--diagnostics-test-error")throw std::runtime_error("Native diagnostics test exception");
    if(arguments.size()==2 && arguments[1]=="--diagnostics-test-fault")abc::runtime_log::test_fault();
    if(arguments.size()==2 && arguments[1]=="--diagnostics-test-log-limit"){
        const std::string message(4096,'x');for(int n=0;n<400;++n)abc::runtime_log::record(message);
        throw std::runtime_error("Native diagnostics failure after log limit");
    }
    if (arguments.size() == 2 && arguments[1] == "--version") {
        std::cout << "ABC Native 0.1.0-dev (Pascal prototype)\n";
        return 0;
    }
    if (arguments.size() < 3 || (arguments[1] != "check" && arguments[1] != "run")) {
        std::cerr << "EN: Usage: abc check|run file.pas [--max-instructions=N] [--source-name=NAME] [-- program-arguments...]\n"
            << "RU: Использование: abc check|run file.pas [--max-instructions=N] [--source-name=ИМЯ] [-- параметры-программы...]\n";
        return 2;
    }
    const auto& filename = arguments[2];
    try {
        abc::ExecutionOptions options;
#ifdef ABC_QT_MESSAGE_HOST
        options.show_message=abc::show_qt_message;
        abc::QtGraphHost graph;
        options.graph=[&](const abc::GraphCommand& command,abc::SourceLocation location){
            graph.submit(command,location);
        };
        options.graph_text_metrics=[&](const abc::GraphCommand& command,abc::SourceLocation location){
            return graph.text_metrics(command,location);
        };
        options.graph_image_size=[&](std::u16string_view path,abc::SourceLocation location){
            return graph.image_size(path,location);
        };
        options.graph_screen_size=[&](abc::SourceLocation location){return graph.screen_size(location);};
        options.graph_pixel=[&](const abc::GraphCommand& command,abc::SourceLocation location){return graph.pixel(command,location);};
        options.graph_window_image=[&](const abc::GraphCommand& command,abc::SourceLocation location){
            return graph.window_image(command,location);
        };
#endif
        bool limit_present=false;
        std::optional<std::string> source_name;
        for(std::size_t i=3;i<arguments.size();++i) {
            auto option=std::string_view(arguments[i]);
            if(option=="--"){
                if(arguments[1]!="run")return command_error(filename,"E_OPTION","Program arguments require run","Параметры программы доступны только при запуске");
                for(++i;i<arguments.size();++i)
                    options.arguments.push_back(raw.size()==arguments.size() ? raw[i] : abc::decode_text_bytes(arguments[i],{abc::TextEncodingKind::utf8,false,false},false,{}));
                break;
            }
            if(option.starts_with("--source-name=") && !source_name){
                option.remove_prefix(14);
                if(!abc::module_name_valid(option))return command_error(filename,"E_OPTION","Invalid source module name","Недопустимое имя исходного модуля");
                source_name=option;continue;
            }
            if (limit_present || !option.starts_with("--max-instructions="))
                return command_error(filename,"E_OPTION","Unknown option","Неизвестный параметр командной строки");
            limit_present=true;
            option.remove_prefix(19);
            const auto result = std::from_chars(option.data(), option.data() + option.size(), options.instruction_limit);
            if (result.ec != std::errc{} || result.ptr != option.data() + option.size() || options.instruction_limit == 0)
                return command_error(filename,"E_OPTION","Instruction limit must be a positive integer","Предел числа инструкций должен быть положительным целым числом");
        }
        if(arguments[1]=="run")options.executable_name=abc::process_executable_name();
        const std::u8string utf8_path(filename.begin(), filename.end());
        const std::filesystem::path path(utf8_path);
        if(!source_name){const auto stem=path.stem().u8string();source_name=std::string(stem.begin(),stem.end());}
        std::ifstream stream(path, std::ios::binary);
        if (!stream) return command_error(filename,"E_IO","Cannot open source file","Не удалось открыть исходный файл");
        std::string source;
        char buffer[8192];
        while (stream.read(buffer, sizeof buffer) || stream.gcount()) {
            source.append(buffer, static_cast<std::size_t>(stream.gcount()));
            if (source.size() > 1'048'576) throw abc::Error("E_LIMIT", {}, "Source exceeds 1 MiB prototype limit");
        }
        if (stream.bad()) return command_error(filename,"E_IO","Cannot read source file","Не удалось прочитать исходный файл");
        const auto program = abc::compile(source,*source_name);
        if (arguments[1] == "run") {
            const auto code=abc::execute(program,std::cin,std::cout,options);
#ifdef ABC_QT_MESSAGE_HOST
            if(code==0)graph.show();
#endif
            return code;
        }
        std::cout << "OK: " << filename << '\n';
        return 0;
    } catch (const abc::Error& error) {
        const auto diagnostic=abc::format_diagnostic(error, filename);abc::runtime_log::record(diagnostic);std::cerr << diagnostic;
        return 1;
    } catch (const std::exception& error) {
        return command_error(filename,"E_LAUNCH",std::string("Startup error: ")+error.what(),std::string("Ошибка запуска: ")+error.what());
    }
}
} // namespace

#ifdef _WIN32
int wmain(int argc, wchar_t** argv) {
    initialize_runner_log();
    try {
    // Preserve explicit CRLF inside strings instead of the CRT producing CRCRLF.
    _setmode(_fileno(stdout),_O_BINARY);
    _setmode(_fileno(stdin),_O_BINARY); // ConsoleInput decodes UTF-8 and retains CR/LF itself.
    std::vector<std::string> arguments;
    std::vector<std::u16string> raw;
    for (int i = 0; i < argc; ++i) {
        std::u16string value;
        for (const wchar_t* ch = argv[i]; *ch; ++ch) value.push_back(static_cast<char16_t>(*ch));
        arguments.push_back(abc::to_utf8(value,true));
        raw.push_back(std::move(value));
    }
    const auto code=cli(arguments,raw);abc::runtime_log::record("Exit code="+std::to_string(code));return code;
    }catch(...){std::terminate();}
}
#else
int main(int argc, char** argv) {
    initialize_runner_log();
    try {const auto code=cli({argv, argv + argc});abc::runtime_log::record("Exit code="+std::to_string(code));return code;}
    catch(...){std::terminate();}
}
#endif
