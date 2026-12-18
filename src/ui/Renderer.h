#pragma once
#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>
#include "Assets.h"
#include "Effects.h"
#include "Text.h"

// ============================================================================
// Renderer.h - Module M14: draws the game with SFML 3
//
// The Renderer only READS the Game/World and draws it; it never changes the game
// rules. The only state it owns is visual (the Effects object: animations).
//
// Draw order of one frame (Renderer::draw), back to front:
//   1. clear the window
//   2. the dungeon: tiles -> floor items and chests -> creatures -> light glows
//      -> effects (arrows, hit sparks, floating numbers)
//   3. the HUD: health and XP bars, minimap, equipment slots, message log
//   4. overlays for the current screen (menu, pause, inventory, game over, ...)
//   5. window.display(): shows the finished picture (double buffering)
//
// Important SFML ideas used here:
//   sf::RenderWindow  - the window; window.draw(x) paints x into the hidden back buffer
//   sf::Texture       - a picture stored on the graphics card (our sprite atlas)
//   sf::Sprite        - one rectangle of a texture, with position, scale and colour
//   sf::RectangleShape- a coloured box (bars, panels)
//   sf::Text + sf::Font- text. Pixel art is scaled up without smoothing (nearest
//                        neighbour) so it stays sharp.
//   sf::BlendAdd      - blend mode that ADDS colour: used for glow and light.
//
// DSA: the drawing code walks the game's data structures - the linked lists of
//      enemies, chests and floor items, the message queue (log), the inventory
//      list and the AVL tree of high scores (via Leaderboard::top()).
// ============================================================================
class Renderer {
    sf::RenderWindow& window;
    Assets assets;
    Effects fx;
    sf::Sprite sprite;
    sf::RectangleShape box;
    sf::Texture miniTex;
    sf::Vector2f cam{ 0, 0 };          // camera centre in tiles
    float time = 0;
    int scale = 2;                     // screen pixels per art pixel
    float k = 1;                       // HUD scale (1 at 1024x768)
    std::string shotPath;
    long miniKey = -1;
    int miniW = 0, miniH = 0;

    // ------------------------------------------------------------ small helpers
    // Build a colour from float values, clamped to 0..255 (so brightness maths cannot overflow).
    static sf::Color rgb(float r, float g, float b, float a = 255.f) {
        auto c = [](float v) { return static_cast<std::uint8_t>(std::max(0.f, std::min(255.f, v))); };
        return sf::Color(c(r), c(g), c(b), c(a));
    }
    // A fixed "random-looking" number for a tile position. It gives each floor tile its own
    // variation (cracks, moss) that never changes between frames.
    static unsigned hash(int x, int y) {
        unsigned h = (unsigned)x * 73856093u ^ (unsigned)y * 19349663u;
        h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15;
        return h;
    }
    float D(float v) const { return v * k; }            // scale a HUD size with the window size
    float tilePx() const { return 16.f * scale; }       // one tile is 16 art pixels wide

    // Draw sprite number "id" of the atlas, centred on c, scaled by s (flip mirrors it left-right).
    void spr(int id, sf::Vector2f c, float s, sf::Color col = sf::Color::White, bool flip = false,
             float rot = 0, const sf::RenderStates& rs = sf::RenderStates::Default) {
        sprite.setTextureRect(assets.rect(id));
        sprite.setOrigin({ 8.f, 8.f });
        sprite.setPosition(c);
        sprite.setScale({ flip ? -s : s, s });
        sprite.setRotation(sf::degrees(rot));
        sprite.setColor(col);
        window.draw(sprite, rs);
    }
    // Same as spr() but with additive blending: the colours are added to what is already on screen (glow).
    void sprAdd(int id, sf::Vector2f c, float s, sf::Color col, bool flip = false, float rot = 0) {
        spr(id, c, s, col, flip, rot, sf::RenderStates(sf::BlendAdd));
    }
    // A soft round light (the glow.png texture) with the given radius in pixels, e.g. around a torch.
    void glow(sf::Vector2f c, float radius, sf::Color col) {
        sf::Sprite g(assets.glow);
        g.setOrigin({ 32.f, 32.f });
        g.setPosition(c);
        g.setScale({ radius / 32.f, radius / 32.f });
        g.setColor(col);
        window.draw(g, sf::RenderStates(sf::BlendAdd));
    }
    // Draw a filled rectangle. One shared RectangleShape is reused to avoid creating objects every call.
    void fill(float x, float y, float w, float h, sf::Color c) {
        box.setPosition({ x, y });
        box.setSize({ w, h });
        box.setFillColor(c);
        window.draw(box);
    }
    void panel(float x, float y, float w, float h, sf::Color border = sf::Color(120, 104, 170)) {
        float b = std::max(2.f, D(2));
        fill(x, y, w, h, sf::Color(8, 6, 14));
        fill(x + 1, y + 1, w - 2, h - 2, border);
        fill(x + b, y + b, w - 2 * b, h - 2 * b, sf::Color(16, 13, 28, 232));
        fill(x + b, y + b, w - 2 * b, std::max(1.f, D(2)), sf::Color(255, 255, 255, 16));
    }
    // align: 0 left, 1 centre, 2 right
    void text(const sf::Font& f, const std::string& s, float x, float y, unsigned size, sf::Color c,
              int align = 0, bool shadow = true) {
        sf::Text t(f, s, size);
        sf::FloatRect b = t.getLocalBounds();
        float ox = align == 0 ? 0.f : b.position.x + (align == 1 ? b.size.x * 0.5f : b.size.x);
        t.setOrigin({ ox, 0.f });
        if (shadow) {
            float o = std::max(1.f, std::floor(size / 12.f));
            t.setPosition({ x + o, y + o });
            t.setFillColor(sf::Color(0, 0, 0, (std::uint8_t)(c.a * 0.85f)));
            window.draw(t);
        }
        t.setPosition({ x, y });
        t.setFillColor(c);
        window.draw(t);
    }
    void heading(const std::string& s, float x, float y, unsigned size, sf::Color c, int align = 1) {
        text(assets.title, s, x, y, size, c, align);
    }
    unsigned pxSize(int multiple) const { return (unsigned)(8 * scale * multiple / 2); }   // sharp sizes for the pixel font

    sf::Color lightAt(sf::Vector2f tile, bool visible, float flick = 1.f) {
        if (!visible) return rgb(74, 78, 112);
        sf::Vector2f p = fx.vis(0, tile).pos;
        float d = std::hypot(tile.x - p.x, tile.y - p.y);
        float b = std::max(0.36f, std::min(1.0f, 1.18f - d / 8.4f)) * flick;
        return rgb(255 * b, 240 * b, 214 * b);
    }
    const Vis* playerVis() const {
        for (const Vis& v : fx.visuals) if (v.id == 0) return &v;
        return nullptr;
    }

    // ------------------------------------------------------------ world
    // Floor and wall tiles. Only the tiles inside the window are drawn. Tiles the player has
    // seen but cannot see right now are dimmed (fog of war); unseen tiles stay black.
    // Torches found on the way are collected in "torches" so drawLights() can add their glow.
    void drawTiles(const World& w, std::vector<sf::Vector3f>& torches) {
        const Grid& g = w.grid;
        sf::Vector2u sz = window.getSize();
        float T = tilePx();
        sf::Vector2f c0 = window.getView().getCenter();
        int x0 = std::max(0, (int)std::floor((c0.x - sz.x / 2.f) / T) - 1);
        int x1 = std::min(g.w - 1, (int)std::floor((c0.x + sz.x / 2.f) / T) + 1);
        int y0 = std::max(0, (int)std::floor((c0.y - sz.y / 2.f) / T) - 1);
        int y1 = std::min(g.h - 1, (int)std::floor((c0.y + sz.y / 2.f) / T) + 1);
        const Vis* pv = playerVis();
        sf::Vector2f pp = pv ? pv->pos : Effects::centre(w.player.pos);
        auto open = [&](int nx, int ny) { return g.inBounds(nx, ny) && g.at(nx, ny).seen && g.at(nx, ny).type != WALL; };

        for (int y = y0; y <= y1; y++)
            for (int x = x0; x <= x1; x++) {
                const Tile& t = g.at(x, y);
                if (!t.seen) continue;
                unsigned h = hash(x, y);
                sf::Vector2f c((x + 0.5f) * T, (y + 0.5f) * T);
                float d = std::hypot(x + 0.5f - pp.x, y + 0.5f - pp.y);
                float flick = 1.f + 0.05f * std::sin(time * 7.f + d * 0.8f + (h & 7));
                float b = t.visible ? std::max(0.36f, std::min(1.0f, 1.18f - d / 8.4f)) * flick : 0.f;
                sf::Color col = t.visible ? rgb(255 * b, 240 * b, 214 * b) : rgb(74, 78, 112);
                if (t.type == WALL) {
                    bool face = g.inBounds(x, y + 1) && g.at(x, y + 1).type != WALL;
                    if (face) {
                        spr(SPR_WALL_FACE0 + (int)(h % 3), c, (float)scale, col);
                        if (h % 11 == 0) {
                            spr(SPR_WALL_TORCH0 + (int)(((unsigned)(time * 7.f) + h) & 1u), c, (float)scale,
                                t.visible ? rgb(255, 255, 255) : rgb(120, 120, 140));
                            torches.push_back(sf::Vector3f(c.x, c.y - T * 0.15f, t.visible ? 1.f : 0.3f));
                        }
                    } else {
                        spr(SPR_WALL_TOP, c, (float)scale, col);
                        sf::Color rim = t.visible ? rgb(130 * b, 120 * b, 160 * b) : rgb(56, 58, 84);
                        float th = (float)scale;
                        if (open(x, y - 1)) fill(c.x - T / 2, c.y - T / 2, T, th, rim);
                        if (open(x - 1, y)) fill(c.x - T / 2, c.y - T / 2, th, T, rim);
                        if (open(x + 1, y)) fill(c.x + T / 2 - th, c.y - T / 2, th, T, rim);
                    }
                } else if (t.type == STAIRS) {
                    spr(SPR_STAIRS, c, (float)scale, col);
                } else {
                    unsigned r = (h >> 4) % 20;
                    int v = r < 12 ? 0 : r < 15 ? 1 : r < 18 ? 2 : 3;
                    spr(SPR_FLOOR0 + v, c, (float)scale, col, ((h >> 9) & 1u) != 0);
                }
            }
    }

    // Warm glow around every torch, the stairs and the player, drawn with additive blending.
    void drawLights(const World& w, const std::vector<sf::Vector3f>& torches) {
        float T = tilePx();
        const Grid& g = w.grid;
        for (const sf::Vector3f& t : torches)
            glow({ t.x, t.y }, T * 3.4f, rgb(255, 140, 60, (60 + 12 * std::sin(time * 9.f + t.x)) * t.z));
        for (int y = 0; y < g.h; y++)
            for (int x = 0; x < g.w; x++)
                if (g.at(x, y).type == STAIRS && g.at(x, y).seen)
                    glow({ (x + 0.5f) * T, (y + 0.5f) * T }, T * 2.2f,
                         rgb(255, 210, 80, (g.at(x, y).visible ? 70 : 28) + 20 * std::sin(time * 3.f)));
        const Vis* pv = playerVis();
        if (pv && w.player.alive)
            glow({ pv->pos.x * T, pv->pos.y * T }, T * 6.6f, rgb(255, 176, 96, 78 + 8 * std::sin(time * 11.f)));
    }

    // Chests and loose items. Walks the two linked lists (w.chests and w.floorItems).
    void drawObjects(const World& w) {
        const Grid& g = w.grid;
        float T = tilePx();
        for (const Decal& d : fx.decals) {
            const Tile& t = g.at(d.tile.x, d.tile.y);
            if (!t.seen) continue;
            spr(d.spr, { (d.tile.x + 0.5f) * T, (d.tile.y + 0.5f) * T }, (float)scale,
                t.visible ? sf::Color::White : rgb(110, 110, 140), d.flip);
        }
        for (ListNode<Chest>* n = w.chests.head; n; n = n->next) {
            const Tile& t = g.at(n->data.pos.x, n->data.pos.y);
            if (!t.seen) continue;
            sf::Vector2f c((n->data.pos.x + 0.5f) * T, (n->data.pos.y + 0.5f) * T);
            sf::Color col = t.visible ? lightAt({ n->data.pos.x + 0.5f, n->data.pos.y + 0.5f }, true) : rgb(86, 88, 124);
            spr(SPR_FX_SHADOW, c, (float)scale, col);
            spr(n->data.opened ? SPR_CHEST_OPEN : SPR_CHEST_CLOSED, c, (float)scale, col);
            if (!n->data.opened && t.visible)
                glow(c, T * 1.5f, rgb(255, 210, 90, 30 + 14 * std::sin(time * 4.f + n->data.pos.x)));
        }
        for (ListNode<FloorItem>* n = w.floorItems.head; n; n = n->next) {
            const Tile& t = g.at(n->data.pos.x, n->data.pos.y);
            if (!t.seen) continue;
            sf::Vector2f c((n->data.pos.x + 0.5f) * T, (n->data.pos.y + 0.5f) * T);
            sf::Color col = t.visible ? lightAt({ n->data.pos.x + 0.5f, n->data.pos.y + 0.5f }, true) : rgb(86, 88, 124);
            float bob = std::floor(1.5f + 1.5f * std::sin(time * 3.f + n->data.pos.x * 1.7f + n->data.pos.y)) * scale;
            spr(SPR_FX_SHADOW, c, scale * 0.8f, col);
            spr(itemSprite(n->data.stack.itemId), { c.x, c.y - bob - scale * 1.f }, scale * 0.85f, col);
            if (t.visible)
                glow({ c.x, c.y - bob }, T * 1.1f, rgb(255, 235, 150, 24 + 10 * std::sin(time * 5.f + n->data.pos.x)));
        }
    }

    // One creature (the player or an enemy) at its animated position, with hit flash and lunge.
    void drawCreature(int spriteId, int id, bool isPlayer, const Vis& v, sf::Color col, bool dead) {
        float T = tilePx();
        sf::Vector2f p = v.pos + Effects::lungeOffset(v);
        sf::Vector2f c(p.x * T, p.y * T);
        float bob = (((int)(time * 2.6f) + id) & 1) * (float)scale;
        if (dead) col = rgb(130, 60, 60);
        spr(SPR_FX_SHADOW, c, (float)scale, col);
        sf::Vector2f top(c.x, c.y - bob);
        spr(spriteId, top, (float)scale, col, v.face);
        if (v.flash > 0)
            sprAdd(spriteId, top, (float)scale, rgb(255, 255, 255, 230 * std::min(1.f, v.flash / 0.15f)), v.face);
        (void)isPlayer;
    }

    // The player and all living enemies. Walks the linked list of enemies; enemies on tiles
    // the player cannot see are skipped.
    void drawEntities(const Game& g) {
        const World& w = g.world;
        float T = tilePx();
        struct Ent { float y; const Enemy* e; };
        std::vector<Ent> list;
        for (ListNode<Enemy*>* n = w.enemies.head; n; n = n->next) {
            const Enemy* e = n->data;
            if (!e->alive || !w.grid.at(e->pos.x, e->pos.y).visible) continue;
            list.push_back({ fx.vis(e->id, Effects::centre(e->pos)).pos.y, e });
        }
        list.push_back({ fx.vis(0, Effects::centre(w.player.pos)).pos.y, nullptr });
        std::sort(list.begin(), list.end(), [](const Ent& a, const Ent& b) { return a.y < b.y; });

        for (const Ent& en : list) {
            if (!en.e) {
                const Vis& v = fx.vis(0, Effects::centre(w.player.pos));
                drawCreature(SPR_PLAYER, 0, true, v, lightAt(v.pos, true), !w.player.alive);
                continue;
            }
            const Enemy* e = en.e;
            const Vis& v = fx.vis(e->id, Effects::centre(e->pos));
            drawCreature(enemySprite(e->type), e->id, false, v, lightAt(v.pos, true), false);
            sf::Vector2f c(v.pos.x * T, v.pos.y * T);
            if (e->hp < e->maxHp || e->type == BOSS) {                 // health bar
                float bw = 12.f * scale, bh = 2.f * scale;
                float frac = std::max(0.f, (float)e->hp / e->maxHp);
                float bx = c.x - bw / 2, by = c.y - 10.f * scale;
                fill(bx - 1, by - 1, bw + 2, bh + 2, rgb(0, 0, 0, 200));
                fill(bx, by, bw * frac, bh, rgb(255 * (1.f - frac) + 60, 200 * frac + 30, 60));
            }
            if (v.alert > 0)
                text(assets.title, "!", c.x, c.y - 17.f * scale - std::sin(v.alert * 14.f) * scale, pxSize(2),
                     rgb(255, 80, 60), 1);
        }
    }

    // Arrows in flight, sparks and slashes, floating damage and pickup text (state lives in Effects).
    void drawEffects() {
        float T = tilePx();
        for (const Ghost& gh : fx.ghosts) {
            float a = 1.f - gh.age / 0.4f;
            spr(gh.spr, { gh.pos.x * T, gh.pos.y * T - gh.age * 12.f * scale }, scale * (1.f + 0.2f * gh.age), rgb(255, 120, 120, 200 * a), gh.flip);
        }
        for (const Projectile& p : fx.shots) {
            float f = std::min(1.f, p.age / p.dur);
            sf::Vector2f c((p.from.x + (p.to.x - p.from.x) * f) * T, (p.from.y + (p.to.y - p.from.y) * f) * T);
            float rot = std::atan2(p.to.y - p.from.y, p.to.x - p.from.x) * 57.29578f;
            spr(SPR_FX_ARROW, c, (float)scale, p.enemy ? rgb(255, 220, 200) : sf::Color::White, false, rot);
        }
        for (const Burst& b : fx.bursts) {
            float f = b.age / b.life;
            if (b.slash) spr(SPR_FX_SLASH0 + std::min(2, (int)(f * 3)), { b.pos.x * T, b.pos.y * T }, scale * 1.6f);
            else sprAdd(SPR_FX_SPARK, { b.pos.x * T, b.pos.y * T - f * 6.f * scale }, scale * (0.8f + f), rgb(255, 255, 255, 255 * (1.f - f)));
        }
        for (const FloatText& t : fx.texts) {
            float f = t.age / t.life;
            std::uint8_t a = (std::uint8_t)(255 * (f < 0.6f ? 1.f : (1.f - f) / 0.4f));
            sf::Color c = t.color; c.a = a;
            bool pixel = t.s[0] == '-' || t.s[0] == '+' || t.big;
            const sf::Font& font = pixel ? assets.title : assets.body;
            unsigned size = t.big ? pxSize(2) : pixel ? (unsigned)(8 * scale) : (unsigned)(7 * scale);
            text(font, t.s, t.pos.x * T, t.pos.y * T - f * 22.f * scale, size, c, 1);
        }
    }

    // After pressing F: tint the tiles an arrow could fly over in each of the four directions
    // (up to the bow range). A tile with an enemy turns red, and the arrow stops there.
    void drawAim(const Game& g) {
        const World& w = g.world;
        float T = tilePx();
        for (int d = 0; d < 4; d++)
            for (int s = 1; s <= Combat::BOW_RANGE; s++) {
                Position p{ w.player.pos.x + DX[d] * s, w.player.pos.y + DY[d] * s };
                if (!w.grid.walkable(p.x, p.y)) break;
                bool hit = w.enemyAt(p) != nullptr;
                fill(p.x * T + 2, p.y * T + 2, T - 4, T - 4, hit ? rgb(255, 70, 60, 120) : rgb(255, 220, 90, 46 + 10 * std::sin(time * 8.f)));
                if (hit) break;
            }
    }

    // The whole dungeon view in order: camera, tiles, objects, creatures, lights, effects.
    void drawWorld(const Game& g) {
        const World& w = g.world;
        sf::Vector2u sz = window.getSize();
        float T = tilePx();
        const Vis* pv = playerVis();
        sf::Vector2f target = pv ? pv->pos : Effects::centre(w.player.pos);
        if (fx.snapCamera) { cam = target; fx.snapCamera = false; }
        sf::Vector2f off(0, 0);
        if (fx.shake > 0) {
            float a = std::min(1.f, fx.shake / 0.2f) * 3.f * scale;
            off = { std::sin(time * 90.f) * a, std::cos(time * 77.f) * a };
        }
        sf::Vector2f centre(std::round(cam.x * T + off.x), std::round(cam.y * T + off.y));
        window.setView(sf::View(centre, sf::Vector2f(sz)));

        std::vector<sf::Vector3f> torches;
        drawTiles(w, torches);
        drawLights(w, torches);
        drawObjects(w);
        if (g.aiming && g.state == PLAYING) drawAim(g);
        drawEntities(g);
        drawEffects();
        window.setView(sf::View(sf::FloatRect({ 0.f, 0.f }, sf::Vector2f(sz))));
    }

    // ------------------------------------------------------------ HUD
    // Small map in the top right corner: one pixel per tile, written into a texture that is
    // only rebuilt when the explored area changes.
    void drawMinimap(const World& w, float x, float y, float& outW, float& outH) {
        const Grid& g = w.grid;
        int s = std::max(1, std::min((int)D(260) / g.w, (int)D(170) / g.h));
        long key = (long)w.floor * 1000003L + w.player.pos.y * g.w + w.player.pos.x + (long)w.player.turns * 7919L + w.seed;
        if (key != miniKey || miniW != g.w || miniH != g.h) {
            miniKey = key; miniW = g.w; miniH = g.h;
            sf::Image img(sf::Vector2u((unsigned)g.w, (unsigned)g.h), sf::Color::Transparent);
            for (int yy = 0; yy < g.h; yy++)
                for (int xx = 0; xx < g.w; xx++) {
                    const Tile& t = g.at(xx, yy);
                    if (!t.seen) continue;
                    sf::Color c = t.type == WALL ? rgb(52, 48, 74) : t.type == STAIRS ? rgb(255, 210, 60) : rgb(120, 112, 160);
                    if (t.type == FLOOR && t.visible) c = rgb(168, 158, 214);
                    img.setPixel({ (unsigned)xx, (unsigned)yy }, c);
                }
            for (ListNode<Chest>* n = w.chests.head; n; n = n->next)
                if (!n->data.opened && g.at(n->data.pos.x, n->data.pos.y).seen)
                    img.setPixel({ (unsigned)n->data.pos.x, (unsigned)n->data.pos.y }, rgb(255, 170, 40));
            for (ListNode<Enemy*>* n = w.enemies.head; n; n = n->next)
                if (n->data->alive && g.at(n->data->pos.x, n->data->pos.y).visible)
                    img.setPixel({ (unsigned)n->data->pos.x, (unsigned)n->data->pos.y }, rgb(255, 70, 60));
            img.setPixel({ (unsigned)w.player.pos.x, (unsigned)w.player.pos.y }, rgb(80, 230, 255));
            if (miniTex.resize(img.getSize())) miniTex.update(img);
        }
        outW = (float)g.w * s; outH = (float)g.h * s;
        sf::Sprite m(miniTex);
        m.setPosition({ x, y });
        m.setScale({ (float)s, (float)s });
        window.draw(m);
        // blinking marker so the player is easy to find
        if (((int)(time * 3)) & 1)
            fill(x + w.player.pos.x * s - 1, y + w.player.pos.y * s - 1, (float)s + 2, (float)s + 2, rgb(255, 255, 255, 220));
    }

    void bar(float x, float y, float w, float h, float frac, sf::Color fillc, sf::Color back) {
        fill(x - 2, y - 2, w + 4, h + 4, rgb(0, 0, 0, 230));
        fill(x, y, w, h, back);
        fill(x, y, w * std::max(0.f, std::min(1.f, frac)), h, fillc);
        fill(x, y, w * std::max(0.f, std::min(1.f, frac)), std::max(1.f, h / 4), rgb(255, 255, 255, 60));
    }
    void icon(int id, float cx, float cy, float s) { spr(id, { cx, cy }, s); }

    // Health and XP bars, level, coins, arrows, floor title, equipment slots and the message log
    // (the log is a queue: it is drawn from the oldest message to the newest).
    void drawHud(const Game& g) {
        const World& w = g.world;
        const Player& p = w.player;
        sf::Vector2u sz = window.getSize();
        float W = (float)sz.x, H = (float)sz.y;
        float is = D(2);                                              // icon scale

        // status
        panel(D(8), D(8), D(352), D(104));
        icon(SPR_ICON_HEART, D(34), D(34), is * 1.1f);
        float frac = (float)p.hp / p.maxHp;
        bar(D(60), D(22), D(280), D(24), frac, frac > 0.5f ? rgb(200, 52, 52) : frac > 0.25f ? rgb(220, 120, 40) : rgb(255, 50, 50), rgb(60, 18, 24));
        text(assets.title, std::to_string(p.hp) + "/" + std::to_string(p.maxHp), D(200), D(27), (unsigned)D(16), sf::Color::White, 1);
        icon(SPR_ICON_STAR, D(34), D(66), is * 0.9f);
        bar(D(60), D(58), D(280), D(12), (float)p.xp / Player::xpFor(p.level), rgb(240, 190, 60), rgb(48, 38, 18));
        text(assets.title, "LV " + std::to_string(p.level), D(60), D(76), (unsigned)D(16), rgb(255, 220, 120));
        icon(SPR_ITEM_COINS, D(196), D(86), is * 0.9f);
        text(assets.title, std::to_string(p.coins), D(214), D(78), (unsigned)D(16), rgb(255, 224, 110));
        icon(SPR_ITEM_ARROWS, D(284), D(86), is * 0.9f);
        text(assets.title, std::to_string(p.inv.count(ARROWS)), D(302), D(78), (unsigned)D(16), rgb(214, 226, 255));

        // floor label
        heading("FLOOR " + std::to_string(w.floor) + "/" + std::to_string(FINAL_FLOOR), W / 2, D(10), (unsigned)D(24), rgb(240, 232, 255));
        text(assets.body, std::string(difficultyName(w.difficulty)) + "   score " + std::to_string(w.score()) + "   [H] help", W / 2, D(42),
             (unsigned)D(14), rgb(170, 160, 200), 1);

        // minimap
        float mw = 0, mh = 0;
        int s = std::max(1, std::min((int)D(260) / std::max(1, w.grid.w), (int)D(170) / std::max(1, w.grid.h)));
        float pw = w.grid.w * s + D(16), ph = w.grid.h * s + D(16);
        panel(W - pw - D(8), D(8), pw, ph);
        drawMinimap(w, W - pw - D(8) + D(8), D(16), mw, mh);

        // message log
        int logLines = std::max(3, w.log.size());
        float lw = std::min(W * 0.58f, D(640)), lh = D(21.f * logLines + 22);
        panel(D(8), H - lh - D(8), lw, lh);
        for (int i = 0; i < w.log.size(); i++) {
            sf::Color c;
            switch (w.log.kindAt(i)) {
            case LOG_GOOD: c = rgb(140, 235, 150); break;
            case LOG_BAD: c = rgb(255, 128, 116); break;
            case LOG_LOOT: c = rgb(255, 224, 110); break;
            case LOG_SPECIAL: c = rgb(150, 205, 255); break;
            default: c = rgb(214, 212, 226);
            }
            float age = w.log.size() > 1 ? (float)i / (w.log.size() - 1) : 1.f;
            c.a = (std::uint8_t)(120 + 135 * age);
            text(assets.body, w.log.at(i), D(22), H - lh - D(8) + D(12) + D(21) * i, (unsigned)D(16), c, 0, false);
        }

        // equipment
        float ex = W - D(8) - D(214), ey = H - D(8) - D(94);
        panel(ex, ey, D(214), D(94));
        int ids[3] = { p.weaponId, p.bowId, p.armorId };
        const char* names[3] = { "WEAPON", "BOW", "ARMOR" };
        for (int i = 0; i < 3; i++) {
            float sx = ex + D(12) + i * D(66);
            fill(sx, ey + D(26), D(56), D(56), rgb(30, 25, 50));
            fill(sx + 2, ey + D(26) + 2, D(56) - 4, D(56) - 4, rgb(12, 10, 22));
            text(assets.body, names[i], sx + D(28), ey + D(8), (unsigned)D(12), rgb(160, 150, 190), 1, false);
            if (ids[i] != NO_ITEM) {
                icon(itemSprite(ids[i]), sx + D(28), ey + D(50), is * 1.5f);
                text(assets.body, "+" + std::to_string(Player::bonusOf(ids[i])), sx + D(52), ey + D(66), (unsigned)D(13), rgb(255, 230, 140), 2);
            }
        }
        // prompts
        if (g.aiming)
            heading("AIM: PRESS A DIRECTION", W / 2, H * 0.12f, (unsigned)D(16), rgb(255, 220, 90));
        else if (w.grid.at(p.pos.x, p.pos.y).type == STAIRS)
            heading("PRESS E TO DESCEND", W / 2, H * 0.12f, (unsigned)D(16), rgb(255, 220, 90));
        if (p.hp * 4 < p.maxHp && ((int)(time * 2)) & 1)
            fill(0, 0, W, H, rgb(200, 0, 0, 22));
        if (g.debug) drawDebug(g);
    }

    // F1 view: tiles explored by the last enemy BFS and the contents of the turn heap.
    void drawDebug(const Game& g) {
        const World& w = g.world;
        float W = (float)window.getSize().x;
        float x = W - D(280), y = D(200);
        panel(x, y, D(272), D(330), rgb(70, 140, 200));
        float ly = y + D(12);
        auto line = [&](const std::string& s) { text(assets.body, s, x + D(14), ly, (unsigned)D(14), rgb(190, 230, 255), 0, false); ly += D(18); };
        line("DEBUG (F1)");
        line("seed " + std::to_string(w.seed));
        line("time " + std::to_string(w.turns.currentTime));
        line("BFS tiles explored " + std::to_string(w.debugExplored.size()));
        line("heap size " + std::to_string(w.turns.queue().size()) + "  (time / id)");
        int shown = 0;
        for (const TurnEvent& e : w.turns.queue().contents()) {
            if (shown++ == 12) break;
            line("  " + std::to_string(e.time) + " / #" + std::to_string(e.id));
        }
    }

    // ------------------------------------------------------------ screens
    void dim(int a) { sf::Vector2u s = window.getSize(); fill(0, 0, (float)s.x, (float)s.y, rgb(4, 2, 10, (float)a)); }

    void drawBackdrop(bool showCast = true) {
        sf::Vector2u sz = window.getSize();
        float W = (float)sz.x, H = (float)sz.y;
        float s = std::max(3.f, std::floor(H / 192.f)) ;               // chunky tiles
        float T = 16.f * s;
        int cols = (int)std::ceil(W / T) + 1, rows = (int)std::ceil(H / T) + 1;
        int wallRows = std::max(3, (int)(H * 0.30f / T));
        for (int y = 0; y < rows; y++)
            for (int x = 0; x < cols; x++) {
                unsigned h = hash(x, y);
                sf::Vector2f c((x + 0.5f) * T, (y + 0.5f) * T);
                float fall = y > wallRows ? std::max(0.35f, 1.f - (y - wallRows) * 0.06f) : 1.f;
                sf::Color col = rgb(215 * fall, 200 * fall, 190 * fall);
                if (y < wallRows - 1) spr(SPR_WALL_TOP, c, s, col);
                else if (y == wallRows - 1) spr(SPR_WALL_FACE0 + (int)(h % 3), c, s, col);
                else spr(SPR_FLOOR0 + (int)((h >> 4) % 20 < 14 ? 0 : (h >> 4) % 4), c, s, col, (h >> 9) & 1u);
            }
        for (int x = 2; x < cols; x += 6) {
            sf::Vector2f c((x + 0.5f) * T, (wallRows - 0.5f) * T);
            spr(SPR_WALL_TORCH0 + (((int)(time * 7.f)) & 1), c, s);
            glow({ c.x, c.y }, T * 4.5f, rgb(255, 140, 60, 80 + 16 * std::sin(time * 9.f + x)));
        }
        float floorY = H * 0.62f;
        struct Cast { int spr; float x, scale; bool flip; };
        Cast cast[] = { { SPR_PLAYER, 0.22f, 9, false }, { SPR_GOBLIN, 0.50f, 6, true }, { SPR_ARCHER, 0.63f, 6, true },
                        { SPR_ORC, 0.77f, 7, true }, { SPR_BOSS, 0.91f, 9, true } };
        for (int i = 0; i < 5 && showCast; i++) {
            float sc = cast[i].scale * (H / 768.f);
            sc = std::max(3.f, std::floor(sc));
            float bob = (((int)(time * 2.2f + i)) & 1) * sc;
            sf::Vector2f c(W * cast[i].x, floorY - 8 * sc);
            spr(SPR_FX_SHADOW, { c.x, c.y }, sc, rgb(255, 255, 255, 200));
            spr(cast[i].spr, { c.x, c.y - bob }, sc, rgb(255, 235, 215), cast[i].flip);
        }
        if (showCast) glow({ W * 0.22f, floorY - 70 * (H / 768.f) }, T * 7.f, rgb(255, 170, 90, 70));
        dim(70);
    }

    void drawTitle(float W, float H) {
        float y = H * 0.07f;
        unsigned big = (unsigned)(std::max(2.f, std::floor(H / 768.f * 6.f)) * 8.f);
        heading("DUNGEON", W / 2 + 4, y + 4, big, rgb(0, 0, 0, 200));
        heading("DUNGEON", W / 2, y, big, rgb(255, 214, 90));
        heading("CRAWLER", W / 2 + 4, y + big * 1.25f + 4, big, rgb(0, 0, 0, 200));
        heading("CRAWLER", W / 2, y + big * 1.25f, big, rgb(230, 70, 60));
    }

    void menuList(const std::vector<std::string>& items, int cursor, float cx, float y0, float step, unsigned size) {
        for (int i = 0; i < (int)items.size(); i++) {
            bool sel = i == cursor;
            std::string label = (sel ? "> " : "  ") + items[i] + (sel ? " <" : "  ");
            heading(label, cx, y0 + i * step, size, sel ? rgb(255, 224, 100) : rgb(200, 196, 220));
        }
    }

    void drawMenu(const Game& g) {
        float W = (float)window.getSize().x, H = (float)window.getSize().y;
        drawBackdrop();
        drawTitle(W, H);
        menuList({ "NEW GAME", "LEADERBOARD", "QUIT" }, g.cursor, W / 2, H * 0.70f, D(46), (unsigned)D(24));
        text(assets.body, "Arrows/WASD move    F shoot    I inventory    E stairs    U undo    H help",
             W / 2, H - D(34), (unsigned)D(15), rgb(190, 184, 214), 1);
    }

    void drawDifficulty(const Game& g) {
        float W = (float)window.getSize().x, H = (float)window.getSize().y;
        drawBackdrop(false);
        heading("CHOOSE DIFFICULTY", W / 2, H * 0.08f, (unsigned)D(32), rgb(255, 214, 90));
        const char* blurbs[3] = { "A gentler walk", "The intended game", "Dangerous. Very." };
        float cw = std::min(D(290), (W - D(80)) / 3), ch = D(330), gap = D(24);
        float x0 = W / 2 - (3 * cw + 2 * gap) / 2, y0 = H * 0.24f;
        for (int i = 0; i < 3; i++) {
            const DifficultyConfig& c = difficultyConfig((Difficulty)i);
            bool sel = g.cursor == i;
            float x = x0 + i * (cw + gap), y = y0 - (sel ? D(10) : 0);
            panel(x, y, cw, ch, sel ? rgb(255, 214, 90) : rgb(86, 76, 128));
            heading(difficultyName((Difficulty)i), x + cw / 2, y + D(22), (unsigned)D(24), sel ? rgb(255, 224, 110) : rgb(210, 206, 230));
            text(assets.body, blurbs[i], x + cw / 2, y + D(62), (unsigned)D(15), rgb(170, 164, 200), 1, false);
            char buf[64];
            float ly = y + D(100);
            auto row = [&](const char* label, const std::string& val) {
                text(assets.body, label, x + D(22), ly, (unsigned)D(15), rgb(190, 184, 214), 0, false);
                text(assets.body, val, x + cw - D(22), ly, (unsigned)D(15), sel ? rgb(255, 255, 255) : rgb(210, 206, 226), 2, false);
                ly += D(26);
            };
            std::snprintf(buf, sizeof buf, "x%.2f", c.enemyHp); row("Enemy HP", buf);
            std::snprintf(buf, sizeof buf, "x%.2f", c.enemyDamage); row("Enemy damage", buf);
            std::snprintf(buf, sizeof buf, "x%.2f", c.enemyCount); row("Enemy count", buf);
            std::snprintf(buf, sizeof buf, "x%.1f", c.dropRate); row("Loot drops", buf);
            row("Start HP", std::to_string(c.startHp));
            row("Start arrows", std::to_string(c.startArrows));
            std::snprintf(buf, sizeof buf, "x%.1f", c.scoreMultiplier); row("Score", buf);
        }
        text(assets.body, "Left/Right choose    Enter start    Esc back", W / 2, H - D(40), (unsigned)D(15), rgb(190, 184, 214), 1);
    }

    // Top 10 scores. g.board.top() reads the AVL tree from the best score downwards.
    void drawLeaderboard(const Game& g) {
        float W = (float)window.getSize().x, H = (float)window.getSize().y;
        drawBackdrop(false);
        float pw = std::min(W - D(40), D(700)), px = W / 2 - pw / 2, py = H * 0.1f, ph = D(60 + 10 * 34 + 70);
        panel(px, py, pw, ph);
        heading("TOP 10", W / 2, py + D(20), (unsigned)D(32), rgb(255, 214, 90));
        std::vector<ScoreEntry> top = g.board.top();
        float y = py + D(84);
        text(assets.body, "NAME", px + D(70), y - D(4), (unsigned)D(13), rgb(150, 144, 180), 0, false);
        text(assets.body, "SCORE", px + pw - D(250), y - D(4), (unsigned)D(13), rgb(150, 144, 180), 2, false);
        text(assets.body, "MODE", px + pw - D(150), y - D(4), (unsigned)D(13), rgb(150, 144, 180), 0, false);
        text(assets.body, "FLOOR", px + pw - D(30), y - D(4), (unsigned)D(13), rgb(150, 144, 180), 2, false);
        y += D(22);
        if (top.empty()) text(assets.body, "No scores yet. Go and make some.", W / 2, y + D(40), (unsigned)D(18), rgb(200, 196, 220), 1);
        for (size_t i = 0; i < top.size(); i++) {
            const ScoreEntry& e = top[i];
            sf::Color c = i == 0 ? rgb(255, 214, 90) : i < 3 ? rgb(230, 230, 250) : rgb(200, 196, 220);
            if (i < 3) icon(SPR_ICON_STAR, px + D(40), y + D(12), D(1.5f));
            heading(std::to_string(i + 1), px + D(30), y + D(4), (unsigned)D(16), c, 2);
            text(assets.body, e.name, px + D(70), y, (unsigned)D(18), c, 0, false);
            text(assets.body, std::to_string(e.score), px + pw - D(250), y, (unsigned)D(18), c, 2, false);
            text(assets.body, e.difficulty, px + pw - D(150), y, (unsigned)D(18), c, 0, false);
            text(assets.body, std::to_string(e.floor), px + pw - D(30), y, (unsigned)D(18), c, 2, false);
            y += D(34);
        }
        text(assets.body, "Press Enter", W / 2, py + ph - D(36), (unsigned)D(15), rgb(190, 184, 214), 1);
    }

    void drawCentrePanel(float w, float h, float& x, float& y) {
        sf::Vector2u sz = window.getSize();
        x = sz.x / 2.f - w / 2; y = sz.y / 2.f - h / 2;
        panel(x, y, w, h);
    }

    void drawPause(const Game& g) {
        float W = (float)window.getSize().x;
        dim(150);
        float x, y;
        drawCentrePanel(D(420), D(250), x, y);
        heading("PAUSED", W / 2, y + D(26), (unsigned)D(32), rgb(255, 214, 90));
        menuList({ "RESUME", "CONTROLS", "ABANDON RUN" }, g.cursor, W / 2, y + D(100), D(40), (unsigned)D(16));
    }

    void drawHelp() {
        float W = (float)window.getSize().x;
        dim(190);
        std::vector<std::string> lines = helpLines();
        float x, y;
        drawCentrePanel(D(780), D(60 + 28 * (float)lines.size()), x, y);
        for (size_t i = 0; i < lines.size(); i++) {
            if (i == 0) heading(lines[i], W / 2, y + D(22), (unsigned)D(24), rgb(255, 214, 90));
            else text(assets.body, lines[i], x + D(36), y + D(36) + D(28) * i, (unsigned)D(17), rgb(222, 218, 240), 0, false);
        }
    }

    void drawGameOver(const Game& g) {
        const World& w = g.world;
        float W = (float)window.getSize().x;
        dim(170);
        float x, y;
        drawCentrePanel(D(560), D(420), x, y);
        heading(w.won ? "VICTORY!" : "GAME OVER", W / 2, y + D(26), (unsigned)D(40), w.won ? rgb(255, 214, 90) : rgb(235, 70, 60));
        icon(w.won ? SPR_ICON_STAR : SPR_ICON_SKULL, W / 2, y + D(120), D(5));
        const Player& p = w.player;
        struct Row { const char* k; std::string v; };
        Row rows[] = { { "Reached floor", std::to_string(w.floor) + " / " + std::to_string(FINAL_FLOOR) },
                       { "Level", std::to_string(p.level) }, { "Enemies slain", std::to_string(p.kills) },
                       { "Coins", std::to_string(p.coins) }, { "Turns taken", std::to_string(p.turns) } };
        float ly = y + D(170);
        for (const Row& r : rows) {
            text(assets.body, r.k, x + D(70), ly, (unsigned)D(18), rgb(190, 184, 214), 0, false);
            text(assets.body, r.v, x + D(490), ly, (unsigned)D(18), sf::Color::White, 2, false);
            ly += D(28);
        }
        heading("SCORE " + std::to_string(w.score()), W / 2, y + D(330), (unsigned)D(24), rgb(255, 224, 110));
        text(assets.body, "Press Enter", W / 2, y + D(382), (unsigned)D(15), rgb(190, 184, 214), 1);
    }

    void drawNameEntry(const Game& g) {
        float W = (float)window.getSize().x;
        dim(170);
        float x, y;
        drawCentrePanel(D(560), D(280), x, y);
        heading("NEW HIGH SCORE!", W / 2, y + D(26), (unsigned)D(24), rgb(255, 214, 90));
        heading(std::to_string(g.world.score()), W / 2, y + D(76), (unsigned)D(32), sf::Color::White);
        text(assets.body, "Enter your name", W / 2, y + D(132), (unsigned)D(16), rgb(190, 184, 214), 1);
        fill(x + D(110), y + D(160), D(340), D(44), rgb(60, 52, 100));
        fill(x + D(112), y + D(162), D(336), D(40), rgb(10, 8, 20));
        std::string shown = g.nameBuffer + (((int)(time * 2)) & 1 ? "_" : " ");
        heading(shown, x + D(130), y + D(172), (unsigned)D(16), sf::Color::White, 0);
        text(assets.body, "Press Enter to save", W / 2, y + D(230), (unsigned)D(15), rgb(190, 184, 214), 1);
    }

    // Inventory grid (5 columns) with a detail panel for the selected item.
    // The inventory is a linked list; slot(i) walks to the i-th node.
    void drawInventory(const Game& g) {
        const World& w = g.world;
        const Player& p = w.player;
        float W = (float)window.getSize().x, H = (float)window.getSize().y;
        dim(190);
        float pw = std::min(W - D(30), D(900)), ph = std::min(H - D(30), D(620));
        float x = W / 2 - pw / 2, y = H / 2 - ph / 2;
        panel(x, y, pw, ph);
        heading("INVENTORY", x + pw / 2, y + D(18), (unsigned)D(24), rgb(255, 214, 90));

        // equipment
        const char* names[3] = { "WEAPON", "BOW", "ARMOR" };
        int ids[3] = { p.weaponId, p.bowId, p.armorId };
        for (int i = 0; i < 3; i++) {
            float sx = x + D(24) + i * D(118), sy = y + D(66);
            fill(sx, sy, D(108), D(100), rgb(30, 25, 50));
            fill(sx + 2, sy + 2, D(104), D(96), rgb(12, 10, 22));
            text(assets.body, names[i], sx + D(54), sy + D(6), (unsigned)D(12), rgb(160, 150, 190), 1, false);
            if (ids[i] != NO_ITEM) {
                icon(itemSprite(ids[i]), sx + D(54), sy + D(48), D(3));
                const ItemInfo* info = items().find(ids[i]);
                text(assets.body, info->name, sx + D(54), sy + D(76), (unsigned)D(12), rgb(235, 230, 250), 1, false);
            } else text(assets.body, "none", sx + D(54), sy + D(44), (unsigned)D(14), rgb(120, 114, 150), 1, false);
        }
        // stats
        float sx = x + D(24), sy = y + D(184);
        text(assets.body, "Level " + std::to_string(p.level) + "    HP " + std::to_string(p.hp) + "/" + std::to_string(p.maxHp),
             sx, sy, (unsigned)D(15), rgb(214, 210, 232), 0, false);
        text(assets.body, "Attack " + std::to_string(p.attack + p.weaponBonus()) + "    Defense " + std::to_string(p.armorBonus())
             + "    Speed " + std::to_string(p.speed), sx, sy + D(24), (unsigned)D(15), rgb(214, 210, 232), 0, false);
        text(assets.body, "Slots " + std::to_string(p.inv.slots()) + " / " + std::to_string(Inventory::MAX_SLOTS)
             + "    Coins " + std::to_string(p.coins), sx, sy + D(48), (unsigned)D(15), rgb(255, 224, 110), 0, false);

        // grid
        const int C = Game::INV_COLUMNS;
        float cell = D(72), gx = x + D(24), gy = y + D(272);
        for (int i = 0; i < Inventory::MAX_SLOTS; i++) {
            float cx = gx + (i % C) * (cell + D(8)), cy = gy + (i / C) * (cell + D(8));
            bool sel = i == g.cursor && i < p.inv.slots();
            fill(cx, cy, cell, cell, sel ? rgb(255, 214, 90) : rgb(46, 40, 78));
            fill(cx + 2, cy + 2, cell - 4, cell - 4, sel ? rgb(48, 40, 70) : rgb(14, 12, 26));
            if (i < p.inv.slots()) {
                const ItemStack& s = p.inv.slot(i);
                icon(itemSprite(s.itemId), cx + cell / 2, cy + cell / 2 - D(4), D(3));
                if (s.qty > 1) text(assets.body, "x" + std::to_string(s.qty), cx + cell - D(5), cy + cell - D(20), (unsigned)D(14), sf::Color::White, 2);
            }
        }

        // details
        float dx = x + D(24) + C * (cell + D(8)) + D(16), dw = x + pw - D(24) - dx;
        float dy = y + D(66);
        fill(dx, dy, dw, ph - D(66) - D(60), rgb(30, 25, 50));
        fill(dx + 2, dy + 2, dw - 4, ph - D(66) - D(60) - 4, rgb(12, 10, 22));
        if (p.inv.slots() == 0) {
            text(assets.body, "Your pack is empty.", dx + dw / 2, dy + D(40), (unsigned)D(16), rgb(150, 144, 180), 1, false);
        } else {
            const ItemStack& s = p.inv.slot(std::min(g.cursor, p.inv.slots() - 1));
            const ItemInfo* info = items().find(s.itemId);
            icon(itemSprite(s.itemId), dx + dw / 2, dy + D(70), D(6));
            heading(info->name, dx + dw / 2, dy + D(130), (unsigned)D(16), rgb(255, 224, 110));
            text(assets.body, itemSummary(*info), dx + dw / 2, dy + D(162), (unsigned)D(15), rgb(214, 210, 232), 1, false);
            text(assets.body, "Value " + std::to_string(info->value) + "    Carrying " + std::to_string(s.qty), dx + dw / 2, dy + D(188),
                 (unsigned)D(14), rgb(170, 164, 200), 1, false);
            std::string hint;
            sf::Color hc = rgb(150, 235, 160);
            if (info->type == MELEE || info->type == ARMOR || info->type == RANGED) {
                int cur = info->type == MELEE ? p.weaponBonus() : info->type == ARMOR ? p.armorBonus() : Player::bonusOf(p.bowId);
                int diff = info->bonus - cur;
                hint = diff > 0 ? "Better than equipped (+" + std::to_string(diff) + ")" : diff < 0 ? "Worse than equipped (" + std::to_string(diff) + ")" : "Same as equipped";
                if (diff <= 0) hc = diff < 0 ? rgb(255, 128, 116) : rgb(200, 196, 220);
                hint += "\n[Enter] equip";
            } else if (info->type == CONSUMABLE) hint = "[Enter] use  (heals " + std::to_string((int)(info->bonus * w.cfg().healStrength + 0.5f)) + ")";
            else if (info->type == AMMO) hint = "Press F then a direction to shoot";
            text(assets.body, hint, dx + dw / 2, dy + D(222), (unsigned)D(14), hc, 1, false);
        }
        text(assets.body, "Arrows move   Enter use/equip   X drop   1/2/3 sort   I close",
             x + pw / 2, y + ph - D(40), (unsigned)D(14), rgb(190, 184, 214), 1, false);
    }

public:
    explicit Renderer(sf::RenderWindow& win) : window(win), sprite(assets.atlas) {}

    bool init(const std::string& exeDir, std::string& error) {
        if (!assets.load(exeDir, error)) return false;
        return miniTex.resize({ 1, 1 });
    }
    sf::Image iconImage() const {                      // the hero sprite, used as the window icon
        sf::Image atlas = assets.atlas.copyToImage();
        sf::Image icon(sf::Vector2u(16, 16), sf::Color::Transparent);
        sf::IntRect r = assets.rect(SPR_PLAYER);
        for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++)
            icon.setPixel({ (unsigned)x, (unsigned)y }, atlas.getPixel({ (unsigned)(r.position.x + x), (unsigned)(r.position.y + y) }));
        return icon;
    }
    void requestScreenshot(const std::string& path) { shotPath = path; }

    // Called once per frame by main.cpp: updates the animations, then draws the screen that
    // matches the current game state, then window.display().
    void draw(const Game& g, float dt) {
        dt = std::min(dt, 0.1f);
        time += dt;
        sf::Vector2u sz = window.getSize();
        scale = sz.y >= 1300 ? 4 : sz.y >= 640 ? 3 : 2;               // art pixels -> screen pixels
        k = sz.y >= 1300 ? 2.f : sz.y >= 1000 ? 1.5f : 1.f;               // HUD size (1 at 1024x768)

        fx.consume(g.world);
        fx.update(g.world, dt);
        if (g.state == PLAYING || g.state == PAUSED || g.state == INVENTORY || g.state == GAME_OVER || g.state == NAME_ENTRY) {
            // camera follows the player smoothly
            const Vis* pv = playerVis();
            if (pv) cam += (pv->pos - cam) * std::min(1.f, dt * 9.f);
        }

        window.clear(sf::Color(10, 8, 16));
        switch (g.state) {
        case MENU: drawMenu(g); break;
        case DIFFICULTY: drawDifficulty(g); break;
        case LEADERBOARD: drawLeaderboard(g); break;
        case QUIT: break;                              // no world to draw: the loop exits right after this frame
        default:
            drawWorld(g);
            drawHud(g);
            if (g.state == PAUSED) drawPause(g);
            else if (g.state == INVENTORY) drawInventory(g);
            else if (g.state == GAME_OVER) drawGameOver(g);
            else if (g.state == NAME_ENTRY) drawNameEntry(g);
            break;
        }
        if (g.showHelp) drawHelp();

        if (!shotPath.empty()) {                       // F12: capture before the buffer is shown
            sf::Texture t;
            if (t.resize(window.getSize())) {
                t.update(window);
                if (!t.copyToImage().saveToFile(shotPath)) std::fprintf(stderr, "could not save %s\n", shotPath.c_str());
            }
            shotPath.clear();
        }
        window.display();
    }
};
