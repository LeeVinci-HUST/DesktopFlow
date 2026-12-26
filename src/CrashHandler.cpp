#include "CrashHandler.h"
#include <windows.h>
#include <dbghelp.h>
#include <QDir>
#include <QStandardPaths>
#include <QString>

namespace {
std::wstring dumpPath;
LONG WINAPI saveDump(EXCEPTION_POINTERS* exception){
    HANDLE file=CreateFileW(dumpPath.c_str(),GENERIC_WRITE,FILE_SHARE_READ,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file!=INVALID_HANDLE_VALUE){MINIDUMP_EXCEPTION_INFORMATION info{GetCurrentThreadId(),exception,FALSE};
        MiniDumpWriteDump(GetCurrentProcess(),GetCurrentProcessId(),file,MiniDumpNormal,&info,nullptr,nullptr);CloseHandle(file);}
    return EXCEPTION_EXECUTE_HANDLER;
}
}
void installCrashHandler(){const QString folder=QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)+"/log";
    if(QDir().mkpath(folder)){dumpPath=(folder+"/last-crash.dmp").toStdWString();SetUnhandledExceptionFilter(saveDump);}}
