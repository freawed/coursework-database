#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <objbase.h>

#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>

namespace fs = std::filesystem;

struct EmbeddedFile {
    int resourceId;
    const wchar_t* name;
};

#include "portable_files.h"

namespace {

class TemporaryDirectory {
public:
    TemporaryDirectory() {
        GUID id;
        wchar_t name[40];
        if (FAILED(CoCreateGuid(&id)) || !StringFromGUID2(id, name, 40)) {
            throw std::runtime_error("Cannot generate a temporary folder name");
        }
        path = fs::temp_directory_path() / (std::wstring(L"coursework-qt-") + name);
        if (!fs::create_directory(path)) {
            throw std::runtime_error("Cannot create a temporary folder");
        }
    }

    ~TemporaryDirectory() {
        std::error_code ignored;
        fs::remove_all(path, ignored);
    }

    fs::path path;
};

fs::path launcherDirectory() {
    std::wstring name(32768, L'\0');
    const DWORD size = GetModuleFileNameW(nullptr, name.data(), static_cast<DWORD>(name.size()));
    if (size == 0 || size >= name.size()) {
        throw std::runtime_error("Cannot find the launcher path");
    }
    name.resize(size);
    return fs::path(name).parent_path();
}

void extractFiles(HINSTANCE instance, const fs::path& directory) {
    for (const EmbeddedFile& file : embeddedFiles) {
        const HRSRC resource = FindResourceW(instance, MAKEINTRESOURCEW(file.resourceId),
                                             MAKEINTRESOURCEW(10));
        if (!resource) {
            throw std::runtime_error("A file is missing from the package");
        }
        const auto data = static_cast<const char*>(LockResource(LoadResource(instance, resource)));
        const DWORD size = SizeofResource(instance, resource);
        if (!data || size == 0) {
            throw std::runtime_error("Cannot read an embedded file");
        }

        const fs::path destination = directory / file.name;
        fs::create_directories(destination.parent_path());
        std::ofstream output(destination, std::ios::binary);
        output.write(data, size);
        output.close();
        if (!output) {
            throw std::runtime_error("Cannot extract an embedded file");
        }
    }
}

DWORD runApplication(const fs::path& executable, const fs::path& userDirectory, int showCommand) {
    if (!SetEnvironmentVariableW(L"COURSEWORK_PORTABLE_DIR", userDirectory.c_str())) {
        throw std::runtime_error("Cannot configure the application data directory");
    }

    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESHOWWINDOW;
    startup.wShowWindow = static_cast<WORD>(showCommand);
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(executable.c_str(), nullptr, nullptr, nullptr, FALSE, 0,
                        nullptr, userDirectory.c_str(), &startup, &process)) {
        throw std::runtime_error("Cannot start the packaged application");
    }

    CloseHandle(process.hThread);
    const DWORD waitResult = WaitForSingleObject(process.hProcess, INFINITE);
    DWORD exitCode = 1;
    const BOOL gotExitCode = GetExitCodeProcess(process.hProcess, &exitCode);
    CloseHandle(process.hProcess);
    if (waitResult != WAIT_OBJECT_0 || !gotExitCode) {
        throw std::runtime_error("Cannot read the application exit status");
    }
    return exitCode;
}

}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int showCommand) {
    try {
        const auto userDirectory = launcherDirectory();
        TemporaryDirectory runtime;
        extractFiles(instance, runtime.path);
        return static_cast<int>(
            runApplication(runtime.path / L"coursework-qt.exe", userDirectory, showCommand));
    } catch (const std::exception& error) {
        MessageBoxA(nullptr, error.what(), "Coursework Qt", MB_OK | MB_ICONERROR);
        return 1;
    }
}
