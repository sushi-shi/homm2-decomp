// Finding the game data the way a player sets it up: the program copied into
// the game folder and started from anywhere, or HOMM2_DATA typed into a shell
// (cmd keeps the quotes). Runs natively and, for the Windows build, under Wine.

#include <PLATFORM/FileSystem.h>

#include "src/PLATFORM/SDL3/Sdl3Internal.h"

#include <SDL3/SDL.h>

#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <system_error>

namespace {

namespace fs = std::filesystem;

#ifdef _WIN32
constexpr char kSeparator = '\\';
#else
constexpr char kSeparator = '/';
#endif

bool gValid = true;

void Expect(bool condition, const std::string& description) {
    if (!condition) {
        std::fprintf(stderr, "data root mismatch: %s\n", description.c_str());
        gValid = false;
    }
}

void ExpectRoot(const platform::IFileSystem& files, const std::string& expected, const char* what) {
    Expect(
        files.DataRoot() == expected,
        std::string(what) + ": got '" + files.DataRoot() + "', expected '" + expected + "'"
    );
}

void Touch(const fs::path& path) {
    std::error_code error;
    fs::create_directories(path.parent_path(), error);
    std::ofstream(path, std::ios::binary).put('x');
}

void SetVariable(const char* name, const std::string* value) {
    SDL_Environment* environment = SDL_GetEnvironment();
    if (value != nullptr) {
        SDL_SetEnvironmentVariable(environment, name, value->c_str(), true);
    } else {
        SDL_UnsetEnvironmentVariable(environment, name);
    }
}

// The expansion archive as the game asks for it: lowercase, retail separators.
void ExpectArchive(platform::IFileSystem& files, const char* what) {
    const char* archive = ".\\DATA\\heroes2x.agg";
    Expect(files.Exists(archive), std::string(what) + ": archive exists");
    const i32 file = files.Open(archive, platform::FileMode::Read);
    Expect(file >= 0, std::string(what) + ": archive opens at " + files.Resolve(archive, platform::FileMode::Read));
    if (file >= 0) {
        files.Close(file);
    }
}

}

int main() {
    const std::string program = platform::ConfiguredDirectory(SDL_GetBasePath());
    const fs::path programPath = platform::HostPath(program);
    std::error_code error;
    const std::string stamp =
        std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    const fs::path scratch =
        fs::temp_directory_path(error) / platform::HostPath("homm2-data-root-тест-" + stamp);
    if (error || !fs::create_directory(scratch, error)) {
        std::fprintf(stderr, "Cannot create a private test directory\n");
        return 1;
    }
    // Never open a player's archives for writing, even through a DATA symlink.
    const fs::path data = programPath / "DATA";
    if (!programPath.is_absolute() || !fs::create_directory(data, error)) {
        std::fprintf(stderr, "Run this test in a writable folder without an existing DATA folder\n");
        fs::remove(scratch, error);
        return 1;
    }
    Touch(data / "HEROES2.AGG");

    const fs::path elsewhere = scratch / "elsewhere";
    // Another installation, below a non-ASCII name and spelled in lowercase.
    const fs::path other = scratch / platform::HostPath("Герои Might and Magic II");
    Touch(other / "data" / "heroes2.agg");
    Touch(other / "data" / "heroes2x.agg");
    fs::create_directories(elsewhere, error);
    const std::string otherText = platform::HostString(other);

    // Keep preferences out of the real user directory.
    const std::string state = platform::HostString(scratch / "state");
    SetVariable("HOMM2_USER_DATA", &state);
    SetVariable("HOMM2_DATA", nullptr);

    // A base-only installation beside the program must not hide a complete one.
    fs::current_path(other, error);
    {
        auto files = platform::sdl3::CreateFileSystem();
        ExpectRoot(*files, otherText, "complete game in the working directory");
        ExpectArchive(*files, "complete game in the working directory");
    }

    Touch(data / "HEROES2X.AGG");
    fs::current_path(elsewhere, error);
    {
        auto files = platform::sdl3::CreateFileSystem();
        ExpectRoot(*files, program, "started from another directory");
        ExpectArchive(*files, "started from another directory");
    }

    fs::current_path(programPath, error);
    {
        auto files = platform::sdl3::CreateFileSystem();
        ExpectRoot(*files, program, "started from the game folder");
        ExpectArchive(*files, "started from the game folder");
    }

    fs::current_path(elsewhere, error);
    const std::string quoted = "\"" + otherText + "\"";
    SetVariable("HOMM2_DATA", &quoted);
    {
        auto files = platform::sdl3::CreateFileSystem();
        ExpectRoot(*files, otherText, "quoted HOMM2_DATA");
        ExpectArchive(*files, "quoted HOMM2_DATA");
    }

    const std::string trailing = otherText + kSeparator + " ";
    SetVariable("HOMM2_DATA", &trailing);
    {
        auto files = platform::sdl3::CreateFileSystem();
        ExpectRoot(*files, otherText, "HOMM2_DATA with a trailing separator");
    }

    // A launcher's own state folder, quoted as cmd keeps it. Saved games go
    // there, so its GAMES folder exists from the first start.
    const fs::path user = scratch / platform::HostPath("состояние") / "ironfist";
    const std::string userText = platform::HostString(user);
    const std::string quotedUser = "\"" + userText + kSeparator + "\"";
    SetVariable("HOMM2_USER_DATA", &quotedUser);
    {
        auto files = platform::sdl3::CreateFileSystem();
        Expect(
            files->UserRoot() == userText,
            "HOMM2_USER_DATA: got '" + files->UserRoot() + "', expected '" + userText + "'"
        );
#ifndef _WIN32
        Expect(fs::is_directory(user / "GAMES", error), "HOMM2_USER_DATA holds GAMES");
#endif
    }
    SetVariable("HOMM2_USER_DATA", nullptr);

    fs::current_path(programPath, error);
    fs::remove_all(scratch, error);
    Expect(fs::remove(data / "HEROES2.AGG", error), "remove the test archive");
    Expect(fs::remove(data / "HEROES2X.AGG", error), "remove the test expansion archive");
    Expect(fs::remove(data, error), "remove the empty test folder");
    return gValid ? 0 : 1;
}
