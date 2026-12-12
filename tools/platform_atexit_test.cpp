#include "test_game.h"

#include <SDL3/SDL.h>

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>

namespace {

std::filesystem::path gOutput;

void VerifyCleanup() {
    std::ifstream stream(gOutput, std::ios::binary);
    std::string contents(4, '\0');
    stream.read(contents.data(), static_cast<std::streamsize>(contents.size()));
    if (contents != "exit") {
        std::fprintf(stderr, "platform atexit cleanup did not flush the open stream\n");
        std::_Exit(1);
    }
}

}

int main() {
    // Keep the files until VerifyCleanup has checked the stream flushed at exit.
    static TestGame fixture;
    setenv("SDL_VIDEODRIVER", "dummy", 1);
    setenv("SDL_AUDIODRIVER", "dummy", 1);
    if (std::atexit(VerifyCleanup) != 0 || !platform::Startup()) return 1;

    gOutput = std::filesystem::path(platform::Files().UserRoot()) / "GAMES" / "atexit.bin";
    const i32 file = platform::Files().Open("GAMES\\atexit.bin", platform::FileMode::Write);
    const char contents[] = "exit";
    if (file < 0 || platform::Files().Write(file, contents, 4) != 4) {
        return 1;
    }

    std::exit(0);
}
