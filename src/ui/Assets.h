#pragma once
#include <SFML/Graphics.hpp>
#include <filesystem>
#include <string>
#include "SpriteIds.h"

// Assets.h: loads the picture and font files the window version needs, and finds one sprite
// inside the sprite sheet.
//
// The files are in the assets/ folder:
//   atlas.png  all 16x16 sprites in one image (a "sprite sheet" or atlas), made by tools/make_sprites.py
//   glow.png   a soft white circle, drawn with additive blending for torch and lantern light
//   font.ttf   body text font;  title.ttf  pixel font for titles
// Everything is loaded once at start-up and never inside the draw loop, because reading a file
// from disk every frame would make the game stutter.
//
// No data structure from src/ds is used here.

struct Assets {
    // sf::Texture = an image stored in graphics memory (fast to draw).
    // sf::Font    = a font file that SFML can turn into text.
    sf::Texture atlas, glow;
    sf::Font body, title;

    // Returns the rectangle of sprite number `id` inside atlas.png.
    // The atlas is a grid: ATLAS_COLUMNS sprites per row, each SPRITE_SIZE x SPRITE_SIZE pixels
    // (both constants come from the generated SpriteIds.h). So:
    //   column = id % ATLAS_COLUMNS,  row = id / ATLAS_COLUMNS   (integer division)
    // The Renderer gives this rectangle to sf::Sprite::setTextureRect to draw just that one sprite.
    // In SFML 3 an IntRect is built from {position}, {size}. Cost: O(1).
    sf::IntRect rect(int id) const {
        return sf::IntRect({ (id % ATLAS_COLUMNS) * SPRITE_SIZE, (id / ATLAS_COLUMNS) * SPRITE_SIZE },
                           { SPRITE_SIZE, SPRITE_SIZE });
    }

    // Looks for the assets folder next to the program, one level up (build/ -> project), or in the working directory.
    // Returns true if all four files loaded; otherwise fills `error` and returns false (main.cpp prints it and exits).
    // exeDir is the folder of the program, taken from argv[0] in main.cpp ("" if it was started by name only).
    bool load(const std::string& exeDir, std::string& error) {
        // Folders to try, in order. The first one that has all four files wins.
        const std::string dirs[] = { exeDir + "assets/", exeDir + "../assets/", "assets/", "../assets/" };
        for (const std::string& d : dirs) {
            if (!std::filesystem::exists(d + "atlas.png")) continue;      // skip folders that are not there
            // loadFromFile / openFromFile return false when the file is missing or broken.
            // (SFML 3 names: Texture::loadFromFile, Font::openFromFile.)
            if (!atlas.loadFromFile(d + "atlas.png")) continue;
            if (!glow.loadFromFile(d + "glow.png")) continue;
            if (!body.openFromFile(d + "font.ttf")) continue;
            if (!title.openFromFile(d + "title.ttf")) continue;
            glow.setSmooth(true);                     // smooth scaling: the light blob should look soft
            title.setSmooth(false);                   // keep the pixel font sharp
            return true;
        }
        error = "Could not find the assets folder (atlas.png, glow.png, font.ttf, title.ttf).\n"
                "Keep it next to the program or in the project folder.";
        return false;
    }
};
