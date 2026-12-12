#pragma once

#include <PLATFORM/Platform.h>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>

// Native file tests each run in a separate process with a private installation.
struct TestGame {
    std::filesystem::path root;

    TestGame() {
        auto pattern = (std::filesystem::temp_directory_path() / "homm2-test-XXXXXX").string();
        if (!mkdtemp(pattern.data()))
            throw std::runtime_error("cannot create test directory");
        root = pattern;
        std::filesystem::create_directory(root / "DATA");
        std::filesystem::create_directory(root / "MAPS");
        std::filesystem::create_directory(root / "GAMES");
        std::ofstream(root / "DATA" / "HEROES2.AGG").put('x');
        std::ofstream(root / "DATA" / "HEROES2X.AGG").put('x');
        if (setenv("HOMM2_DATA", root.c_str(), 1) != 0
            || setenv("HOMM2_USER_DATA", (root / "state").c_str(), 1) != 0)
            throw std::runtime_error("cannot set test paths");
    }

    ~TestGame() {
        std::error_code error;
        std::filesystem::remove_all(root, error);
    }
};
