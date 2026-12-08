/*
 * Copyright (c) 2026-present, the Ladybird developers.
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <AK/LexicalPath.h>
#include <AK/Random.h>
#include <AK/StringBuilder.h>
#include <AK/StringView.h>
#include <AK/Time.h>
#include <AK/Utf16String.h>
#include <AK/Vector.h>
#include <LibCore/BrowserVersion.h>
#include <LibCore/CrashHandler.h>
#include <LibCore/Directory.h>
#include <LibCore/Environment.h>
#include <LibCore/File.h>

#if defined(AK_OS_WINDOWS)
#    include <AK/Windows.h>
#    include <windows.h>
// AK/Windows.h undefines the IN/OUT annotations after including winsock2.h, but dbghelp.h still uses them.
#    ifndef IN
#        define IN
#    endif
#    ifndef OUT
#        define OUT
#    endif
#    include <dbghelp.h>
#    include <csignal>
#    include <exception>
#endif

namespace Core::CrashHandler {

#if defined(AK_OS_WINDOWS)

static ByteString s_directory;
static ByteString s_process_name;
static bool s_handling_exception { false };

static void copy_utf16_to_wide(Utf16String const& text, Vector<wchar_t>& buffer)
{
    auto view = text.utf16_view();
    for (size_t i = 0; i < view.length_in_code_units(); ++i)
        buffer.append(static_cast<wchar_t>(view.code_unit_at(i)));
    buffer.append(0);
}

static bool write_minidump(ByteString const& path, EXCEPTION_POINTERS* exception_pointers)
{
    auto wide_path = Utf16String::from_utf8(path.view());
    Vector<wchar_t> path_buffer;
    copy_utf16_to_wide(wide_path, path_buffer);

    auto file = CreateFileW(path_buffer.data(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return false;

    MINIDUMP_EXCEPTION_INFORMATION information {};
    information.ThreadId = GetCurrentThreadId();
    information.ExceptionPointers = exception_pointers;
    information.ClientPointers = FALSE;

    auto wrote_dump = MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(), file, MiniDumpNormal,
        exception_pointers ? &information : nullptr, nullptr, nullptr);
    CloseHandle(file);
    return wrote_dump != FALSE;
}

static void write_report(EXCEPTION_POINTERS* exception_pointers, StringView reason)
{
    if (s_handling_exception || s_directory.is_empty())
        return;
    s_handling_exception = true;

    auto crashed_at = UnixDateTime::now();
    auto timestamp = crashed_at.to_string("%Y-%m-%dT%H-%M-%SZ"sv, UnixDateTime::LocalTime::No);
    auto timestamp_view = timestamp.is_error() ? "unknown"sv : timestamp.value().bytes_as_string_view();
    auto text_timestamp = crashed_at.to_string("%Y-%m-%dT%H:%M:%SZ"sv, UnixDateTime::LocalTime::No);
    auto text_timestamp_view = text_timestamp.is_error() ? timestamp_view : text_timestamp.value().bytes_as_string_view();

    auto suffix = ByteString::formatted("{:06x}", get_random_uniform(0x1000000));
    auto base = ByteString::formatted("{}-{}-{}", timestamp_view, s_process_name, suffix);
    auto report_name = ByteString::formatted("{}.txt", base);
    auto dump_name = ByteString::formatted("{}.dmp", base);
    auto marker_name = ByteString::formatted("{}.pid", base);

    auto dump_path = LexicalPath::join(s_directory, dump_name).string();
    auto has_dump = write_minidump(dump_path, exception_pointers);

    StringBuilder builder;
    builder.appendff("Ladybird crash report, format 1\nProcess: {}\nCrashed at: {}\n", s_process_name, text_timestamp_view);
    builder.appendff("Version: {}\nPlatform: Windows\n", BROWSER_VERSION);
#if defined(__aarch64__) || defined(_M_ARM64)
    builder.append("Architecture: aarch64\n"sv);
#elif defined(__x86_64__) || defined(_M_X64)
    builder.append("Architecture: x86_64\n"sv);
#else
    builder.append("Architecture: unknown\n"sv);
#endif
    builder.appendff("Failure reason: {}\n", reason);

    if (exception_pointers && exception_pointers->ExceptionRecord) {
        auto const* record = exception_pointers->ExceptionRecord;
        builder.appendff("Exception code: {:#x}\n", static_cast<u32>(record->ExceptionCode));
        builder.appendff("Exception address: {:#x}\n", static_cast<u64>(reinterpret_cast<uintptr_t>(record->ExceptionAddress)));
    }

    if (has_dump)
        builder.appendff("Minidump: {}\n", dump_name);
    else
        builder.append("Minidump: unavailable\n"sv);

    auto report_path = LexicalPath::join(s_directory, report_name).string();
    if (auto file = Core::File::open(report_path, Core::File::OpenMode::Write | Core::File::OpenMode::Truncate); !file.is_error()) {
        if (file.value()->write_until_depleted(builder.string_view().bytes()).is_error())
            return;

        // The browser finds the report by the PID of the process that wrote it, so it can offer it on that process's
        // crash screen.
        auto marker_path = LexicalPath::join(s_directory, marker_name).string();
        if (auto marker = Core::File::open(marker_path, Core::File::OpenMode::Write | Core::File::OpenMode::Truncate); !marker.is_error()) {
            auto pid = ByteString::formatted("{}", GetCurrentProcessId());
            (void)marker.value()->write_until_depleted(pid.bytes());
        }
    }
}

static LONG WINAPI handle_exception(EXCEPTION_POINTERS* exception_pointers)
{
    write_report(exception_pointers, "unhandled exception"sv);
    return EXCEPTION_EXECUTE_HANDLER;
}

static void handle_abort(int)
{
    write_report(nullptr, "abort"sv);
    TerminateProcess(GetCurrentProcess(), 1);
}

ErrorOr<void> install_windows_handler(ByteString const& directory, StringView process_name)
{
    TRY(Core::Directory::create(directory, Core::Directory::CreateDirectories::Yes, 0700));

    s_directory = directory;
    s_process_name = process_name;

    // Write our own dump instead of letting WER show a dialog and store one elsewhere. Assertions go through
    // __builtin_trap on Windows, which is an unhandled exception, and abort goes through SIGABRT.
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
    SetUnhandledExceptionFilter(handle_exception);
    std::set_terminate([] {
        write_report(nullptr, "std::terminate"sv);
        TerminateProcess(GetCurrentProcess(), 1);
    });
    std::signal(SIGABRT, handle_abort);
    return {};
}

ErrorOr<void> set_windows_crash_report_directory_for_children(ByteString const& directory)
{
    return Core::Environment::set("LADYBIRD_CRASH_REPORT_DIRECTORY"sv, directory, Core::Environment::Overwrite::Yes);
}

ErrorOr<void> initialize(int)
{
    // Helpers install the Windows handler from LibMain before they run, once they know the report directory.
    return {};
}

void refresh_loaded_images()
{
}

#else

ErrorOr<void> initialize(int)
{
    return Error::from_string_literal("Native crash capture is not implemented on this platform");
}

void refresh_loaded_images()
{
}

#endif

}
