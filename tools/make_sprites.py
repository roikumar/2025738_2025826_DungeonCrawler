#!/usr/bin/env python3
"""Generates assets/atlas.png (16x16 pixel-art cells), assets/glow.png and
src/ui/SpriteIds.h.  Pure Python 3, no packages needed:

    python tools/make_sprites.py

Edit the drawing functions below and run it again to change the art.
Light comes from the top-left; every sprite is outlined with the same dark colour.
"""
import math
import os
import random
import struct
import sys
import zlib

CELL = 16
COLUMNS = 16


def rgb(h):
    h = h.lstrip('#')
    return (int(h[0:2], 16), int(h[2:4], 16), int(h[4:6], 16), 255)


def rgba(h, a):
    r, g, b, _ = rgb(h)
    return (r, g, b, a)


def shift(c, d):
    return (max(0, min(255, c[0] + d)), max(0, min(255, c[1] + d)), max(0, min(255, c[2] + d)), c[3])


def jitter(c, rnd, amount):
    return shift(c, rnd.randint(-amount, amount))


OUT = rgb('#16111f')          # outline
SKIN, SKIN_D = rgb('#f1c59a'), rgb('#c98f66')
STEEL, STEEL_L, STEEL_D = rgb('#9aa3b8'), rgb('#d2d9e8'), rgb('#5d6781')
GOLD, GOLD_L, GOLD_D = rgb('#f2c94c'), rgb('#fff0a0'), rgb('#b8862a')
WOOD, WOOD_L, WOOD_D = rgb('#8a5a33'), rgb('#b07a48'), rgb('#5c3a22')
RED, RED_L, RED_D = rgb('#d0453a'), rgb('#ff7a66'), rgb('#8a2a2a')
BLUE, BLUE_L, BLUE_D = rgb('#4a7bc8'), rgb('#7aa5ee'), rgb('#2f528f')
WHITE = rgb('#ffffff')
BONE, BONE_D = rgb('#e8e2cf'), rgb('#a8a08c')


class Canvas:
    def __init__(self):
        self.p = [[None] * CELL for _ in range(CELL)]

    def px(self, x, y, c):
        if c is not None and 0 <= x < CELL and 0 <= y < CELL:
            self.p[y][x] = c

    def erase(self, x, y, w=1, h=1):
        for yy in range(y, y + h):
            for xx in range(x, x + w):
                if 0 <= xx < CELL and 0 <= yy < CELL:
                    self.p[yy][xx] = None

    def get(self, x, y):
        return self.p[y][x] if 0 <= x < CELL and 0 <= y < CELL else None

    def rect(self, x, y, w, h, c):
        for yy in range(y, y + h):
            for xx in range(x, x + w):
                self.px(xx, yy, c)

    def ellipse(self, cx, cy, rx, ry, c):
        """Centre is in pixel-edge coordinates, so (8, 8) is the middle of the cell."""
        for y in range(CELL):
            for x in range(CELL):
                if ((x + 0.5 - cx) / rx) ** 2 + ((y + 0.5 - cy) / ry) ** 2 <= 1.0:
                    self.px(x, y, c)

    def line(self, x0, y0, x1, y1, c):
        dx, dy = abs(x1 - x0), -abs(y1 - y0)
        sx, sy = (1 if x0 < x1 else -1), (1 if y0 < y1 else -1)
        err = dx + dy
        while True:
            self.px(x0, y0, c)
            if x0 == x1 and y0 == y1:
                break
            e2 = 2 * err
            if e2 >= dy:
                err += dy
                x0 += sx
            if e2 <= dx:
                err += dx
                y0 += sy

    def points(self, pts, c):
        for x, y in pts:
            self.px(x, y, c)

    def mirror(self):
        """Copy the left half onto the right half (x <-> 15 - x)."""
        for y in range(CELL):
            for x in range(CELL // 2):
                if self.p[y][x] is not None:
                    self.p[y][CELL - 1 - x] = self.p[y][x]

    def outline(self, c=OUT):
        add = []
        for y in range(CELL):
            for x in range(CELL):
                if self.p[y][x] is None:
                    for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                        n = self.get(x + dx, y + dy)
                        if n is not None:
                            add.append((x, y))
                            break
        for x, y in add:
            self.p[y][x] = c
        return self

    def shade_edges(self, hi=18, lo=22):
        """Light top/left edges and darken bottom/right edges of each filled area."""
        src = [row[:] for row in self.p]
        for y in range(CELL):
            for x in range(CELL):
                c = src[y][x]
                if c is None or c == OUT:
                    continue
                up = src[y - 1][x] if y > 0 else None
                left = src[y][x - 1] if x > 0 else None
                down = src[y + 1][x] if y < CELL - 1 else None
                right = src[y][x + 1] if x < CELL - 1 else None
                if up is None or left is None:
                    self.p[y][x] = shift(c, hi)
                elif down is None or right is None:
                    self.p[y][x] = shift(c, -lo)

    def blit(self, other, ox=0, oy=0):
        for y in range(CELL):
            for x in range(CELL):
                if other.p[y][x] is not None:
                    self.px(x + ox, y + oy, other.p[y][x])


SPRITES = []          # (name, canvas)


def sprite(name):
    def deco(fn):
        c = Canvas()
        fn(c)
        SPRITES.append((name, c))
        return fn
    return deco


# ---------------------------------------------------------------- terrain
def stone(c, rnd, base, mortar, hi, rows, offsets):
    """Slabs of stone; rows = brick height, offsets = vertical joints per row."""
    for y in range(CELL):
        for x in range(CELL):
            c.px(x, y, jitter(base, rnd, 5))
    for ri in range(CELL // rows):
        y0 = ri * rows
        for x in range(CELL):
            c.px(x, y0 + rows - 1, mortar)
            c.px(x, y0, shift(c.get(x, y0), 10))
        for jx in offsets[ri % len(offsets)]:
            for y in range(y0, y0 + rows):
                c.px(jx, y, mortar)
            for y in range(y0, y0 + rows - 1):
                c.px((jx + 1) % CELL, y, shift(c.get((jx + 1) % CELL, y), 8))


def floor_base(variant):
    c = Canvas()
    rnd = random.Random(1000 + variant)
    stone(c, rnd, rgb('#4a4560'), rgb('#2f2b40'), None, 8, [[7], [3, 11]] if variant % 2 == 0 else [[3, 11], [7]])
    if variant == 1:        # crack
        c.points([(3, 2), (4, 3), (4, 4), (5, 5), (6, 5), (7, 6)], rgb('#2a263a'))
        c.points([(5, 5), (5, 6)], rgb('#2a263a'))
    elif variant == 2:      # pebbles
        for (x, y) in [(10, 3), (12, 5), (2, 11), (5, 13)]:
            c.px(x, y, rgb('#6c6784'))
            c.px(x, y + 1, rgb('#2f2b40'))
    elif variant == 3:      # moss
        for (x, y) in [(11, 10), (12, 10), (10, 11), (11, 11), (12, 11), (13, 11), (11, 12), (12, 12), (3, 4), (4, 4), (4, 5)]:
            c.px(x, y, rnd.choice([rgb('#3e5c3a'), rgb('#4c7046'), rgb('#35502f')]))
    return c


for v in range(4):
    SPRITES.append(('FLOOR%d' % v, floor_base(v)))


def wall_face(variant):
    c = Canvas()
    rnd = random.Random(2000 + variant)
    base = [rgb('#6d6a88'), rgb('#686582'), rgb('#6d6a88')][variant]
    for y in range(CELL):
        for x in range(CELL):
            c.px(x, y, jitter(base, rnd, 7))
    mortar = rgb('#34304a')
    for ri in range(4):
        y0 = ri * 4
        for x in range(CELL):
            c.px(x, y0 + 3, mortar)
            c.px(x, y0, shift(c.get(x, y0), 14))
        off = 0 if ri % 2 == 0 else 4
        for jx in (off + 3, off + 11):
            for y in range(y0, y0 + 3):
                c.px(jx % CELL, y, mortar)
    for x in range(CELL):                       # ground contact shadow
        c.px(x, 15, shift(c.get(x, 15), -14))
        c.px(x, 14, shift(c.get(x, 14), -8))
    if variant == 1:                            # cracked
        c.points([(6, 4), (7, 5), (7, 6), (8, 7), (8, 8), (9, 9), (9, 10)], rgb('#262238'))
    elif variant == 2:                          # mossy
        for (x, y) in [(2, 8), (3, 8), (2, 9), (3, 9), (4, 9), (3, 10), (11, 12), (12, 12), (12, 13), (13, 13)]:
            c.px(x, y, rnd.choice([rgb('#3e5c3a'), rgb('#4c7046')]))
    return c


for v in range(3):
    SPRITES.append(('WALL_FACE%d' % v, wall_face(v)))


@sprite('WALL_TOP')
def _(c):
    rnd = random.Random(3000)
    for y in range(CELL):
        for x in range(CELL):
            c.px(x, y, jitter(rgb('#241f33'), rnd, 4))
    for (x, y) in [(3, 3), (4, 3), (10, 8), (11, 8), (11, 9), (6, 12)]:
        c.px(x, y, rgb('#2d2840'))


@sprite('WALL_TORCH0')
def _(c):
    c.rect(7, 8, 2, 6, WOOD)
    c.px(7, 8, WOOD_L)
    c.rect(6, 7, 4, 1, STEEL_D)
    c.points([(8, 3), (7, 4), (8, 4), (9, 4), (7, 5), (8, 5), (9, 5), (8, 6)], rgb('#ff8a2a'))
    c.points([(8, 4), (8, 5), (8, 6)], rgb('#ffd24a'))
    c.px(8, 2, rgb('#ff6a1a'))


@sprite('WALL_TORCH1')
def _(c):
    c.rect(7, 8, 2, 6, WOOD)
    c.px(7, 8, WOOD_L)
    c.rect(6, 7, 4, 1, STEEL_D)
    c.points([(7, 3), (7, 4), (8, 4), (9, 4), (7, 5), (8, 5), (9, 5), (8, 6)], rgb('#ff8a2a'))
    c.points([(8, 4), (8, 5), (8, 6), (9, 5)], rgb('#ffd24a'))
    c.px(9, 3, rgb('#ff6a1a'))


@sprite('STAIRS')
def _(c):
    c.blit(floor_base(0))
    c.rect(1, 1, 14, 14, rgb('#1b1626'))
    for i in range(5):                          # steps going down
        y = 2 + i * 2
        shade = 120 - i * 22
        col = (shade, shade - 8, shade + 20, 255)
        c.rect(2, y, 12, 2, col)
        c.rect(2, y, 12, 1, shift(col, 28))
    c.rect(1, 1, 14, 1, GOLD)                   # golden frame so it stands out
    c.rect(1, 14, 14, 1, GOLD_D)
    c.rect(1, 1, 1, 14, GOLD)
    c.rect(14, 1, 1, 14, GOLD_D)
    c.px(1, 1, GOLD_L)


# ---------------------------------------------------------------- heroes and monsters
@sprite('PLAYER')
def _(c):
    c.rect(4, 8, 8, 6, RED_D)                   # cape peeking out
    c.rect(5, 12, 2, 3, WOOD_D)                 # boots
    c.rect(9, 12, 2, 3, WOOD_D)
    c.rect(4, 7, 8, 5, BLUE)                    # tunic
    c.rect(4, 7, 8, 1, BLUE_L)
    c.rect(4, 11, 8, 1, WOOD_D)                 # belt
    c.rect(7, 11, 2, 1, GOLD)
    c.rect(3, 8, 1, 3, BLUE_D)                  # arms
    c.rect(12, 8, 1, 3, BLUE_D)
    c.px(12, 11, SKIN)
    c.rect(1, 8, 3, 5, WOOD)                    # shield
    c.rect(1, 8, 3, 1, WOOD_L)
    c.rect(2, 9, 1, 3, GOLD)
    c.px(1, 12, WOOD_D)
    c.rect(13, 3, 1, 7, STEEL_L)                # sword
    c.rect(14, 4, 1, 6, STEEL)
    c.px(13, 2, WHITE)
    c.rect(12, 10, 4, 1, GOLD)
    c.rect(13, 11, 2, 2, WOOD_D)
    c.rect(5, 2, 6, 4, STEEL)                   # helmet
    c.rect(5, 2, 6, 1, STEEL_L)
    c.erase(5, 2)
    c.erase(10, 2)
    c.rect(6, 4, 4, 2, SKIN)                    # face
    c.points([(6, 5), (9, 5)], OUT)
    c.rect(7, 3, 2, 2, STEEL_D)                 # nose guard
    c.rect(7, 0, 2, 2, RED)                     # plume
    c.px(7, 0, RED_L)
    c.rect(6, 6, 4, 1, STEEL_D)
    c.outline()


@sprite('GOBLIN')
def _(c):
    G, GL, GD = rgb('#6fbf4a'), rgb('#9be070'), rgb('#44862f')
    c.rect(5, 12, 2, 3, GD)
    c.rect(9, 12, 2, 3, GD)
    c.rect(5, 8, 6, 5, WOOD)                    # leather vest
    c.rect(5, 8, 6, 1, WOOD_L)
    c.rect(5, 11, 6, 2, WOOD_D)
    c.rect(3, 8, 2, 3, G)                       # arms
    c.rect(11, 8, 2, 3, G)
    c.px(3, 11, GD)
    c.px(12, 11, GD)
    c.line(13, 7, 13, 10, STEEL_L)              # dagger
    c.px(13, 6, WHITE)
    c.px(13, 11, WOOD_D)
    c.ellipse(8, 5.5, 3.6, 3.2, G)              # head
    c.ellipse(8, 4.5, 3.0, 2.0, GL)
    c.points([(3, 4), (4, 4), (4, 5), (2, 3), (3, 3)], G)    # ears
    c.points([(12, 4), (11, 4), (11, 5), (13, 3), (12, 3)], G)
    c.points([(3, 4), (12, 4)], GL)
    c.points([(6, 5), (9, 5)], rgb('#ffe14a'))  # eyes
    c.points([(6, 5), (9, 5)], rgb('#ffe14a'))
    c.points([(7, 7), (8, 7)], OUT)             # mouth with fangs
    c.points([(6, 7), (9, 7)], WHITE)
    c.outline()


@sprite('ARCHER')
def _(c):
    c.rect(6, 12, 1, 3, BONE_D)                 # legs
    c.rect(9, 12, 1, 3, BONE_D)
    c.rect(5, 14, 2, 1, BONE)
    c.rect(9, 14, 2, 1, BONE)
    c.rect(5, 8, 6, 4, BONE)                    # ribs
    for y in (9, 11):
        c.rect(6, y, 4, 1, BONE_D)
    c.rect(7, 8, 2, 4, rgb('#2a2434'))
    c.rect(4, 8, 1, 3, BONE_D)                  # arms
    c.rect(11, 8, 1, 3, BONE_D)
    c.ellipse(8, 4.5, 3.4, 3.2, BONE)           # skull
    c.rect(5, 2, 6, 1, rgb('#f6f1e2'))
    c.rect(5, 4, 2, 2, rgb('#2a2434'))
    c.rect(9, 4, 2, 2, rgb('#2a2434'))
    c.points([(6, 5), (9, 5)], rgb('#ff3a3a'))
    c.points([(7, 7), (8, 7)], BONE_D)
    c.points([(6, 7), (9, 7)], OUT)
    c.points([(1, 4), (1, 5), (2, 3), (2, 6), (2, 7), (2, 2), (3, 8), (3, 9), (3, 1)], WOOD_L)   # bow
    c.points([(1, 6), (1, 7), (2, 8), (2, 9), (3, 10), (3, 11), (2, 10)], WOOD)
    c.line(3, 2, 3, 11, rgb('#e8e8e8'))         # string
    c.points([(3, 1), (3, 12)], WOOD)
    c.outline()


@sprite('ORC')
def _(c):
    G, GL, GD = rgb('#7f9a4a'), rgb('#a4c066'), rgb('#566b30')
    c.rect(4, 12, 3, 3, GD)
    c.rect(9, 12, 3, 3, GD)
    c.rect(3, 12, 4, 1, WOOD_D)
    c.rect(9, 12, 4, 1, WOOD_D)
    c.rect(2, 6, 12, 7, WOOD)                   # armoured torso
    c.rect(2, 6, 12, 1, WOOD_L)
    c.rect(1, 6, 3, 3, STEEL_D)                 # pauldrons
    c.rect(12, 6, 3, 3, STEEL_D)
    c.rect(1, 6, 3, 1, STEEL)
    c.rect(12, 6, 3, 1, STEEL)
    c.points([(2, 5), (13, 5)], STEEL)
    c.rect(2, 10, 12, 1, WOOD_D)
    c.rect(7, 10, 2, 1, GOLD)
    c.rect(1, 9, 2, 3, G)                       # arms
    c.rect(13, 9, 2, 3, G)
    c.rect(14, 3, 1, 10, WOOD)                  # axe
    c.rect(12, 2, 3, 4, STEEL)
    c.rect(12, 2, 3, 1, STEEL_L)
    c.points([(12, 5), (13, 5)], STEEL_D)
    c.rect(5, 1, 6, 6, G)                       # head
    c.rect(5, 1, 6, 1, GL)
    c.rect(5, 3, 6, 1, GD)                      # heavy brow
    c.points([(6, 4), (9, 4)], rgb('#ff4a3a'))
    c.rect(6, 6, 4, 1, GD)
    c.points([(5, 6), (10, 6), (5, 5), (10, 5)], WHITE)   # tusks
    c.points([(4, 3), (11, 3)], G)
    c.outline()


@sprite('BOSS')
def _(c):
    P, PL, PD = rgb('#4a3a6e'), rgb('#6e5aa0'), rgb('#2a2044')
    c.rect(2, 7, 12, 8, rgb('#7a1d2e'))         # cloak
    c.rect(2, 7, 1, 8, rgb('#a02a40'))
    c.rect(4, 12, 3, 3, PD)                     # legs
    c.rect(9, 12, 3, 3, PD)
    c.rect(4, 7, 8, 6, P)                       # armour
    c.rect(4, 7, 8, 1, PL)
    c.rect(7, 8, 2, 4, PD)
    c.px(7, 9, rgb('#ff5a4a'))
    c.px(8, 9, rgb('#ff5a4a'))
    c.rect(3, 6, 3, 3, GOLD_D)                  # spiked pauldrons
    c.rect(10, 6, 3, 3, GOLD_D)
    c.points([(3, 5), (12, 5), (2, 6), (13, 6)], GOLD)
    c.rect(3, 6, 3, 1, GOLD)
    c.rect(10, 6, 3, 1, GOLD)
    c.rect(2, 9, 2, 3, P)
    c.rect(12, 9, 2, 3, P)
    c.rect(14, 1, 1, 10, rgb('#b8c8ff'))        # glowing sword
    c.rect(15, 2, 1, 8, rgb('#7a8fe0'))
    c.rect(13, 10, 3, 1, GOLD)
    c.rect(5, 2, 6, 5, PD)                      # helm
    c.rect(5, 2, 6, 1, P)
    c.rect(6, 4, 4, 1, rgb('#ff3030'))          # glowing eye slit
    c.points([(6, 4), (9, 4)], rgb('#ffd0d0'))
    c.rect(7, 5, 2, 2, PD)
    c.points([(4, 1), (4, 0), (3, 0), (11, 1), (11, 0), (12, 0)], WHITE)    # horns
    c.points([(5, 1), (10, 1)], BONE_D)
    c.points([(4, 2), (11, 2)], BONE)
    c.outline()


# ---------------------------------------------------------------- objects
def chest(open_):
    def draw(c):
        c.rect(2, 8, 12, 6, WOOD)               # body
        c.rect(2, 8, 12, 1, WOOD_L)
        c.rect(2, 13, 12, 1, WOOD_D)
        c.rect(3, 10, 10, 1, WOOD_D)
        c.rect(2, 8, 2, 6, GOLD_D)              # bands
        c.rect(12, 8, 2, 6, GOLD_D)
        c.rect(2, 8, 2, 1, GOLD)
        c.rect(12, 8, 2, 1, GOLD)
        if open_:
            c.rect(3, 4, 10, 4, rgb('#2a1c12'))
            c.rect(4, 5, 8, 3, GOLD)
            c.points([(5, 5), (6, 5), (9, 6), (10, 5), (7, 6)], GOLD_L)
            c.rect(2, 1, 12, 3, WOOD_D)         # lid, tipped back
            c.rect(2, 1, 12, 1, WOOD)
            c.rect(2, 1, 2, 3, GOLD_D)
            c.rect(12, 1, 2, 3, GOLD_D)
        else:
            c.rect(2, 4, 12, 4, WOOD_L)         # lid
            c.rect(3, 3, 10, 1, WOOD_L)
            c.rect(2, 7, 12, 1, WOOD)
            c.rect(2, 4, 2, 4, GOLD)
            c.rect(12, 4, 2, 4, GOLD_D)
            c.rect(7, 7, 2, 3, GOLD)            # lock
            c.px(7, 8, OUT)
            c.px(8, 8, OUT)
        c.outline()
    return draw


SPRITES.append(('CHEST_CLOSED', Canvas()))
chest(False)(SPRITES[-1][1])
SPRITES.append(('CHEST_OPEN', Canvas()))
chest(True)(SPRITES[-1][1])


# ---------------------------------------------------------------- item icons
def sword(blade, blade_l, guard, grip, glow=None, gem=None):
    def draw(c):
        if glow:
            for (x, y) in [(6, 10), (7, 9), (8, 8), (9, 7), (10, 6), (11, 5), (12, 4), (13, 3)]:
                for (dx, dy) in ((-1, 0), (0, -1), (1, 0), (0, 1)):
                    c.px(x + dx, y + dy, glow)
        for i in range(8):
            c.px(6 + i, 10 - i, blade_l)
            c.px(7 + i, 10 - i, blade)
        c.px(14, 2, blade_l)
        c.px(14, 3, blade)
        c.points([(3, 9), (4, 10), (5, 11), (6, 12), (7, 13)], guard)
        c.points([(3, 12), (4, 11)], grip)
        c.px(2, 13, guard)
        c.px(2, 14, guard)
        if gem:
            c.px(5, 11, gem)
        c.outline()
    return draw


def add_item(name, fn):
    c = Canvas()
    fn(c)
    SPRITES.append((name, c))


add_item('ITEM_RUSTY_SWORD', sword(rgb('#8f7a68'), rgb('#b59c84'), WOOD_D, WOOD))
add_item('ITEM_IRON_SWORD', sword(rgb('#8b93a6'), rgb('#c4cbdc'), WOOD_D, WOOD))
add_item('ITEM_STEEL_SWORD', sword(rgb('#8fb0e0'), rgb('#e0eeff'), GOLD_D, WOOD))
add_item('ITEM_LEGENDARY_BLADE', sword(rgb('#ffe27a'), rgb('#fffbd0'), GOLD, RED_D, glow=rgb('#7a5a1a'), gem=RED_L))


def coins(c):
    for (cx, cy) in [(5, 11), (10, 11), (7.5, 8)]:
        c.ellipse(cx, cy, 3.2, 2.6, GOLD_D)
        c.ellipse(cx, cy - 0.5, 3.2, 2.4, GOLD)
        c.ellipse(cx - 0.5, cy - 0.8, 1.6, 1.0, GOLD_L)
    c.outline()


add_item('ITEM_COINS', coins)


def bow(c):
    c.points([(10, 2), (9, 3), (8, 4), (7, 5), (6, 6), (6, 7), (6, 8), (6, 9), (7, 10), (8, 11), (9, 12), (10, 13)], WOOD)
    c.points([(10, 2), (9, 3), (8, 4), (7, 5)], WOOD_L)
    c.line(10, 2, 10, 13, rgb('#e8e8e8'))
    c.points([(5, 7), (5, 8)], WOOD_D)
    c.outline()


add_item('ITEM_SHORT_BOW', bow)


def arrows(c):
    for (ox, oy) in ((0, 0), (3, 2)):
        c.line(2 + ox, 12 + oy, 10 + ox, 4 + oy, WOOD_L)          # shaft
        c.points([(11 + ox, 3 + oy), (12 + ox, 2 + oy), (10 + ox, 3 + oy), (11 + ox, 4 + oy)], STEEL_L)   # head
        c.px(12 + ox, 3 + oy, STEEL)
        c.points([(1 + ox, 11 + oy), (2 + ox, 10 + oy), (1 + ox, 13 + oy), (3 + ox, 13 + oy)], RED)      # fletching
    c.outline()


add_item('ITEM_ARROWS', arrows)


def food(c):
    c.ellipse(9.5, 6.5, 4.5, 3.8, rgb('#a85a2a'))
    c.ellipse(9, 5.5, 3.5, 2.6, rgb('#d68545'))
    c.ellipse(8, 4.8, 1.6, 1.0, rgb('#f0b070'))
    c.line(6, 9, 3, 12, BONE)
    c.line(7, 9, 4, 12, BONE_D)
    c.points([(2, 12), (2, 13), (3, 13), (4, 13), (3, 14)], BONE)
    c.outline()


add_item('ITEM_FOOD', food)


def potion(c):
    c.ellipse(8, 10.5, 4.6, 4.2, rgb('#a82a3a'))
    c.ellipse(8, 11, 3.8, 3.2, RED)
    c.ellipse(6.8, 9.5, 1.4, 1.4, RED_L)
    c.rect(7, 3, 2, 1, WOOD)                    # cork
    c.rect(7, 4, 2, 3, rgb('#cfe6f5'))          # neck
    c.rect(6, 6, 4, 1, rgb('#9ec4de'))
    c.px(7, 4, WHITE)
    c.outline()


add_item('ITEM_POTION', potion)


def armor(base, light, dark, trim, mail=False):
    def draw(c):
        c.rect(3, 4, 10, 10, base)
        c.rect(1, 4, 4, 4, base)                # shoulders
        c.rect(11, 4, 4, 4, base)
        c.erase(6, 4, 4, 2)                     # neck hole
        c.rect(1, 4, 4, 1, light)
        c.rect(11, 4, 4, 1, light)
        c.rect(3, 5, 3, 1, light)
        c.rect(10, 5, 3, 1, light)
        c.rect(3, 13, 10, 1, dark)
        c.rect(12, 6, 3, 2, dark)
        c.rect(1, 6, 3, 2, dark)
        c.rect(3, 11, 10, 1, trim)              # belt
        c.rect(7, 11, 2, 1, GOLD)
        if mail:
            for y in range(6, 11):
                for x in range(4, 12):
                    if (x + y) % 2 == 0:
                        c.px(x, y, light)
        c.outline()
    return draw


add_item('ITEM_LEATHER', armor(rgb('#9a6a3e'), rgb('#c08c58'), rgb('#6b4426'), WOOD_D))
add_item('ITEM_CHAINMAIL', armor(rgb('#7e889c'), rgb('#aab4c8'), rgb('#4e576b'), STEEL_D, mail=True))
add_item('ITEM_PLATE', armor(rgb('#b8c4de'), rgb('#eef4ff'), rgb('#6a7a9e'), GOLD_D))


def torch_item(c):
    c.line(5, 14, 9, 7, WOOD)
    c.line(6, 14, 10, 7, WOOD_L)
    c.points([(10, 2), (9, 3), (10, 3), (11, 3), (9, 4), (10, 4), (11, 4), (10, 5), (9, 5), (11, 5), (10, 6)], rgb('#ff8a2a'))
    c.points([(10, 4), (10, 5), (10, 6), (9, 5)], rgb('#ffd24a'))
    c.px(10, 1, rgb('#ff6a1a'))
    c.rect(8, 6, 4, 1, STEEL_D)
    c.outline()


add_item('ITEM_TORCH', torch_item)


# ---------------------------------------------------------------- ui icons and effects
def heart(c):
    c.ellipse(5.5, 6, 3.2, 3, RED)
    c.ellipse(10.5, 6, 3.2, 3, RED)
    for y in range(7, 14):
        w = max(0, 13 - 2 * (y - 7) - 0)
        x0 = 8 - w // 2
        c.rect(max(1, x0), y, min(14, w), 1, RED)
    c.points([(4, 4), (5, 4), (4, 5)], RED_L)
    c.outline()


add_item('ICON_HEART', heart)


def star(c):
    pts = []
    for i in range(10):
        r = 6.5 if i % 2 == 0 else 3
        a = -math.pi / 2 + i * math.pi / 5
        pts.append((8 + r * math.cos(a), 8.5 + r * math.sin(a)))
    for y in range(CELL):
        for x in range(CELL):
            px_, py_ = x + 0.5, y + 0.5
            inside = False
            j = len(pts) - 1
            for i in range(len(pts)):
                xi, yi = pts[i]
                xj, yj = pts[j]
                if (yi > py_) != (yj > py_) and px_ < (xj - xi) * (py_ - yi) / (yj - yi) + xi:
                    inside = not inside
                j = i
            if inside:
                c.px(x, y, GOLD)
    c.points([(7, 5), (8, 4), (8, 5)], GOLD_L)
    c.outline()


add_item('ICON_STAR', star)


def skull(c):
    c.ellipse(8, 7, 5, 4.6, BONE)
    c.rect(5, 10, 6, 3, BONE)
    c.rect(4, 6, 3, 3, rgb('#2a2434'))
    c.rect(9, 6, 3, 3, rgb('#2a2434'))
    c.px(8, 9, OUT)
    c.points([(6, 12), (8, 12), (10, 12)], BONE_D)
    c.outline()


add_item('ICON_SKULL', skull)


def slash(frame):
    def draw(c):
        arcs = [
            [(3, 3), (4, 3), (5, 4), (6, 5), (7, 6)],
            [(3, 3), (4, 4), (5, 5), (6, 6), (7, 7), (8, 8), (9, 9), (10, 10)],
            [(4, 4), (5, 5), (6, 6), (7, 7), (8, 8), (9, 9), (10, 10), (11, 11), (12, 12)],
        ][frame]
        for (x, y) in arcs:
            c.px(x, y, WHITE)
            if frame >= 1:
                c.px(x + 1, y, rgb('#ffd9a0'))
                c.px(x, y + 1, rgb('#ffd9a0'))
        if frame == 2:
            for (x, y) in [(13, 2), (2, 13), (12, 4), (4, 12)]:
                c.px(x, y, rgb('#ffe9b0'))
    return draw


for i in range(3):
    add_item('FX_SLASH%d' % i, slash(i))


def spark(c):
    for (x, y) in [(8, 3), (8, 4), (8, 11), (8, 12), (3, 8), (4, 8), (11, 8), (12, 8)]:
        c.px(x, y, rgb('#ffe9b0'))
    c.points([(7, 7), (8, 7), (7, 8), (8, 8)], WHITE)
    c.points([(5, 5), (10, 5), (5, 10), (10, 10)], rgb('#ffc060'))


add_item('FX_SPARK', spark)


def arrow_proj(c):
    c.line(1, 8, 12, 8, WOOD_L)
    c.points([(13, 7), (13, 8), (13, 9), (14, 8), (12, 7), (12, 9)], STEEL_L)
    c.points([(1, 7), (2, 7), (1, 9), (2, 9), (0, 6), (0, 10)], RED)
    c.px(0, 8, RED_L)


add_item('FX_ARROW', arrow_proj)


def shadow(c):
    c.ellipse(8, 12.5, 5.5, 2.2, rgba('#000000', 110))
    c.ellipse(8, 12.5, 4, 1.4, rgba('#000000', 60))


add_item('FX_SHADOW', shadow)


def decal_blood(color, dark, seed):
    def draw(c):
        rnd = random.Random(seed)
        for _ in range(26):
            x = int(8 + rnd.gauss(0, 2.6))
            y = int(9 + rnd.gauss(0, 2.0))
            c.px(x, y, color)
        for _ in range(8):
            c.px(int(8 + rnd.gauss(0, 4)), int(9 + rnd.gauss(0, 3)), dark)
    return draw


add_item('DECAL_BLOOD', decal_blood(rgba('#8a1f2a', 200), rgba('#5a1420', 200), 11))
add_item('DECAL_SLIME', decal_blood(rgba('#4c8a2a', 200), rgba('#2e5a1c', 200), 12))


def bones(c):
    c.line(3, 10, 11, 12, BONE_D)
    c.line(4, 12, 12, 9, BONE)
    c.points([(2, 10), (3, 9), (11, 13), (12, 12), (3, 12), (4, 13), (12, 8), (13, 9)], BONE)
    c.ellipse(8, 9.5, 2.2, 1.8, BONE)
    c.points([(7, 9), (9, 9)], OUT)


add_item('DECAL_BONES', bones)


# ---------------------------------------------------------------- png output
def write_png(path, width, height, rows):
    raw = bytearray()
    for row in rows:
        raw.append(0)
        for (r, g, b, a) in row:
            raw += bytes((r, g, b, a))

    def chunk(tag, data):
        body = tag + data
        return struct.pack('>I', len(data)) + body + struct.pack('>I', zlib.crc32(body) & 0xffffffff)

    png = b'\x89PNG\r\n\x1a\n'
    png += chunk(b'IHDR', struct.pack('>IIBBBBB', width, height, 8, 6, 0, 0, 0))
    png += chunk(b'IDAT', zlib.compress(bytes(raw), 9))
    png += chunk(b'IEND', b'')
    with open(path, 'wb') as f:
        f.write(png)


def main():
    root = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
    names = [n for n, _ in SPRITES]
    assert len(set(names)) == len(names), 'duplicate sprite name'
    rows_needed = (len(SPRITES) + COLUMNS - 1) // COLUMNS
    w, h = COLUMNS * CELL, rows_needed * CELL
    pix = [[(0, 0, 0, 0)] * w for _ in range(h)]
    for i, (_, c) in enumerate(SPRITES):
        ox, oy = (i % COLUMNS) * CELL, (i // COLUMNS) * CELL
        for y in range(CELL):
            for x in range(CELL):
                if c.p[y][x] is not None:
                    pix[oy + y][ox + x] = c.p[y][x]
    os.makedirs(os.path.join(root, 'assets'), exist_ok=True)
    write_png(os.path.join(root, 'assets', 'atlas.png'), w, h, pix)

    # soft round light used for torch glow and the player's lantern
    n = 64
    glow = []
    for y in range(n):
        row = []
        for x in range(n):
            d = math.hypot(x + 0.5 - n / 2, y + 0.5 - n / 2) / (n / 2)
            a = max(0.0, 1.0 - d)
            row.append((255, 255, 255, int(255 * a * a)))
        glow.append(row)
    write_png(os.path.join(root, 'assets', 'glow.png'), n, n, glow)

    with open(os.path.join(root, 'src', 'ui', 'SpriteIds.h'), 'w') as f:
        f.write('#pragma once\n// Generated by tools/make_sprites.py - do not edit by hand.\n')
        f.write('const int SPRITE_SIZE = %d;\nconst int ATLAS_COLUMNS = %d;\n' % (CELL, COLUMNS))
        f.write('enum Sprite {\n')
        for n_ in names:
            f.write('    SPR_%s,\n' % n_)
        f.write('    SPR_COUNT\n};\n')
    print('%d sprites -> assets/atlas.png (%dx%d)' % (len(SPRITES), w, h))


if __name__ == '__main__':
    main()
