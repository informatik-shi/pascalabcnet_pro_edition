#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "runtime_log.hpp"
#include <cstdio>
#include <string>

namespace {
std::wstring system_error(DWORD code){wchar_t* text=nullptr;const auto count=FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER|FORMAT_MESSAGE_FROM_SYSTEM|FORMAT_MESSAGE_IGNORE_INSERTS,nullptr,code,0,reinterpret_cast<wchar_t*>(&text),0,nullptr);std::wstring result=count ? std::wstring(text,count) : L"Unknown Windows error";if(text)LocalFree(text);return result;}
void failure(DWORD code,std::wstring_view explanation){
    abc::runtime_log::record("Launch failure code="+std::to_string(code)+" "+abc::runtime_log::utf8(std::filesystem::path(explanation)));
    wchar_t quiet[2]{};if(GetEnvironmentVariableW(L"ABC_NATIVE_NO_ERROR_DIALOG",quiet,2)==1 && quiet[0]==L'1')return;
    wchar_t hex[16];swprintf_s(hex,L"0x%08lX",code);
    const auto message=std::wstring(explanation)+L"\n\nКод: "+hex+L"\nЖурнал: "+abc::runtime_log::file().wstring()+L"\n\nПришлите журнал для диагностики.";
    MessageBoxW(nullptr,message.c_str(),L"ABC Native — ошибка запуска",MB_OK|MB_ICONERROR);
}
}
int WINAPI wWinMain(HINSTANCE,HINSTANCE,LPWSTR arguments,int show){
    abc::runtime_log::initialize("launcher");
    try {
        std::wstring module(32768,L'\0');const auto size=GetModuleFileNameW(nullptr,module.data(),static_cast<DWORD>(module.size()));if(!size || size>=module.size()){const auto code=GetLastError();failure(code,L"Не удалось определить путь программы");return 1;}module.resize(size);
        const auto executable=std::filesystem::path(module).parent_path()/L"abc-ide.exe";
        abc::runtime_log::record("Editor: "+abc::runtime_log::utf8(executable));
        SECURITY_ATTRIBUTES security{sizeof(SECURITY_ATTRIBUTES),nullptr,TRUE};
        auto captured=abc::runtime_log::file();if(!captured.empty())captured.replace_extension(L".stderr.log");
        HANDLE errors=captured.empty() ? INVALID_HANDLE_VALUE : CreateFileW(captured.c_str(),GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,&security,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(errors==INVALID_HANDLE_VALUE){abc::runtime_log::record("Child output capture unavailable code="+std::to_string(GetLastError()));errors=CreateFileW(L"NUL",GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,&security,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);}
        else abc::runtime_log::record("Child output file: "+abc::runtime_log::utf8(captured));
        HANDLE input=CreateFileW(L"NUL",GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,&security,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
        STARTUPINFOW startup{};startup.cb=sizeof(startup);startup.dwFlags=STARTF_USESTDHANDLES|STARTF_USESHOWWINDOW;startup.wShowWindow=static_cast<WORD>(show);startup.hStdInput=input;startup.hStdOutput=errors;startup.hStdError=errors;
        PROCESS_INFORMATION process{};auto command=L"\""+executable.wstring()+L"\" "+(arguments ? arguments : L"");
        const auto working=executable.parent_path().parent_path();
        const bool started=CreateProcessW(executable.c_str(),command.data(),nullptr,nullptr,TRUE,CREATE_NO_WINDOW,nullptr,working.c_str(),&startup,&process)!=FALSE;
        const auto code=started ? DWORD{0} : GetLastError();if(errors!=INVALID_HANDLE_VALUE)CloseHandle(errors);if(input!=INVALID_HANDLE_VALUE)CloseHandle(input);
        if(!started){failure(code,L"Не удалось запустить редактор: "+system_error(code));return 1;}
        CloseHandle(process.hThread);abc::runtime_log::record("Editor process pid="+std::to_string(process.dwProcessId));WaitForSingleObject(process.hProcess,INFINITE);
        DWORD status=1;GetExitCodeProcess(process.hProcess,&status);CloseHandle(process.hProcess);abc::runtime_log::record("Editor exited code="+std::to_string(status));
        if(status){failure(status,status==0xC0000135UL ? L"Не найдены необходимые библиотеки DLL. Распакуйте архив целиком." : status==0xC000007BUL ? L"Неверная разрядность или повреждение библиотеки DLL." : status==0xC0000142UL ? L"Не удалось инициализировать библиотеку DLL." : L"Редактор завершился с ошибкой. Подробности находятся в журнале.");return 1;}
        return 0;
    }catch(const std::exception& error){abc::runtime_log::record(error.what());failure(1,L"Ошибка загрузчика редактора");return 1;}
}
