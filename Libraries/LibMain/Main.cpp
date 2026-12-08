/*
 * Copyright (c) 2021, Andreas Kling <andreas@ladybird.org>
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <AK/Format.h>
#include <AK/StringUtils.h>
#include <AK/StringView.h>
#include <AK/Vector.h>
#include <LibCore/CrashHandler.h>
#include <LibCore/Environment.h>
#include <LibCore/System.h>
#include <LibMain/Main.h>
#include <string.h>
#include <time.h>
#if defined(AK_OS_WINDOWS)
#    include <AK/Windows.h>
#endif

namespace Main {

static int s_return_code_for_errors = 1;

int return_code_for_errors()
{
    return s_return_code_for_errors;
}

}

int main(int argc, char** argv)
{
    tzset();

#if defined(AK_OS_WINDOWS)
    windows_init();

    // Helpers inherit this from the browser. The browser itself installs its handler once its profile is known.
    if (auto directory = Core::Environment::get("LADYBIRD_CRASH_REPORT_DIRECTORY"sv); directory.has_value()) {
        // The executable name is the process name in the report, and Windows paths may use either separator.
        auto executable_path = StringView { argv[0], strlen(argv[0]) };
        auto last_separator = executable_path.find_any_of("/\\"sv, StringView::SearchDirection::Backward);
        auto process_name = last_separator.has_value() ? executable_path.substring_view(*last_separator + 1) : executable_path;
        if (process_name.ends_with(".exe"sv, CaseSensitivity::CaseInsensitive))
            process_name = process_name.substring_view(0, process_name.length() - ".exe"sv.length());

        if (auto result = Core::CrashHandler::install_windows_handler(*directory, process_name); result.is_error())
            warnln("Could not install crash handler: {}", result.error());
    }
#else
    // Raise the open file limit well above the platform default. Each decoded image is backed by its own shared-memory
    // file descriptor — so a document with thousands of images (or many open tabs) otherwise exhausts the descriptor
    // table, and aborts when the next descriptor is sent over IPC.
    if (auto result = Core::System::set_resource_limits(RLIMIT_NOFILE, 65536); result.is_error())
        warnln("Unable to increase open file limit: {}", result.error());
#endif

    Vector<StringView> arguments;
    arguments.ensure_capacity(argc);
    for (int i = 0; i < argc; ++i)
        arguments.unchecked_append({ argv[i], strlen(argv[i]) });

    auto result = ladybird_main({
        .argc = argc,
        .argv = argv,
        .strings = arguments.span(),
    });

#if defined(AK_OS_WINDOWS)
    windows_shutdown();
#endif

    if (result.is_error()) {
        auto error = result.release_error();
        warnln("\033[31;1mRuntime error\033[0m: {}", error);
        return Main::return_code_for_errors();
    }
    return result.value();
}
