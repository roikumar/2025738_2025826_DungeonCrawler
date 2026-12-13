#pragma once
// ============================================================================
// Assets.h - loads the font file the window version needs
//
// The font lives in the assets/ folder. It is loaded once at start-up and never
// inside the draw loop, because reading a file from disk every frame would make
// the game stutter.
// ============================================================================
#include <SFML/Graphics.hpp>
#include <filesystem>
#include <string>

struct Assets {
    sf::Font font;                       // sf::Font = a font file that SFML can turn into text

    // Looks for assets/font.ttf next to the program, one level up (build/ -> project folder),
    // or in the working directory. Returns false and fills `error` if it is not found.
    // exeDir is the folder of the program, taken from argv[0] in main.cpp ("" if started by name only).
    bool load(const std::string& exeDir, std::string& error) {
        const std::string dirs[] = { exeDir + "assets/", exeDir + "../assets/", "assets/", "../assets/" };
        for (const std::string& d : dirs) {
            if (!std::filesystem::exists(d + "font.ttf")) continue;       // skip folders that are not there
            if (font.openFromFile(d + "font.ttf")) return true;           // SFML 3: Font::openFromFile
        }
        error = "Could not find assets/font.ttf. Keep the assets folder next to the program or in the project folder.";
        return false;
    }
};
