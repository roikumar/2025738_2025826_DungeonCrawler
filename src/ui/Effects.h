#pragma once
#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include "SpriteIds.h"
#include "../systems/World.h"

// ============================================================================
// Effects.h - visual-only animation state for the SFML window version
//
// The game rules never wait for animations: a hit has already happened in the
// World when the number floats up. Every frame the Effects class
//   1. consume(): reads the NEW entries of World::fx (events written by the rules)
//   2. update():  moves everything forward by dt seconds (smooth walking, arrows
//                 flying, numbers rising, screen shake fading)
// and the Renderer then draws the result. Effects never changes the World.
//
// DSA: std::vector lists of short-lived objects. Finished effects are removed
//      with erase/remove_if. Entries are matched to the world by serial number
//      (lastSerial) so no event is shown twice.
// ============================================================================

// Which sprite to draw for an enemy type / an item id.
inline int enemySprite(int type) {
    return type == GOBLIN ? SPR_GOBLIN : type == ARCHER ? SPR_ARCHER : type == ORC ? SPR_ORC : SPR_BOSS;
}
inline int itemSprite(int id) {
    switch (id) {
    case COINS: return SPR_ITEM_COINS;
    case RUSTY_SWORD: return SPR_ITEM_RUSTY_SWORD;   case IRON_SWORD: return SPR_ITEM_IRON_SWORD;
    case STEEL_SWORD: return SPR_ITEM_STEEL_SWORD;   case LEGENDARY_BLADE: return SPR_ITEM_LEGENDARY_BLADE;
    case SHORT_BOW: return SPR_ITEM_SHORT_BOW;       case ARROWS: return SPR_ITEM_ARROWS;
    case FOOD: return SPR_ITEM_FOOD;                 case POTION: return SPR_ITEM_POTION;
    case LEATHER: return SPR_ITEM_LEATHER;           case CHAINMAIL: return SPR_ITEM_CHAINMAIL;
    case PLATE: return SPR_ITEM_PLATE;               case TORCH: return SPR_ITEM_TORCH;
    default: return SPR_ITEM_COINS;
    }
}

struct FloatText { std::string s; sf::Vector2f pos; float age = 0, life = 1.1f; sf::Color color; bool big = false; };
struct Projectile { sf::Vector2f from, to; float age = 0, dur = 0.2f; bool enemy = false; };
struct Burst { sf::Vector2f pos; float age = 0, life = 0.22f; bool slash = true; };
struct Ghost { sf::Vector2f pos; int spr; float age = 0; bool flip = false; };
struct Decal { Position tile; int spr; bool flip; };
struct Vis {                                   // how one creature is drawn right now
    int id; sf::Vector2f pos; bool face = false;
    float flash = 0, lunge = 0, alert = 0;
    sf::Vector2f lungeDir{ 0, 0 };
};

class Effects {
public:
    std::vector<FloatText> texts;
    std::vector<Projectile> shots;
    std::vector<Burst> bursts;
    std::vector<Ghost> ghosts;
    std::vector<Decal> decals;
    std::vector<Vis> visuals;
    float shake = 0, time = 0;
    bool snapCamera = true;                    // set on a new floor
    int lastSerial = 0;

    static sf::Vector2f centre(Position p) { return { p.x + 0.5f, p.y + 0.5f }; }

    Vis& vis(int id, sf::Vector2f at) {
        for (Vis& v : visuals) if (v.id == id) return v;
        Vis v; v.id = id; v.pos = at;
        visuals.push_back(v);
        return visuals.back();
    }
    static sf::Vector2f lungeOffset(const Vis& v) {
        if (v.lunge <= 0) return { 0, 0 };
        float s = 0.45f * std::sin(3.14159f * (1.0f - v.lunge / 0.16f));
        return { v.lungeDir.x * s, v.lungeDir.y * s };
    }

    // Reads events the logic produced since the last call.
    void consume(const World& w) {
        for (const Fx& f : w.fx) {
            if (f.serial <= lastSerial) continue;
            lastSerial = f.serial;
            handle(f, w);
        }
    }

    void update(const World& w, float dt) {
        time += dt;
        shake = std::max(0.0f, shake - dt);
        auto age = [dt](auto& list) {
            for (auto& e : list) e.age += dt;
            list.erase(std::remove_if(list.begin(), list.end(), [](const auto& e) { return e.age >= e.life; }), list.end());
        };
        age(texts); age(bursts);
        for (Projectile& p : shots) p.age += dt;
        shots.erase(std::remove_if(shots.begin(), shots.end(), [](const Projectile& p) { return p.age >= p.dur; }), shots.end());
        for (Ghost& g : ghosts) g.age += dt;
        ghosts.erase(std::remove_if(ghosts.begin(), ghosts.end(), [](const Ghost& g) { return g.age >= 0.4f; }), ghosts.end());

        move(vis(0, centre(w.player.pos)), centre(w.player.pos), dt, 13.0f);
        for (ListNode<Enemy*>* n = w.enemies.head; n; n = n->next) {
            const Enemy* e = n->data;
            if (e->alive) move(vis(e->id, centre(e->pos)), centre(e->pos), dt, 11.0f);
        }
        visuals.erase(std::remove_if(visuals.begin(), visuals.end(), [&](const Vis& v) {
            if (v.id == 0) return false;
            for (ListNode<Enemy*>* n = w.enemies.head; n; n = n->next) if (n->data->id == v.id) return false;
            return true;
        }), visuals.end());
    }

private:
    void move(Vis& v, sf::Vector2f target, float dt, float speed) {
        v.flash = std::max(0.0f, v.flash - dt);
        v.lunge = std::max(0.0f, v.lunge - dt);
        v.alert = std::max(0.0f, v.alert - dt);
        sf::Vector2f d = target - v.pos;
        float dist = std::hypot(d.x, d.y);
        if (dist > 5.0f) { v.pos = target; return; }                    // teleport (new floor, undo)
        if (std::fabs(d.x) > 0.05f) v.face = d.x < 0;
        float step = speed * dt;
        v.pos = dist <= step ? target : v.pos + d * (step / dist);
    }
    void text(const std::string& s, sf::Vector2f at, sf::Color c, bool big = false) {
        FloatText t; t.s = s; t.pos = at; t.color = c; t.big = big; t.life = big ? 1.5f : 1.0f;
        int stacked = 0;                                                 // keep texts on one tile in separate rows
        for (const FloatText& o : texts)
            if (std::fabs(o.pos.x - at.x) < 0.6f && std::fabs(o.pos.y - at.y) < 1.6f && o.age < 0.7f) stacked++;
        t.pos.y -= 0.75f * stacked;
        texts.push_back(t);
    }
    void burst(sf::Vector2f at, bool slash) { Burst b; b.pos = at; b.slash = slash; bursts.push_back(b); }
    static sf::Vector2f unit(sf::Vector2f d) {
        float l = std::hypot(d.x, d.y);
        return l > 0 ? sf::Vector2f(d.x / l, d.y / l) : sf::Vector2f(0, 0);
    }

    void handle(const Fx& f, const World& w) {
        sf::Vector2f at = centre(f.pos);
        switch (f.type) {
        case FX_PLAYER_HIT: {
            text("-" + std::to_string(f.value), { at.x, at.y - 0.6f }, sf::Color(255, 90, 80), f.value >= 8);
            shake = std::max(shake, 0.12f + 0.012f * std::min(f.value, 15));
            vis(0, at).flash = 0.18f;
            burst(at, f.extra == 0);
            if (f.extra == 0 && f.attacker > 0) {
                Vis& a = vis(f.attacker, centre(f.to));
                a.lunge = 0.16f; a.lungeDir = unit(at - centre(f.to));
            }
            break;
        }
        case FX_ENEMY_HIT: {
            text("-" + std::to_string(f.value), { at.x, at.y - 0.6f }, sf::Color(255, 236, 150), f.value >= 8);
            if (f.victim > 0) vis(f.victim, at).flash = 0.15f;
            burst(at, f.extra == 0);
            if (f.extra == 0) {
                Vis& p = vis(0, centre(w.player.pos));
                p.lunge = 0.16f; p.lungeDir = unit(at - centre(f.to));
            }
            break;
        }
        case FX_SHOT: case FX_ENEMY_SHOT: {
            Projectile p; p.from = at; p.to = centre(f.to); p.enemy = f.type == FX_ENEMY_SHOT;
            p.dur = 0.05f + 0.025f * std::hypot(p.to.x - p.from.x, p.to.y - p.from.y);
            shots.push_back(p);
            break;
        }
        case FX_DEATH: {
            Ghost g; g.pos = at; g.spr = enemySprite(f.extra);
            for (const Vis& v : visuals) if (v.id == f.victim) { g.pos = v.pos; g.flip = v.face; }
            ghosts.push_back(g);
            Decal d; d.tile = f.pos; d.flip = (f.pos.x + f.pos.y) & 1;
            d.spr = f.extra == ARCHER ? SPR_DECAL_BONES : f.extra == GOBLIN ? SPR_DECAL_SLIME : SPR_DECAL_BLOOD;
            decals.push_back(d);
            burst(at, false);
            break;
        }
        case FX_HEAL:
            text("+" + std::to_string(f.value), { at.x, at.y - 0.6f }, sf::Color(120, 255, 140));
            burst(at, false);
            break;
        case FX_PICKUP: {
            const ItemInfo* info = items().find(f.extra);
            std::string s = f.extra == COINS ? "+" + std::to_string(f.value)
                          : "+" + std::string(info ? info->name : "item") + (f.value > 1 ? " x" + std::to_string(f.value) : "");
            text(s, { at.x, at.y - 0.9f }, f.extra == COINS ? sf::Color(255, 220, 90) : sf::Color(190, 220, 255));
            break;
        }
        case FX_LEVEL_UP:
            text("LEVEL UP!", { at.x, at.y - 1.2f }, sf::Color(255, 220, 90), true);
            for (int i = 0; i < 4; i++) burst({ at.x + (i % 2 ? 0.5f : -0.5f), at.y + (i < 2 ? -0.4f : 0.3f) }, false);
            break;
        case FX_CHEST:
            for (int i = 0; i < 3; i++) burst({ at.x + (i - 1) * 0.4f, at.y - 0.2f * (i % 2) }, false);
            break;
        case FX_ALERT:
            vis(f.victim, at).alert = 0.9f;
            break;
        case FX_EQUIP:
            burst(at, false);
            break;
        case FX_NEW_FLOOR:
            texts.clear(); shots.clear(); bursts.clear(); ghosts.clear(); decals.clear(); visuals.clear();
            snapCamera = true;
            break;
        }
    }
};
