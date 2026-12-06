#include "runtime_log.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <exception>
#include <mutex>
#include <vector>
#ifndef ABC_NATIVE_BUILD_ID
#define ABC_NATIVE_BUILD_ID "unknown"
#endif
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <io.h>
#include <crtdbg.h>
#else
#include <unistd.h>
#endif

namespace abc::runtime_log {
namespace {
std::FILE* output=nullptr;
std::filesystem::path output_path;
std::mutex output_mutex;
std::size_t written=0;
constexpr std::size_t maximum=1'048'576;
#ifdef _WIN32
HANDLE crash_handle=INVALID_HANDLE_VALUE;
unsigned process_id(){return GetCurrentProcessId();}
std::filesystem::path environment_path(const wchar_t* name){
    const auto size=GetEnvironmentVariableW(name,nullptr,0);if(!size)return {};
    std::wstring text(size,L'\0');const auto written=GetEnvironmentVariableW(name,text.data(),size);if(!written || written>=size)return {};text.resize(written);return std::filesystem::path(text);
}
#else
int crash_handle=-1;
unsigned process_id(){return static_cast<unsigned>(getpid());}
#endif
std::tm utc_now(){const auto now=std::time(nullptr);std::tm result{};
#ifdef _WIN32
gmtime_s(&result,&now);
#else
gmtime_r(&now,&result);
#endif
return result;}
void crash_record(unsigned long code,const void* address) noexcept {
    // This path avoids the CRT, heap and mutex: a fault may interrupt any of them.
    char text[128]="FATAL code=0x";std::size_t n=13;
    constexpr char digits[]="0123456789ABCDEF";
    for(int shift=28;shift>=0;shift-=4)text[n++]=digits[(code>>shift)&15U];
    constexpr char separator[]=" address=0x";for(char ch:separator)if(ch)text[n++]=ch;
    const auto location=reinterpret_cast<std::uintptr_t>(address);
    for(int shift=static_cast<int>(sizeof(location)*8)-4;shift>=0;shift-=4)text[n++]=digits[(location>>shift)&15U];
    text[n++]='\n';
#ifdef _WIN32
    if(crash_handle!=INVALID_HANDLE_VALUE){DWORD count=0;WriteFile(crash_handle,text,static_cast<DWORD>(n),&count,nullptr);FlushFileBuffers(crash_handle);}
#else
    if(crash_handle>=0)(void)::write(crash_handle,text,n);
#endif
}
void signal_failure(int signal) noexcept {crash_record(static_cast<unsigned long>(signal),nullptr);std::_Exit(128+signal);}
#ifdef _WIN32
LONG WINAPI exception_failure(EXCEPTION_POINTERS* error){if(error && error->ExceptionRecord)crash_record(error->ExceptionRecord->ExceptionCode,error->ExceptionRecord->ExceptionAddress);return EXCEPTION_CONTINUE_SEARCH;}
#endif
void terminate_failure() noexcept {
    try {if(auto error=std::current_exception())std::rethrow_exception(error);critical("std::terminate without an active exception");}
    catch(const std::exception& error){
        constexpr std::string_view prefix="Unhandled C++ exception: ";const auto what=error.what();std::size_t length=0;
        while(length<3900 && what[length])++length;
        while(length && what[length] && (static_cast<unsigned char>(what[length])&0xC0U)==0x80U)--length;
        char text[4096];std::memcpy(text,prefix.data(),prefix.size());std::memcpy(text+prefix.size(),what,length);critical(std::string_view(text,prefix.size()+length));
    }
    catch(...){critical("Unhandled non-standard C++ exception");}
    crash_record(0xE0000001UL,nullptr);std::_Exit(134);
}
}
std::string utf8(const std::filesystem::path& path){const auto text=path.u8string();return {text.begin(),text.end()};}
static void write_record(std::string_view message,bool urgent) noexcept {
    try {
        std::lock_guard lock(output_mutex);if(!output || (!urgent && written>=maximum))return;
        const auto now=utc_now();char stamp[48];const auto count=std::strftime(stamp,sizeof(stamp),"%Y-%m-%dT%H:%M:%SZ ",&now);
        auto length=std::min(message.size(),std::size_t{4096});if(!urgent)length=std::min(length,maximum-written);
        while(length && length<message.size() && (static_cast<unsigned char>(message[length])&0xC0U)==0x80U)--length;
        std::fwrite(stamp,1,count,output);std::fwrite(message.data(),1,length,output);std::fwrite("\n",1,1,output);std::fflush(output);written+=count+length+1;
    }catch(...){}
}
void record(std::string_view message) noexcept {write_record(message,false);}
void critical(std::string_view message) noexcept {write_record(message,true);}
void initialize(std::string_view role) noexcept {
    try {
        if(output)return;
        std::vector<std::filesystem::path> choices;
#ifdef _WIN32
        if(const auto configured=environment_path(L"ABC_NATIVE_LOG_DIR");!configured.empty())choices.push_back(configured);
        if(const auto local=environment_path(L"LOCALAPPDATA");!local.empty())choices.push_back(local/L"ABC-Native"/L"logs");
#else
        if(const auto configured=std::getenv("ABC_NATIVE_LOG_DIR");configured && *configured)choices.emplace_back(configured);
        if(const auto state=std::getenv("XDG_STATE_HOME");state && *state)choices.push_back(std::filesystem::path(state)/"abc-native"/"logs");
#endif
        std::error_code error;const auto temporary=std::filesystem::temp_directory_path(error);if(!error)choices.push_back(temporary/"ABC-Native"/"logs");
        const auto now=utc_now();char stamp[32];std::strftime(stamp,sizeof(stamp),"%Y%m%d-%H%M%S",&now);
        const auto name=std::string(stamp)+"-"+std::to_string(process_id())+"-"+std::string(role)+".log";
        for(const auto& choice:choices){
            std::filesystem::create_directories(choice,error);if(error){error.clear();continue;}
            const auto candidate=std::filesystem::absolute(choice,error)/name;if(error){error.clear();continue;}
#ifdef _WIN32
            std::FILE* opened=nullptr;(void)_wfopen_s(&opened,candidate.c_str(),L"ab");
#else
            auto opened=std::fopen(candidate.c_str(),"ab");
#endif
            if(!opened)continue;
            output=opened;output_path=candidate;break;
        }
#ifdef _WIN32
        if(output){crash_handle=reinterpret_cast<HANDLE>(_get_osfhandle(_fileno(output)));SetHandleInformation(crash_handle,HANDLE_FLAG_INHERIT,0);}
        ULONG stack=65536;SetThreadStackGuarantee(&stack);SetUnhandledExceptionFilter(exception_failure);
        SetErrorMode(GetErrorMode()|SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
        _set_abort_behavior(0,_WRITE_ABORT_MSG|_CALL_REPORTFAULT);
#else
        if(output)crash_handle=fileno(output);
        std::signal(SIGBUS,signal_failure);
#endif
        std::signal(SIGABRT,signal_failure);
#ifndef _WIN32
        std::signal(SIGSEGV,signal_failure);std::signal(SIGILL,signal_failure);std::signal(SIGFPE,signal_failure);
#endif
        std::set_terminate(terminate_failure);
        record("ABC Native 0.1.0-dev role="+std::string(role)+" pid="+std::to_string(process_id()));
        record("Build="+std::string(ABC_NATIVE_BUILD_ID)+" pointer_bits="+std::to_string(sizeof(void*)*8));
#ifdef _WIN32
        std::wstring executable(32768,L'\0');const auto size=GetModuleFileNameW(nullptr,executable.data(),static_cast<DWORD>(executable.size()));if(size && size<executable.size()){executable.resize(size);record("Executable: "+utf8(std::filesystem::path(executable)));}
#endif
        record("Log file: "+utf8(output_path));
        const auto cwd=std::filesystem::current_path(error);if(!error)record("Working directory: "+utf8(cwd));
    }catch(...){}
}
std::filesystem::path file(){return output_path;}
std::filesystem::path directory(){return output_path.parent_path();}
[[noreturn]] void test_fault(){
#ifdef _WIN32
    RaiseException(EXCEPTION_ACCESS_VIOLATION,EXCEPTION_NONCONTINUABLE,0,nullptr);
#else
    std::raise(SIGSEGV);
#endif
    std::_Exit(139);
}
}
