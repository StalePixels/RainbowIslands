/* Runs the scripts of the things that move, and finds out what touches what. */
#include "objects.h"

#define HI(v)           ((uint8_t)((v) >> 8))
#define COMMON_SCRIPTS  0x6B5D
#define ANIMATIONS      0xD5D8
#define ISLAND          0x40        /* in a script's number: from the island's table */
#define NONE            0xFF
#define VIEW_SPAN       0x20
#define POINTS_KILL     9

#ifndef __SDCC
object_t object[OBJECTS];
uint8_t mark_hero[64], mark_bow[64];
star_t star[STARS];
#endif
uint8_t object_first, object_last, object_free, object_count;
uint8_t hero_object, opener_object, boss_object, star_object, wing_object[2];
uint8_t all_held, shield, boss_hits, boss_bar, boss_was_hit;
uint8_t item_order, plain_order, special_waits;
uint8_t *born_at;
int8_t view_turn;
uint16_t random_at;
uint8_t bit_hero, bit_bow;

static object_t *me;
static uint8_t self;                /* its number */
static uint16_t ip;                 /* where its script is */
static uint8_t gone;

typedef struct { uint8_t x, y, w, h; } area_t;

/* --- the list --- */

static uint16_t script_at(uint8_t n)
{
    uint16_t table = n & ISLAND ? island_scripts : COMMON_SCRIPTS;
    const uint8_t *p = orig(table + 2 * (n & 0x3F));

    return table + (p[0] | (uint16_t)p[1] << 8);
}

object_t *object_make(uint8_t script, uint8_t x, uint8_t y, uint16_t birth)
{
    uint8_t n = object_free, i;
    object_t *o;

    if (object_count == OBJECTS)
        return 0;
    o = &object[n - 1];
    object_free = o->next;
    for (i = 2; i < sizeof *o; ++i)
        ((uint8_t *)o)[i] = 0;
    o->next = object_first;
    o->prev = 0;
    if (object_first)
        object[object_first - 1].prev = n;
    else
        object_last = n;
    object_first = n;
    ++object_count;
    o->script = script_at(script);
    if (script & 0x80) {
        o->heading = 0x80;
        o->flags = OBJ_LEFT;
    }
    o->x = x << 8;
    o->y = y << 8;
    o->birth = birth;
    if (birth)
        births[birth - BIRTHS_AT] |= BIRTH_ALIVE;
    return o;
}

static void take_away(uint8_t n, uint8_t mark)
{
    object_t *o = &object[n - 1];
    uint8_t *p;

    if (o->birth) {
        p = &births[o->birth - BIRTHS_AT];
        *p = mark ? *p | mark : *p & ~BIRTH_ALIVE;
    }
    if (o->next)
        object[o->next - 1].prev = o->prev;
    else
        object_last = o->prev;
    if (o->prev)
        object[o->prev - 1].next = o->next;
    else
        object_first = o->next;
    o->next = object_free;
    object_free = n;
    --object_count;
    gone = 1;
}

/* --- numbers --- */

static uint8_t random_byte(void)
{
    if (!(++random_at & 0x700))
        random_at = (random_at & 0xFF) | 0x300;
    return rom_byte(random_at);
}

/* The steps for a direction and speed. The original makes this table at its start. */
static uint16_t steps[9][7];
static const uint8_t *opcode_sizes, *animations;

void steps_make(void)
{
    const uint8_t *a = orig(0x76A6), *b = orig(0x76B8);
    uint8_t i, j, bit;
    uint16_t factor, times, sum;
    uint32_t next;

    opcode_sizes = orig(0xCA29);
    animations = orig(ANIMATIONS);
    for (i = 0; i < 9; ++i) {
        factor = a[2 * i] | (uint16_t)a[2 * i + 1] << 8;
        for (j = 0; j < 7; ++j) {
            times = b[2 * j] | (uint16_t)b[2 * j + 1] << 8;
            sum = 0;
            for (bit = 0; bit < 16; ++bit) {
                next = 2UL * sum;
                sum = (uint16_t)next;
                if (next > 0xFFFF)
                    break;
                if (times & 0x8000) {
                    next = (uint32_t)sum + factor;
                    sum = (uint16_t)next;
                    if (next > 0xFFFF)
                        break;
                }
                times <<= 1;
            }
            steps[i][j] = sum >> 6;
        }
    }
}

/* There are 32 directions. 0 is to the right, and they go round by way of down. */
static int16_t part(uint8_t direction, uint8_t speed)
{
    uint8_t n = direction & 15;
    int16_t s = steps[n > 8 ? 16 - n : n][speed - 1];

    return direction & 16 ? -s : s;
}

static void direction_steps(uint8_t heading, int16_t *dx, int16_t *dy)
{
    uint8_t d = heading >> 3, speed = heading & 7;

    *dx = *dy = 0;
    if (speed) {
        *dx = part(d + 8, speed);
        *dy = part(d, speed);
    }
}

static void head(uint8_t heading)
{
    me->heading = heading;
    direction_steps(heading, &me->dx, &me->dy);
}

/* --- what is where --- */

static uint8_t wide(const object_t *o, uint16_t x)
{
    return o->w - 1 + ((uint8_t)x >= 0x20);
}

static uint8_t bottom_row(uint16_t y, uint8_t less)
{
    return HI(y + ((me->h - less) << 5));
}

/* Rainbows over the n cells from x, y in one row: a bit for each. */
static uint8_t bows_across(uint8_t x, uint8_t y, uint8_t n)
{
    uint8_t bits = 0, c;

    for (; n; --n, ++x) {
        c = *layer_at(x, y);
        bits = bits << 1 | (c && c < FIRST_ITEM_CELL);
    }
    return bits;
}

static uint8_t bows_down(uint8_t x, uint8_t y, uint8_t n)
{
    uint8_t bits = 0, c;

    for (; n; --n, ++y) {
        c = *layer_at(x, y);
        bits = bits << 1 | (c && c < FIRST_ITEM_CELL);
    }
    return bits;
}

/* The part of an area of cells that the marks can show. Returns 0 when none is. */
static uint8_t shown(uint8_t x, uint8_t y, uint8_t w, uint8_t h, area_t *a)
{
    int8_t up = view_top - 6 - y;
    uint8_t end;

    if (up >= 0) {
        if ((uint8_t)up >= h)
            return 0;
        h -= (uint8_t)up;
        y = 0;
    } else {
        y = -up;
        if (y >= VIEW_SPAN)
            return 0;
        if (h > VIEW_SPAN - y)
            h = VIEW_SPAN - y;
    }
    if (x & 0x80) {
        end = x + w;
        if (end & 0x80 || !end)
            return 0;
        w = end;
        x = 0;
    } else if (x + w > 32) {
        if (x >= 32)
            return 0;
        w = 32 - x;
    }
    a->x = x, a->y = y, a->w = w, a->h = h;
    return 1;
}

/* The middle of a thing, as large as touch_size says: 4 bits for the width, 4 for the height. */
static uint8_t touch_area(const object_t *o, area_t *a)
{
    uint8_t w = o->touch_size >> 4, h = o->touch_size & 15;
    uint8_t x = HI(o->x + ((int8_t)(o->w - w) * 128));
    uint8_t y = HI(o->y + ((int8_t)((o->h >> 3) - h) * 128));

    return shown(x, y, w, h, a);
}

/* The width and the height are in variables of their own. With a->w in the condition of the
 * loop, zsdcc moves its pointer to it on every turn, and the marks are too wide. */
static void mark(uint8_t *marks, uint8_t bit, const area_t *a)
{
    uint8_t w = a->w, h = a->h;
    uint8_t *p = marks + a->x;

    for (; w; --w)
        *p++ |= bit;
    p = marks + 32 + a->y;
    for (; h; --h)
        *p++ |= bit;
}

static uint8_t marked(const uint8_t *marks, const area_t *a)
{
    uint8_t w = a->w, h = a->h, across = 0, down = 0;
    const uint8_t *p = marks + a->x;

    for (; w; --w)
        across |= *p++;
    p = marks + 32 + a->y;
    for (; h; --h)
        down |= *p++;
    return across & down;
}

void marks_clear(void)
{
    uint8_t i;

    for (i = 0; i < 64; ++i)
        mark_hero[i] = mark_bow[i] = 0;
    bit_hero = bit_bow = 1;
}

/* Marks what hits others: he, the opening edge, what he throws. One bit for each. */
void marks_step(void)
{
    uint8_t n;
    object_t *o;
    area_t a;

    marks_clear();
    for (n = object_last; n; n = o->prev) {
        o = &object[n - 1];
        if ((o->touch & (TOUCH_ON | TOUCH_TAKES)) != TOUCH_ON)
            continue;
        if (o->touch_size && !touch_area(o, &a))
            continue;
        if (o->touch_size)
            mark(mark_hero, bit_hero, &a);
        bit_hero <<= 1;
    }
}

/* A rainbow kills in this area. */
void hurt(int8_t x, uint8_t y, uint8_t w, uint8_t h)
{
    area_t a;

    if (shown((uint8_t)x, y, w, h, &a)) {
        mark(mark_bow, bit_bow, &a);
        bit_bow <<= 1;
    }
}

void bow_edge(uint8_t x, uint8_t y, uint8_t how)
{
    object_t *o = &object[opener_object - 1];

    o->y = (y + 2) << 8;
    o->x = (uint8_t)(x + (how & 0x40 ? 4 : 0)) << 8;
    boss_was_hit = 0;
    o->script = script_at((how >> 6) + 5);
    o->flags |= OBJ_SEEN;
    o->touch_size = 0x33;
}

void bow_edge_off(void)
{
    object[opener_object - 1].flags &= ~OBJ_SEEN;
}

static void boss_loses(uint8_t n)
{
    if (!boss_hits)
        return;
    sound(9);
    if (boss_hits > n) {
        boss_hits -= n;
        return;
    }
    boss_hits = 0;
    object[boss_object - 1].flags |= OBJ_HIT;
    object[hero_object - 1].touch_size = 0;
    boss_beaten();
}

static void dies(uint8_t flags, uint8_t why)
{
    me->flags = (me->flags & ~OBJ_MORTAL) | flags;
    score(POINTS_KILL);
    if (why)
        event(why);
}

/* touch: 1 he, 2 the opening edge, 4 what he throws, 8 a falling rainbow, 0x10 a boss. */
static void touches(void)
{
    uint8_t what = me->touch, by;
    area_t a;

    if (!touch_area(me, &a))
        return;
    if (what & 7) {
        by = marked(mark_hero, &a);
        if (by & what & 1) {
            if (!shield) {
                object[hero_object - 1].flags |= OBJ_HIT;
                goto falling;
            }
            if (!(what & 0x10)) {
                dies(OBJ_HIT | OBJ_MORTAL, hero.gear & GEAR_RED ? 11 : 0);
                return;
            }
        }
        if (by & what & 2) {
            if (!(what & 0x10)) {
                dies(OBJ_HIT, 12);
                return;
            }
            if (boss_was_hit & 1)
                return;
            boss_was_hit |= 1;
            boss_loses(1);
        } else if (what & 4 && by & 0xFC) {
            dies(OBJ_HIT | OBJ_MORTAL, hero.gear & GEAR_RED ? 11 : 0);
            return;
        }
    }
falling:
    if (!(what & 8) || !marked(mark_bow, &a))
        return;
    if (what & 0x10) {
        boss_loses(bow_broken);
    } else {
        me->flags |= OBJ_HIT | OBJ_MORTAL;
        event(10);
    }
}

/* --- moving --- */

static void turn(void)
{
    me->dx = -me->dx;
    me->flags ^= OBJ_LEFT;
    me->heading ^= 0x80;
}

/* Where a step across takes it. Returns 0 when that is outside. */
static uint8_t across(uint16_t *to)
{
    if (me->dx)
        me->flags = me->dx < 0 ? me->flags | OBJ_LEFT : me->flags & ~OBJ_LEFT;
    *to = me->x + me->dx;
    return *to < 0x8000 && HI(*to) + me->w < 0x21;
}

static uint16_t across_or_turn(void)
{
    uint16_t to;

    if (!across(&to)) {
        to = me->x;
        turn();
    }
    return to;
}

static void set_x(uint16_t x)
{
    if (!(me->flags & OBJ_HELD))
        me->x = x;
}

static void set_y(uint16_t y)
{
    if (!(me->flags & OBJ_HELD))
        me->y = y;
}

/* The column at the side that it goes to. */
static uint8_t front(uint8_t x)
{
    return me->dx < 0 ? x : x + me->w - 2 + ((uint8_t)me->x >= 0x20);
}

static uint8_t bow_in(uint8_t x, uint8_t y)
{
    uint8_t c = *layer_at(x, y);

    while (c >= FIRST_ITEM_CELL)
        c = under[c];
    return c;
}

/* Along the ground: turns at its end (edge 1), or at a wall (edge 0). And at a rainbow. */
static void walk(uint8_t edge)
{
    uint16_t to = across_or_turn();
    uint8_t x = front(HI(to)), row = bottom_row(me->y + (edge << 8), 1);
    uint8_t is_solid = (*map_at(x, row) & 0x7F) >= solid;

    if (is_solid != edge || bow_in(x, row - edge))
        turn();
    else
        set_x(to);
}

static void fly_across(uint8_t walls)
{
    uint16_t to = across_or_turn();
    uint8_t x = front(HI(to)), y = HI(me->y) + 1, n = me->h >> 3;

    if (!n)
        n = 1;
    /* a wall that it is in already does not turn it */
    if (walls && solid_down(x, y, n) && !solid_down(me->dx < 0 ? x + 1 : x - 1, y, n)) {
        turn();
        return;
    }
    if (bows_down(x, y, n))
        turn();
    else
        set_x(to);
}

static void land(uint16_t to)
{
    me->flags |= OBJ_TRUE;
    me->y = to - (uint8_t)(((me->h & 7) << 5) + (uint8_t)to);
}

/* Ground to land on: solid in this row, and open in the row over it. */
static uint8_t ground(uint8_t row)
{
    uint8_t n = wide(me, me->x), x = HI(me->x);

    return solid_across(x, row - 1, n) ? 0 : solid_across(x, row, n);
}

enum { ON_ANY, ON_WHOLE, ON_BOTH, ON_BOWS };

static void fly_down(uint8_t on)
{
    uint16_t to = me->y + me->dy;
    uint8_t row = bottom_row(to, 0), n = wide(me, me->x), bits;

    if (me->dy < 0) {
        if (on >= ON_BOTH && bows_across(HI(me->x), HI(to), n)) {
            me->y = to - 2 * me->dy;
            me->x -= me->dx;
            return;
        }
        set_y(to);
        return;
    }
    if (on != ON_BOWS) {
        bits = ground(row);
        if (bits && (on != ON_WHOLE || bits == (uint8_t)((1 << n) - 1))) {
            land(to);
            return;
        }
    }
    if (on >= ON_BOTH && bows_across(HI(me->x), row - 1, n))
        land(to);
    else
        set_y(to);
}

/* Until it comes to anything. */
static void fly_free(void)
{
    uint16_t to = me->y + me->dy;
    uint8_t row = bottom_row(to, 0) - 1, n = wide(me, me->x);

    if (solid_across(HI(me->x), row, n) || bows_across(HI(me->x), row, n))
        me->flags |= OBJ_TRUE;
    else
        set_y(to);
}

/* Makes the first rainbow in its way fade. Returns 0 when there is none. */
static uint8_t break_bow(void)
{
    uint8_t row = me->dy < 0 ? HI(me->y) : bottom_row(me->y, 1);
    uint8_t x = HI(me->x), n = wide(me, me->x), c;
    rainbow_t *b;

    for (; n; --n, ++x) {
        c = bow_in(x, row);
        if (!c)
            continue;
        b = &rainbow[(uint8_t)(c - 1) / PER_RAINBOW];
        c = b->state & BOW_STATE;
        if (c == BOW_WHOLE || c == BOW_FLASHES) {
            b->state = (b->state & ~BOW_STATE) | BOW_FADES;
            b->time = 6;
        }
        return 1;
    }
    return 0;
}

/* One of 32 directions, from it to him: only 4 in each eighth. */
static uint8_t towards_hero(void)
{
    const object_t *h = &object[hero_object - 1];
    uint8_t e = HI(h->x) - HI(me->x), d = HI(h->y) - HI(me->y), b = 0, c = 4, a;

    if (HI(h->x) < HI(me->x)) {
        e = -e;
        b = 0x0F;
    }
    if (HI(h->y) < HI(me->y)) {
        d = -d;
        b ^= 0x1F;
    }
    if (e <= d) {
        a = e;
        e = d;
        d = a;
        b ^= 7;
    }
    a = e * 4;
    d *= 4;
    while (--c) {
        a -= e;
        if (a < d)
            break;
    }
    return (uint8_t)((c ^ b) << 3);
}

/* --- the script --- */

static void leave_item(uint8_t kind, uint8_t time)
{
    item_make(kind, time, HI(me->x), HI(me->y) + 1, 0);
}

/* The next in a fixed order, then the special item that waits, then plain ones and crystals. */
static void next_item(void)
{
    uint8_t kind = *orig(0xCE9B + item_order++);

    if (kind & 0x80) {
        item_order = 0;
        kind = special_waits;
        special_waits = 0;
    }
    if (!kind) {
        if (!(me->flags & OBJ_MORTAL)) {
            kind = plain_order++;
            if (kind >= 0x27)
                plain_order = 0;
        } else {
            kind = FIRST_CRYSTAL + (uint8_t)((HI(me->x) & 31) * 2) / 9;
        }
    }
    leave_item(kind, 5);
}

void stars_start(uint8_t x, uint8_t y, uint8_t which)
{
    const uint8_t *p = orig(which ? 0xE4BA : 0xE4C2);
    object_t *o = &object[star_object - 1];
    uint8_t i;

    if (x >= 32)
        return;
    o->script = script_at(which ? 13 : 12);
    o->x = (o->x & 0xFF) | x << 8;
    o->y = (o->y & 0xFF) | y << 8;
    for (i = 0; p[i]; ++i) {
        direction_steps(p[i], &star[i].dx, &star[i].dy);
        star[i].x = x << 8;
        star[i].y = y << 8;
    }
}

static void stars_fly(uint8_t n)
{
    area_t a;
    uint8_t i;

    for (i = 0; i < n; ++i) {
        star[i].x += star[i].dx;
        star[i].y += star[i].dy;
        if (shown(HI(star[i].x) - 1, HI(star[i].y) - 1, 4, 4, &a))
            mark(mark_hero, bit_hero, &a);
    }
    bit_hero <<= 1;
}

static void make(uint8_t script, uint8_t heading)
{
    object_t *o = object_make(script | (me->flags & OBJ_LEFT) << 7, HI(me->x), HI(me->y), 0);

    if (o) {
        o->heading = heading;
        direction_steps(heading, &o->dx, &o->dy);
    }
}

/* His own step. hero_t has what only he has. */
static void hero_step(void)
{
    uint8_t top;

    hero.x = me->x;
    hero.y = me->y;
    hero.dx = me->dx;
    hero.sprite = me->sprite;
    hero.flags = me->flags & (FLAG_LEFT | FLAG_MOVES);
    rainbows_make();
    hero_think();
    hero_move();
    top = view_top - 4;
    if (HI(hero.y) <= top) {
        hero.y = (hero.y & 0xFF) | top << 8;
        hero.state = DROP;
        hero.sprite = 4;
        hero.flags &= ~FLAG_MOVES;
    }
    me->x = hero.x;
    me->y = hero.y;
    me->dx = hero.dx;
    me->sprite = hero.sprite;
    me->flags = (me->flags & ~(FLAG_LEFT | FLAG_MOVES)) | hero.flags;
    items_free(HI(me->x), HI(me->y), 3, 3);
    if (!shield) {
        me->flags |= OBJ_SEEN;
    } else {
        if (shield != NONE)
            --shield;
        me->flags ^= OBJ_SEEN;
    }
}

static void tests(uint8_t what)
{
    uint8_t row = HI(me->y), rows = me->h >> 3;
    uint8_t top;

    if (what & 0x01 && round_flags & ROUND_ENDS)
        me->timer = 1;
    if (what & 0x02 && !in_view(row, rows)) {
        take_away(self, 0);
        return;
    }
    if (what & 0x04) {
        top = view_top - 6;
        if (top >= row) {
            me->y += 0x100;
        } else if ((uint8_t)(row - top + rows) >= VIEW_SPAN) {
            take_away(self, 0);
            return;
        }
    }
    if (what & 0x08)
        me->flags = all_held ? me->flags | OBJ_HELD : me->flags & ~OBJ_HELD;
    if (what & 0x10 && round_flags & ROUND_GOAL) {
        take_away(self, BIRTH_GONE);
        return;
    }
    if (what & 0x20 && round_flags & ROUND_KILLS)
        me->flags |= OBJ_MORTAL | OBJ_HIT;
    if (what & 0x40 && (HI(me->x) >= 0x20 || HI(me->x) + me->w >= 0x80))
        take_away(self, 0);
}

/* Is there something to stand on in the 12 rows over it, when he is higher? */
static void look_up(void)
{
    uint8_t y = HI(me->y), row = y & 63, n;

    if (HI(object[hero_object - 1].y) >= HI(me->y))
        return;
    for (n = 0; n < 12; ++n) {
        /* over the ring of the map the original reads the layer: a fault of its own */
        uint8_t c = row >= n ? *map_at(HI(me->x), y - n) : *layer_at(HI(me->x), row - n);

        if ((c & 0x7F) >= solid) {
            me->count_a = n + 8;
            me->flags |= OBJ_TRUE;
            return;
        }
    }
}

static void follow_boss(uint8_t place)
{
    const object_t *b = &object[boss_object - 1];
    uint8_t right = ((place >> 7) ^ b->flags) & 1;

    me->x = b->x + ((right ? place & 7 : 0) << 8);
    me->y = b->y;
    me->flags = (b->flags & OBJ_LEFT) | OBJ_SEEN | (b->flags & OBJ_RED ? OBJ_TRUE : 0);
}

static void bar_step(void)
{
    uint8_t up = boss_bar < boss_hits, n;

    if (boss_bar == boss_hits)
        return;
    n = (up ? ++boss_bar : boss_bar--) + 6;
    map_change(n, view_top + 1, up ? 0x16 : 0x18);
    map_change(n, view_top + 2, up ? 0x17 : 0x18);
}

static void jump_if(uint8_t yes)
{
    int8_t by = (int8_t)*orig(ip);

    ip += yes ? by : 1;
}

/* Runs one opcode. ip is at its operands. */
static void run(uint8_t op)
{
    const uint8_t *p = orig(ip);
    const object_t *h = &object[hero_object - 1];
    uint8_t a = p[0], b = p[1], i;
    int16_t v;

    switch (op) {
    case 0x00:
        me->w = a;
        me->h = b;
        if (!(me->flags & OBJ_SEEN))
            me->y = (me->y & 0xFF00) | (uint8_t)((-b & 7) << 5);
        me->sprite_base = me->sprite = p[2];
        me->flip_base = p[3];
        me->flags |= OBJ_SEEN;
        break;
    case 0x01: me->timer = a; me->timer_script = b; break;
    case 0x02:
        me->anim = a;
        me->flip_base = b;
        me->anim_time = 1;
        me->anim_step = 0;
        me->flags |= OBJ_ANIMATED;
        break;
    case 0x03: me->sprite_base = me->sprite = a; break;
    case 0x04: me->touch = a; me->touch_size = b; me->hit_script = p[2]; break;
    case 0x05: me->touch &= ~TOUCH_ON; break;
    case 0x06: me->sprite = a; break;
    case 0x07: me->flags |= a; break;
    case 0x08: me->flags &= a; break;
    case 0x09: round_flags |= a; break;
    case 0x0A: round_flags &= a; break;
    case 0x0B: tests(a); break;
    case 0x0C: break;                   /* a pause of the original's processor */
    case 0x0D:
        me->x += (int8_t)a * 32;
        me->y += (int8_t)b * 32;
        break;
    case 0x0E: head(a); break;
    case 0x0F: head(me->heading + a); break;
    case 0x10: head((me->heading & 0xF8) | a); break;
    case 0x11: head(towards_hero() | (me->heading & 7)); break;
    case 0x12:
        if ((me->x >= h->x) != (me->flags & OBJ_LEFT))
            turn();
        break;
    case 0x13:
        me->flags &= ~OBJ_TRUE;
        if ((uint16_t)(h->y + a * 32) < me->y)
            me->flags |= OBJ_TRUE;
        break;
    case 0x14:
        me->flags &= ~OBJ_TRUE;
        i = HI(h->y) + a;
        if (i < HI(me->y)) {
            i = HI(me->y) - i;
            me->dy = -me->dy;
        } else {
            i -= HI(me->y);
        }
        me->count_a = i * b;
        if (!me->count_a)
            me->flags |= OBJ_TRUE;
        break;
    case 0x15: me->dx = (int16_t)(a | b << 8); break;
    case 0x16:
        v = (int16_t)(a | b << 8);
        me->dx = me->flags & OBJ_LEFT ? -v : v;
        break;
    case 0x17: head(me->flags & OBJ_LEFT ? b : a); break;
    case 0x18: me->dy = (int16_t)(a | b << 8); break;
    case 0x19: me->dy = -me->dy; break;
    case 0x1A:
        v = me->dy + a;
        me->dy = v >= b << 5 ? b << 5 : v;
        break;
    case 0x1B: {
        uint16_t to;

        across(&to);
        set_x(to);
        break;
    }
    case 0x1C: set_x(across_or_turn()); break;
    case 0x1D: walk(1); break;
    case 0x1E: walk(0); break;
    case 0x1F: fly_across(1); break;
    case 0x20: fly_across(0); break;
    case 0x21:
        fly_across(1);
        if (break_bow())
            me->flags |= OBJ_HIT;
        break;
    case 0x22: set_y(me->y + me->dy); break;
    case 0x23: fly_down(ON_ANY); break;
    case 0x24: fly_down(ON_WHOLE); break;
    case 0x25: fly_down(ON_BOTH); break;
    case 0x26: fly_down(ON_BOWS); break;
    case 0x27: fly_free(); break;
    case 0x28: set_y(me->y + me->dy); break_bow(); break;
    case 0x29:
        fly_down(ON_ANY);
        if (break_bow())
            me->flags |= OBJ_HIT;
        break;
    case 0x2A:
        set_y(me->y + me->dy);
        if (break_bow())
            me->flags |= OBJ_HIT;
        break;
    case 0x2B:
        me->flags &= ~OBJ_TRUE;
        if (HI(me->y) > (uint8_t)(view_top + 0x11)) {
            me->y = (uint8_t)(view_top + 0x11) << 8;
            me->flags |= OBJ_TRUE;
        }
        break;
    case 0x2C:
        me->x = h->x + 8 * me->dx + 0x100;
        me->y = h->y + 8 * me->dy + 0x100;
        break;
    case 0x2D: me->x = (me->x + 0x80) & 0xFF00; break;
    case 0x2E: jump_if(1); break;
    case 0x2F: jump_if(me->flags & OBJ_TRUE); break;
    case 0x30: jump_if(!(me->flags & OBJ_TRUE)); break;
    case 0x31: me->count_a = a; ++ip; break;
    case 0x32: me->count_b = a; ++ip; break;
    case 0x33: jump_if(--me->count_a); break;
    case 0x34: jump_if(--me->count_b); break;
    case 0x35:
        if (me->birth)
            births[me->birth - BIRTHS_AT] |= BIRTH_GONE;
        break;
    case 0x36: take_away(self, BIRTH_GONE); break;
    case 0x37: take_away(self, 0); break;
    case 0x38:                          /* a fan: kind, how far apart, how many */
        a = (me->heading & 0xF8) - ((uint8_t)((p[2] - 1) * b) >> 1);
        for (i = p[2]; i; --i, a += b)
            make(p[0], a);
        break;
    case 0x39: make(a, b); break;
    case 0x3A: next_item(); break;
    case 0x3B: leave_item(random_byte() & 15, NONE); break;
    case 0x3C: stars_fly(a); break;
    case 0x3D: hero_step(); break;
    case 0x3E: items_free(HI(me->x) - 1, HI(me->y) - 1, 5, 5); break;
    case 0x3F: look_up(); break;
    case 0x40: me->count_a = (random_byte() & a) + 1; break;
    case 0x41:
        me->x = (me->x & 0xFF) | (uint8_t)((random_byte() & a) + b) << 8;
        me->y = (me->y & 0xFF) | (uint8_t)(view_top - 4) << 8;
        break;
    case 0x42: flash_view(); break;
    case 0x43: big_boss(me); break;
    case 0x44: follow_boss(a); break;
    case 0x45: boss_hits = a; break;
    case 0x46: bar_step(); break;
    case 0x47:                          /* only when the crystals came in their order */
        if (hero.gear & GEAR_ORDER)
            item_make(a, NONE, 15, view_top + b, 0);
        break;
    case 0x48: sound(a); break;
    }
}

static void script_step(void)
{
    uint8_t op;

    me->flags &= ~OBJ_TRUE;
    ip = me->script;
    do {
        op = *orig(ip++);
        run(op & 0x7F);
        if (gone)
            return;
        ip += opcode_sizes[2 * (op & 0x7F) + 1] >> 5;
    } while (!(op & 0x80));
    if (!--me->timer && me->timer_script) {
        op = me->timer_script;
        me->timer_script = 0;
        ip = script_at(op);
    } else if (me->flags & OBJ_HIT) {
        me->flags &= ~OBJ_HIT;
        me->touch &= ~TOUCH_ON;
        ip = script_at(me->hit_script);
    }
    me->script = ip;
}

static void animate(void)
{
    const uint8_t *p;

    if (--me->anim_time)
        return;
    for (;;) {
        p = animations + (uint8_t)(me->anim + me->anim_step);
        if (!(p[0] & 0x80))
            break;
        if (p[0] & 0x7F) {
            me->flags ^= OBJ_LEFT;
            ++me->anim_step;
        } else {
            me->anim_step = 0;
        }
    }
    me->sprite = p[0] + me->sprite_base;
    me->anim_time = p[1];
    me->anim_step += 2;
}

void objects_step(void)
{
    for (self = object_last; self; self = me->prev) {
        me = &object[self - 1];
        gone = 0;
        if ((me->touch & (TOUCH_ON | TOUCH_TAKES)) == (TOUCH_ON | TOUCH_TAKES))
            touches();
        if (me->flags & OBJ_ANIMATED)
            animate();
        script_step();
    }
}

/* --- births --- */

static void birth(uint8_t *p)
{
    uint8_t x = p[1], what = p[2], n;
    uint16_t at = (uint16_t)(p + 1 - births) + BIRTHS_AT;

    if (x & (BIRTH_ALIVE | BIRTH_GONE))
        return;
    if (what & 0x80) {
        object_make((what & 0x7F) | (x & 0x80), x & 0x7F, p[0], at);
        return;
    }
    x &= 0x7F;
    n = what & 0x70;
    do {                                /* a row of the same item */
        if (!item_make(*orig(0xEF15 + (what & 15)), 20, x, p[0], at))
            return;
        x += 2;
        n = (n - 0x10) & 0x70;
    } while (n);
    p[1] |= BIRTH_ALIVE;
}

/* What comes into view when the view moves is born. */
void births_step(void)
{
    uint8_t row, *p;

    if (!view_turn)
        return;
    row = view_turn < 0 ? view_top - 4 : view_top + 20;
    if (!births_find(&born_at, row))
        return;
    for (p = born_at; *p == row; p += 3)
        birth(p);
    born_at = p;
}
