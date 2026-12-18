// test_game.cpp: checks the game rules that sit on top of the data structures: combat,
// shooting, enemy behaviour, inventory, loot, the event log, undo, the leaderboard,
// experience, dropping items and the menu/state machine. It also plays many runs with
// random key presses to make sure nothing crashes.
// Build and run: g++ -std=c++17 tests/test_game.cpp -o test_game && ./test_game
// (it writes small temporary files such as test_scores.txt and removes them again).
//
// DSA tested here: linked list (Inventory, World lists), BST (ItemDatabase),
//   weighted random choice (rollLoot), queue (EventLog), stack (UndoHistory),
//   AVL tree (Leaderboard), finite state machine (Enemy::takeTurn, Game states),
//   BFS (enemy chasing), merge sort + binary search (Inventory).
#include <cstdio>
#include <fstream>
#include "check.h"
#include "../src/Game.h"

// Sets up an empty test arena: floor tiles from x=1..18 and y=1..5 inside a 20x7 grid,
// surrounded by walls, with the player at (2,3). Everything random is fixed by seed 5,
// and no enemies, chests or items exist, so each test block starts from a known situation.
static void room(World& w) {               // empty 20x7 test arena
    w.newRun(NORMAL, 5);
    w.clearFloor();
    w.grid.reset(20, 7);
    for (int y = 1; y < 6; y++) for (int x = 1; x < 19; x++) w.grid.at(x, y).type = FLOOR;
    w.player.pos = { 2, 3 };
    w.refreshFog();
}
// Puts an enemy of the given type at position p, with floor-1 stats, and returns it.
// (World owns it afterwards: it is stored in w.enemies and deleted with the floor.)
static Enemy* spawn(World& w, EnemyType t, Position p) {
    Enemy* e = new Enemy(w.nextId++, t, p, 1, w.cfg());
    w.enemies.pushBack(e);
    return e;
}
int main() {
    // Damage is never below 1, even against huge defense.
    CHECK(Combat::damage(1, 0, 50, 5) == 1);

    // --- Shooting arrows ---
    {
        World w; room(w);
        Enemy* e = spawn(w, ORC, { 6, 3 });
        int arrows = w.player.inv.count(ARROWS);
        // a shot to the right hits the orc in line and uses one arrow
        CHECK(Actions::shoot(w, 1, 0) && w.player.inv.count(ARROWS) == arrows - 1 && e->hp < e->maxHp);
        w.grid.at(4, 3).type = WALL;                    // a wall in the way blocks the shot, and no arrow is spent
        CHECK(!Actions::shoot(w, 1, 0) && w.player.inv.count(ARROWS) == arrows - 1);
        w.player.inv.remove(ARROWS, w.player.inv.count(ARROWS));
        CHECK(!Actions::shoot(w, 1, 0));                // no arrows left: cannot shoot
        // Slot 0 is now the potion (the arrows are gone). HP is full, so drinking is refused
        // and the potion is kept.
        CHECK(!Actions::useSlot(w, 0) && w.player.inv.count(POTION) == 1);
    }
    // --- Enemy state machine: goblin chases, attacks, then flees when badly hurt ---
    {
        World w; room(w);
        Enemy* g = spawn(w, GOBLIN, { 8, 3 });
        g->takeTurn(w); CHECK(g->state == CHASE);       // IDLE -> CHASE: it saw the player
        for (int i = 0; i < 10; i++) g->takeTurn(w);    // enough turns to walk over and start hitting
        CHECK(g->state == ATTACK && manhattan(g->pos, w.player.pos) == 1 && w.player.hp < w.player.maxHp);
        g->hp = 1; int before = manhattan(g->pos, w.player.pos); g->takeTurn(w);   // under 25% HP: run away
        CHECK(g->state == FLEE && manhattan(g->pos, w.player.pos) > before);
        // An archer in the same column with nothing in between has a clear shot from a distance.
        Enemy* s = spawn(w, ARCHER, { 2, 1 });
        CHECK(s->canAttack(w));
    }
    // --- Inventory: stacking, slot limit, removing, sorting, searching ---
    {
        Inventory inv;
        // food stacks: two additions share one slot
        CHECK(inv.add(FOOD, 3) == 0 && inv.add(FOOD, 2) == 0 && inv.slots() == 1 && inv.count(FOOD) == 5);
        // swords do not stack: 19 more fill all 20 slots, and the next item is refused (1 not taken)
        for (int i = 0; i < 19; i++) CHECK(inv.add(IRON_SWORD, 1) == 0);
        CHECK(inv.add(PLATE, 1) == 1 && inv.slots() == 20);
        inv.add(FOOD, 1); CHECK(inv.count(FOOD) == 6);  // joining an existing stack needs no free slot
        // removing the whole stack frees its slot; removing more than we hold changes nothing
        CHECK(inv.remove(FOOD, 6) && inv.slots() == 19 && !inv.remove(FOOD, 1));
        inv.add(ARROWS, 4);
        inv.sortBy(BY_NAME);                            // merge sort on the linked list
        // compare with a second algorithm (insertion sort) on a copy: the order must be identical
        std::vector<ItemStack> v = inv.toArray(), u = v;
        insertionSort(u, lessByName);
        for (size_t i = 0; i < v.size(); i++) CHECK(v[i].itemId == u[i].itemId);
        CHECK(inv.findByName("Arrows") == ARROWS && inv.findByName("Nothing") == NO_ITEM);
        CHECK(items().height() < 7);                    // the item BST is not a chain
    }
    // --- Loot: weighted random choice, and chests ---
    {
        std::mt19937 rng(3);
        const int weights[7] = { 40, 20, 15, 10, 8, 5, 2 };    // percent chance per loot kind (total 100)
        LootEntry t[7]; for (int i = 0; i < 7; i++) t[i] = { i, weights[i] };
        int n[7] = { 0 };
        for (int i = 0; i < 100000; i++) n[rollLoot(t, 7, rng)]++;
        // after 100000 rolls each kind should be close to weight% of them (within 800 of the ideal count)
        for (int i = 0; i < 7; i++) CHECK(std::abs(n[i] - weights[i] * 1000) < 800);
        World w; room(w);
        w.chests.pushBack({ { 3, 3 }, false });         // a closed chest right next to the player
        // the first step into the chest opens it (and does not move); the second step walks onto it
        CHECK(Actions::move(w, 1, 0) && w.chestAt({ 3, 3 }) == nullptr);
        CHECK(Actions::move(w, 1, 0) && w.player.pos == (Position{ 3, 3 }));
    }
    // --- Event log (queue) and undo (stack) ---
    {
        EventLog log;
        for (int i = 1; i <= 12; i++) log.add(std::to_string(i));
        CHECK(log.size() == 8 && log.at(0) == "5" && log.at(7) == "12");    // only the newest 8 remain
        World w; room(w);
        for (int i = 0; i < 10; i++) Actions::move(w, 1, 0);
        Actions::undoMove(w); CHECK(w.player.pos.x == 11);                   // one step back
        // the undo stack keeps 20 snapshots; the newest comes out first (x = 29 was pushed last)
        UndoHistory h; for (int i = 0; i < 30; i++) h.push({ { i, 0 }, 1, 0, 0 });
        CHECK(h.size() == 20 && h.pop().pos.x == 29);
    }
    // --- Leaderboard (AVL tree) and its score file ---
    {
        const char* f = "test_scores.txt";
        Leaderboard b;
        for (int i = 0; i < 100; i++) b.add("p" + std::to_string(i), i, "Normal", 1);   // scores 0..99
        // the tree stays shallow, the best score is first, and only a top-10 score qualifies
        CHECK(b.height() <= 8 && b.top()[0].score == 99 && b.qualifies(95) && !b.qualifies(1));
        CHECK(b.save(f));
        // append one line that is not a score line and one with a number that is not a number
        { std::ofstream o(f, std::ios::app); o << "broken line\nx|abc|Easy|1|2\n"; }
        Leaderboard c; c.load(f);
        CHECK(c.size() == 100 && c.top()[9].score == 90);    // the bad lines were skipped
        std::remove(f);
    }
    {   // experience, regeneration, arrow recovery, effect events, pause menu
        World w; room(w);
        int hp = w.player.maxHp, atk = w.player.attack;
        Combat::gainXp(w, Player::xpFor(1));            // exactly enough for level 2
        CHECK(w.player.level == 2 && w.player.maxHp == hp + 4 && w.player.xp == 0);
        Combat::gainXp(w, 100000);                      // several level-ups in one call
        CHECK(w.player.level > 6 && w.player.xp < Player::xpFor(w.player.level) && w.player.attack > atk);
        w.player.hp = 10;
        // with no enemy around, 1 HP is regained every REGEN_EVERY turns: 3 HP after 3 periods
        for (int i = 0; i < Actions::REGEN_EVERY * 3; i++) Actions::endTurn(w);
        CHECK(w.player.hp == 13);
        // a very tough orc stands in the line of fire so that 100 arrows can be shot without killing it
        Enemy* orc = spawn(w, ORC, { 5, 3 });
        orc->hp = orc->maxHp = 1000000;
        w.player.inv.add(ARROWS, 200);
        w.floorItems.clear();
        int before = w.fxSerial;
        // each arrow has a 40% chance to land on the floor, so about 40 of 100 should be recoverable
        for (int i = 0; i < 100; i++) CHECK(Actions::shoot(w, 1, 0));
        int found = w.floorItems.size();
        CHECK(found >= 20 && found <= 60);
        // the effect events for the front end: shot and hit events exist, and serial numbers only go up
        bool shot = false, hit = false, ordered = true;
        int last = 0;
        for (const Fx& f : w.fx) {
            shot = shot || f.type == FX_SHOT; hit = hit || (f.type == FX_ENEMY_HIT && f.value >= 1);
            ordered = ordered && f.serial > last; last = f.serial;
        }
        CHECK(shot && hit && ordered && w.fxSerial > before);
        EventLog log; log.add("x", LOG_BAD); log.add("y");    // the log remembers each message's kind; the default is INFO
        CHECK(log.kindAt(0) == LOG_BAD && log.kindAt(1) == LOG_INFO);
    }
    // --- Pause menu: Esc pauses, Resume / Controls / Abandon run ---
    {
        const char* f = "test_pause.txt";
        Game g(f);
        g.press(K_ENTER); g.press(K_ENTER); CHECK(g.state == PLAYING);      // main menu -> difficulty -> playing
        g.press(K_ESC); CHECK(g.state == PAUSED);
        g.press(K_ESC); CHECK(g.state == PLAYING);                          // Esc again resumes
        g.press(K_ESC); g.press(K_ENTER); CHECK(g.state == PLAYING);                // Resume
        g.press(K_ESC); g.press(K_DOWN); g.press(K_ENTER); CHECK(g.showHelp);       // Controls
        g.press(K_UP); CHECK(!g.showHelp && g.state == PAUSED);                     // any key closes the help page
        g.press(K_DOWN); g.press(K_ENTER);                                           // Abandon run
        CHECK(g.state == GAME_OVER && !g.world.player.alive);
        std::remove(f);
    }
    {   // dropping and picking up
        World w; room(w);
        for (int i = 0; i < Inventory::MAX_SLOTS; i++) w.player.inv.add(i % 2 ? IRON_SWORD : CHAINMAIL, 1);   // fills the pack
        int slots = w.player.inv.slots();
        CHECK(slots == Inventory::MAX_SLOTS && w.player.inv.add(PLATE, 1) == 1);
        // dropping puts the stack on the floor under the player...
        CHECK(Actions::dropSlot(w, 0) && w.player.inv.slots() == slots - 1 && w.floorItems.size() == 1);
        CHECK(Actions::wait(w) && w.player.inv.slots() == slots && w.floorItems.size() == 0);   // waiting picks it back up
        CHECK(!Actions::dropSlot(w, 99));               // a slot number that does not exist is refused
    }
    {   // full walk through the state machine, plus random play for crashes
        const char* f = "test_state.txt";
        Game g(f);
        g.press(K_ENTER); CHECK(g.state == DIFFICULTY);
        g.press(K_ENTER); CHECK(g.state == PLAYING && g.world.player.hp == 50);     // Normal difficulty starts with 50 HP
        g.press(K_INVENTORY); CHECK(g.state == INVENTORY); g.press(K_ESC);
        // when the player is dead, the next action moves the game to the game-over screen,
        // then Enter -> name entry (type "A", Enter) -> leaderboard with our one score -> back to the menu
        g.world.player.alive = false; g.press(K_WAIT); CHECK(g.state == GAME_OVER);
        g.press(K_ENTER); CHECK(g.state == NAME_ENTRY); g.text('A'); g.press(K_ENTER);
        CHECK(g.state == LEADERBOARD && g.board.size() == 1);
        g.press(K_ENTER); CHECK(g.state == MENU);
        // Random play: 200 runs (seeds 1..200, all three difficulties) with up to 1000 random keys each.
        // There is nothing to assert; the point is that the game never crashes or gets stuck.
        std::mt19937 rng(9);
        const Key keys[] = { K_UP, K_DOWN, K_LEFT, K_RIGHT, K_SHOOT, K_INVENTORY, K_ENTER, K_INTERACT, K_UNDO, K_WAIT, K_SORT_VALUE };
        for (int run = 0; run < 200; run++) {
            g.fixedSeed = run + 1;
            g.start((Difficulty)(run % 3));
            for (int i = 0; i < 1000 && (g.state == PLAYING || g.state == INVENTORY); i++) g.press(keys[rng() % 11]);
        }
        // take the stairs through all 8 floors: put the player on the stairs tile and press the interact key
        g.start(EASY);
        for (int fl = 1; fl <= 8; fl++) {
            CHECK(g.world.floor == fl);
            World& w = g.world;
            for (int y = 0; y < w.grid.h; y++) for (int x = 0; x < w.grid.w; x++)
                if (w.grid.at(x, y).type == STAIRS) w.player.pos = { x, y };
            w.player.hp = w.player.maxHp; w.player.alive = true;
            g.state = PLAYING; g.press(K_INTERACT);
        }
        // after the last floor the run is won and the game is over
        CHECK(g.world.won && g.state == GAME_OVER);
        std::remove(f);
    }
    REPORT("game");
}
