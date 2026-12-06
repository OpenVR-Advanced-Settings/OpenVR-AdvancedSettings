#include "crash_handler.h"
#include "../application_strings.h"
#include <QDir>
#include <QFileInfo>
#include <QtLogging>
#include <QtDebug>

// Everything that runs after a crash avoids Qt and the heap where it can: the
// process is in an unknown state, so paths are prepared up front by install().

#ifdef _WIN32
#    include <windows.h>
#    include <dbghelp.h>
#    include <intrin.h>
#    include <csignal>
#    include <cstdio>
#    include <cstdlib>
#    include <cstring>
#    include <cwchar>
#    include <exception>
#    include <iterator>
#else
#    include <execinfo.h>
#    include <signal.h>
#    include <unistd.h>
#    include <cstdint>
#    include <cstring>
#endif

namespace
{
FILE* g_log = nullptr;

#ifdef _WIN32
// Older dumps beyond this many are deleted on startup.
constexpr int kMaxDumps = 5;
constexpr auto kDumpPrefix = "AdvancedSettings-";

wchar_t g_dumpDir[1024] = {};
volatile LONG g_handling = 0;
LPTOP_LEVEL_EXCEPTION_FILTER g_previousFilter = nullptr;

struct DumpRequest
{
    EXCEPTION_POINTERS* exception = nullptr;
    DWORD threadId = 0;
    wchar_t path[1200] = {};
    bool ok = false;
    DWORD error = 0;
};

// Crash-time buffers live here rather than on the stack: after a stack
// overflow only the reserve from SetThreadStackGuarantee is left. Only the
// first crashing thread (see g_handling) touches them.
struct CrashScratch
{
    char line[2048];
    char message[1200];
    char where[800];
    wchar_t moduleName[MAX_PATH];
    char utf8Name[MAX_PATH * 3];
    char utf8Path[sizeof( DumpRequest::path ) * 3 / sizeof( wchar_t )];
    DumpRequest req;
};
CrashScratch g_scratch;

// Writes straight to the log without taking the FILE lock, which a crashing
// thread may already hold.
void logRaw( const char* text )
{
    if ( g_log )
    {
        _fwrite_nolock( text, 1, strlen( text ), g_log );
        _fflush_nolock( g_log );
    }
}

void logCrashLine( const char* message )
{
    SYSTEMTIME t;
    GetLocalTime( &t );
    auto& line = g_scratch.line;
    snprintf( line,
              sizeof( line ),
              "[F] %04u-%02u-%02u %02u:%02u:%02u.%03u %s\n",
              t.wYear,
              t.wMonth,
              t.wDay,
              t.wHour,
              t.wMinute,
              t.wSecond,
              t.wMilliseconds,
              message );
    logRaw( line );
}

// The dump is written from a fresh thread so a stack overflow still leaves
// enough stack for MiniDumpWriteDump.
DWORD WINAPI writeDumpThread( LPVOID param )
{
    auto* req = static_cast<DumpRequest*>( param );
    HANDLE file = CreateFileW( req->path,
                               GENERIC_WRITE,
                               0,
                               nullptr,
                               CREATE_ALWAYS,
                               FILE_ATTRIBUTE_NORMAL,
                               nullptr );
    if ( file == INVALID_HANDLE_VALUE )
    {
        req->error = GetLastError();
        return 1;
    }

    MINIDUMP_EXCEPTION_INFORMATION info{};
    info.ThreadId = req->threadId;
    info.ExceptionPointers = req->exception;
    info.ClientPointers = FALSE;

    // Small dump (usually a few MB) with every thread's stack, the memory
    // those stacks point to, and the open handles.
    const auto type = static_cast<MINIDUMP_TYPE>(
        MiniDumpWithIndirectlyReferencedMemory | MiniDumpWithThreadInfo
        | MiniDumpWithUnloadedModules | MiniDumpWithHandleData );

    req->ok = MiniDumpWriteDump( GetCurrentProcess(),
                                 GetCurrentProcessId(),
                                 file,
                                 type,
                                 req->exception ? &info : nullptr,
                                 nullptr,
                                 nullptr )
              != FALSE;
    if ( !req->ok )
    {
        req->error = GetLastError();
    }
    CloseHandle( file );
    if ( !req->ok )
    {
        DeleteFileW( req->path );
    }
    return req->ok ? 0 : 1;
}

void handleCrash( EXCEPTION_POINTERS* exception, const char* reason )
{
    // Only the first crashing thread writes a report.
    if ( InterlockedExchange( &g_handling, 1 ) != 0 )
    {
        return;
    }

    const DWORD code
        = exception ? exception->ExceptionRecord->ExceptionCode : 0;
    void* address
        = exception ? exception->ExceptionRecord->ExceptionAddress : nullptr;

    // module+offset of the faulting address, the same thing Event Viewer
    // reports, so a log alone already says where it happened.
    auto& where = g_scratch.where;
    strcpy_s( where, "unknown module" );
    HMODULE module = nullptr;
    if ( address
         && GetModuleHandleExW(
             GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS
                 | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
             static_cast<LPCWSTR>( address ),
             &module ) )
    {
        auto& name = g_scratch.moduleName;
        GetModuleFileNameW( module, name, MAX_PATH );
        const wchar_t* base = wcsrchr( name, L'\\' );
        base = base ? base + 1 : name;
        auto& utf8Name = g_scratch.utf8Name;
        WideCharToMultiByte( CP_UTF8,
                             0,
                             base,
                             -1,
                             utf8Name,
                             sizeof( utf8Name ),
                             nullptr,
                             nullptr );
        snprintf( where,
                  sizeof( where ),
                  "%s+0x%llx",
                  utf8Name,
                  static_cast<unsigned long long>(
                      static_cast<char*>( address )
                      - reinterpret_cast<char*>( module ) ) );
    }

    auto& message = g_scratch.message;
    snprintf( message,
              sizeof( message ),
              "CRASH: %s, exception 0x%08lX at %s",
              reason,
              code,
              where );
    logCrashLine( message );

    if ( g_dumpDir[0] == L'\0' )
    {
        return;
    }

    SYSTEMTIME t;
    GetLocalTime( &t );
    auto& req = g_scratch.req;
    req.exception = exception;
    req.threadId = GetCurrentThreadId();
    swprintf( req.path,
              std::size( req.path ),
              L"%ls\\%hs%hs-%04u%02u%02u-%02u%02u%02u.dmp",
              g_dumpDir,
              kDumpPrefix,
              application_strings::applicationVersionString,
              t.wYear,
              t.wMonth,
              t.wDay,
              t.wHour,
              t.wMinute,
              t.wSecond );

    HANDLE thread
        = CreateThread( nullptr, 0, writeDumpThread, &req, 0, nullptr );
    if ( thread )
    {
        WaitForSingleObject( thread, 60 * 1000 );
        CloseHandle( thread );
    }
    else
    {
        writeDumpThread( &req );
    }

    if ( req.ok )
    {
        auto& utf8Path = g_scratch.utf8Path;
        WideCharToMultiByte( CP_UTF8,
                             0,
                             req.path,
                             -1,
                             utf8Path,
                             sizeof( utf8Path ),
                             nullptr,
                             nullptr );
        snprintf(
            message, sizeof( message ), "Crash dump written to %s", utf8Path );
    }
    else
    {
        snprintf( message,
                  sizeof( message ),
                  "Could not write crash dump (error %lu)",
                  req.error );
    }
    logCrashLine( message );
}

// For failures that are not SEH exceptions (abort, terminate, CRT checks):
// builds exception info for the current spot so the dump has its stack.
__declspec( noinline ) void handleCrashHere( DWORD code, const char* reason )
{
    CONTEXT context{};
    RtlCaptureContext( &context );
    EXCEPTION_RECORD record{};
    record.ExceptionCode = code;
    record.ExceptionAddress = _ReturnAddress();
    EXCEPTION_POINTERS pointers{ &record, &context };
    handleCrash( &pointers, reason );
}

LONG WINAPI unhandledExceptionFilter( EXCEPTION_POINTERS* exception )
{
    handleCrash( exception, "unhandled exception" );
    if ( g_previousFilter )
    {
        return g_previousFilter( exception );
    }
    // Let Windows Error Reporting run too, so Event Viewer still has an entry.
    return EXCEPTION_CONTINUE_SEARCH;
}

void abortHandler( int )
{
    // Covers abort() and qFatal().
    handleCrashHere( STATUS_FATAL_APP_EXIT, "abort() called" );
    signal( SIGABRT, SIG_DFL );
}

void terminateHandler()
{
    static char reason[512] = "std::terminate (uncaught C++ exception)";
    if ( auto current = std::current_exception() )
    {
        try
        {
            std::rethrow_exception( current );
        }
        catch ( const std::exception& e )
        {
            snprintf( reason,
                      sizeof( reason ),
                      "std::terminate, uncaught exception: %s",
                      e.what() );
        }
        catch ( ... )
        {
        }
    }
    handleCrashHere( 0xE06D7363 /* MSVC C++ exception */, reason );
    signal( SIGABRT, SIG_DFL );
    std::abort();
}

void invalidParameterHandler( const wchar_t*,
                              const wchar_t*,
                              const wchar_t*,
                              unsigned int,
                              uintptr_t )
{
    handleCrashHere( STATUS_INVALID_CRUNTIME_PARAMETER,
                     "invalid parameter passed to a C runtime function" );
    __fastfail( FAST_FAIL_INVALID_ARG );
}

void purecallHandler()
{
    handleCrashHere( STATUS_FATAL_APP_EXIT, "pure virtual function call" );
    __fastfail( FAST_FAIL_FATAL_APP_EXIT );
}

void removeOldDumps( const QString& directory )
{
    QDir dir( directory );
    const auto dumps = dir.entryInfoList(
        { QString( kDumpPrefix ) + "*.dmp" }, QDir::Files, QDir::Time );
    // Keep room for one more so there are at most kMaxDumps after a crash.
    for ( qsizetype i = kMaxDumps - 1; i < dumps.size(); ++i )
    {
        QFile::remove( dumps[i].absoluteFilePath() );
    }
}

#else // Linux

int g_logFd = -1;
// Room for the handler to run after a stack overflow.
char g_altStack[64 * 1024];

void writeRaw( const char* text )
{
    if ( g_logFd >= 0 )
    {
        [[maybe_unused]] auto written = write( g_logFd, text, strlen( text ) );
    }
}

const char* signalName( int sig )
{
    switch ( sig )
    {
    case SIGSEGV:
        return "SIGSEGV";
    case SIGABRT:
        return "SIGABRT";
    case SIGBUS:
        return "SIGBUS";
    case SIGFPE:
        return "SIGFPE";
    case SIGILL:
        return "SIGILL";
    default:
        return "unknown signal";
    }
}

// Only async-signal-safe calls in here. backtrace() is safe once it has
// been called before (install() does that), which loads libgcc up front.
void signalHandler( int sig, siginfo_t* info, void* )
{
    static volatile sig_atomic_t handling = 0;
    if ( !handling )
    {
        handling = 1;
        writeRaw( "[F] CRASH: " );
        writeRaw( signalName( sig ) );
        writeRaw( " at address 0x" );
        char hex[2 * sizeof( void* ) + 1];
        auto value
            = reinterpret_cast<uintptr_t>( info ? info->si_addr : nullptr );
        for ( int i = static_cast<int>( sizeof( hex ) ) - 2; i >= 0; --i )
        {
            hex[i] = "0123456789abcdef"[value & 0xF];
            value >>= 4;
        }
        hex[sizeof( hex ) - 1] = '\0';
        writeRaw( hex );
        writeRaw( "\n[F] Backtrace (resolve with addr2line -e <binary> "
                  "<offset>):\n" );
        void* frames[64];
        const int count = backtrace( frames, 64 );
        if ( g_logFd >= 0 )
        {
            backtrace_symbols_fd( frames, count, g_logFd );
        }
    }
    // SA_RESETHAND put the default action back: re-raise so the process
    // still dies with the original signal (and a core dump, if enabled).
    raise( sig );
}
#endif
} // namespace

namespace crash_handler
{
void reportFatal( const char* reason )
{
#ifdef _WIN32
    handleCrashHere( STATUS_FATAL_APP_EXIT, reason );
#else
    // abort() follows and the SIGABRT handler writes the backtrace.
    Q_UNUSED( reason );
#endif
}

void install( const QString& directory, FILE* log )
{
    g_log = log;

#ifdef _WIN32
    const auto native = QDir::toNativeSeparators( directory ).toStdWString();
    if ( !native.empty() && native.size() < std::size( g_dumpDir ) )
    {
        wcsncpy_s( g_dumpDir, native.c_str(), _TRUNCATE );
        removeOldDumps( directory );
    }

    // Reserve stack for the handler on the main thread, so a stack overflow
    // there can still be reported.
    ULONG guarantee = 64 * 1024;
    SetThreadStackGuarantee( &guarantee );

    g_previousFilter = SetUnhandledExceptionFilter( unhandledExceptionFilter );
    signal( SIGABRT, abortHandler );
    std::set_terminate( terminateHandler );
    _set_invalid_parameter_handler( invalidParameterHandler );
    _set_purecall_handler( purecallHandler );
    qInfo() << "Crash dumps are written to" << directory;
#else
    Q_UNUSED( directory );
    g_logFd = log ? fileno( log ) : -1;

    void* warmUp[1];
    backtrace( warmUp, 1 );

    stack_t stack{};
    stack.ss_sp = g_altStack;
    stack.ss_size = sizeof( g_altStack );
    sigaltstack( &stack, nullptr );

    struct sigaction action{};
    action.sa_sigaction = signalHandler;
    action.sa_flags = SA_SIGINFO | SA_ONSTACK | SA_RESETHAND;
    sigemptyset( &action.sa_mask );
    for ( int sig : { SIGSEGV, SIGABRT, SIGBUS, SIGFPE, SIGILL } )
    {
        sigaction( sig, &action, nullptr );
    }
#endif
}
} // namespace crash_handler
