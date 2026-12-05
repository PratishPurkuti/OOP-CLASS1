#include "Platform.h"

#include <filesystem>

#if defined(_WIN32)
#include <windows.h>
#include <shellapi.h>
#else
#include <cerrno>
#include <spawn.h>
#include <sys/wait.h>

extern char** environ;
#endif

bool openInDefaultViewer(const std::string& path) {
    std::error_code error;
    const auto absolutePath = std::filesystem::absolute(path, error);
    if (error)
        return false;

#if defined(_WIN32)
    return reinterpret_cast<INT_PTR>(
        ShellExecuteW(nullptr, L"open", absolutePath.c_str(), nullptr, nullptr, SW_SHOWNORMAL)) > 32;
#else
#if defined(__APPLE__)
    char viewer[] = "open";
#else
    char viewer[] = "xdg-open";
#endif
    auto filename = absolutePath.string();
    char* args[] = {viewer, filename.data(), nullptr};
    pid_t process = 0;
    if (posix_spawnp(&process, viewer, nullptr, nullptr, args, environ) != 0)
        return false;

    int status = 0;
    pid_t result = 0;
    do {
        result = waitpid(process, &status, 0);
    } while (result == -1 && errno == EINTR);
    return result == process && WIFEXITED(status) && WEXITSTATUS(status) == 0;
#endif
}
