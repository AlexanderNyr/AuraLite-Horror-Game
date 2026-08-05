#include "save_system.hpp"
#include <fstream>
#include <sstream>
#include <iostream>
#include <cstdio>

#ifdef _WIN32
#include <windows.h>
#endif

#ifdef __ANDROID__
#include <SDL2/SDL.h>
#endif

static std::string resolveSavePath(const std::string& filePath) {
#ifdef __ANDROID__
    if (const char* internalPath = SDL_AndroidGetInternalStoragePath()) {
        return std::string(internalPath) + "/" + filePath;
    }
#endif
    return filePath;
}

static bool replaceSaveFile(const std::string& temporaryPath, const std::string& destinationPath) {
#ifdef _WIN32
    // std::rename cannot replace an existing destination on Windows. MoveFileEx
    // performs replacement without deleting the old save before the new one is
    // ready, and WRITE_THROUGH asks the system to flush the operation.
    return MoveFileExA(temporaryPath.c_str(), destinationPath.c_str(),
                       MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
    // POSIX rename atomically replaces the destination when both files are in
    // the same directory (which the .tmp suffix guarantees).
    return std::rename(temporaryPath.c_str(), destinationPath.c_str()) == 0;
#endif
}

bool SaveSystem::saveGame(const SaveData& data, const std::string& filePath) {
    const std::string resolvedPath = resolveSavePath(filePath);
    const std::string tmpPath = resolvedPath + ".tmp";

    std::ofstream out(tmpPath, std::ios::trunc);
    if (!out.is_open()) {
        std::cerr << "Warning: Failed to open save file for writing: " << filePath << std::endl;
        return false;
    }

    out << "version=1\n";
    out << "currentDay=" << data.currentDay << "\n";
    out << "wellRepaired=" << (data.wellRepaired ? 1 : 0) << "\n";
    out << "logsCollected=" << data.logsCollected << "\n";
    out << "flowersCollected=" << data.flowersCollected << "\n";
    out << "stonesCollected=" << data.stonesCollected << "\n";
    out << "toolFound=" << (data.toolFound ? 1 : 0) << "\n";
    out << "herbFound=" << (data.herbFound ? 1 : 0) << "\n";

    out.close();
    if (!out) {
        std::remove(tmpPath.c_str());
        return false;
    }

    if (!replaceSaveFile(tmpPath, resolvedPath)) {
        std::cerr << "Warning: Failed to replace save file: " << filePath << std::endl;
        std::remove(tmpPath.c_str());
        return false;
    }
    return true;
}

bool SaveSystem::loadGame(SaveData& data, const std::string& filePath) {
    std::ifstream file(resolveSavePath(filePath));
    if (!file.is_open()) return false;

    std::string line;
    while (std::getline(file, line)) {
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;

        std::string key = line.substr(0, eq);
        std::string val = line.substr(eq + 1);

        try {
            if (key == "currentDay") data.currentDay = std::stoi(val);
            else if (key == "wellRepaired") data.wellRepaired = (std::stoi(val) != 0);
            else if (key == "logsCollected") data.logsCollected = std::stoi(val);
            else if (key == "flowersCollected") data.flowersCollected = std::stoi(val);
            else if (key == "stonesCollected") data.stonesCollected = std::stoi(val);
            else if (key == "toolFound") data.toolFound = (std::stoi(val) != 0);
            else if (key == "herbFound") data.herbFound = (std::stoi(val) != 0);
        } catch (...) {
            // Ignore parsing errors on corrupted fields
        }
    }

    file.close();
    return true;
}

bool SaveSystem::hasSaveGame(const std::string& filePath) {
    std::ifstream file(resolveSavePath(filePath));
    return file.is_open();
}
