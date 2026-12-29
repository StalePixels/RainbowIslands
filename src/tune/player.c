/* Tunes give notes to the instruments. Instruments and effects are the same thing: a pitch
 * that moves in steps, with an envelope. */
#include "player.h"

#define NOTES           0xD86D
#define LENGTHS         0xD887
#define PATTERNS        0xD895
#define SPEEDS          0xD8FD
#define TUNES           0xD903
#define ENVELOPES       0xDE37
#define EFFECT_TABLE    0xDE8F
#define INSTRUMENTS     12          /* the first of them */

/* The bytes of a voice. The first 12 are those of its effect. */
enum {
    PITCH = 0, STEP = 2, STEPS = 4, TIMES, REPEAT, AGAIN = 7, SPEED = 9, FOLLOWS, SHAPE,
    ACTIVE, NEXT, BIT,
    ATTACK_TIME = 16, ATTACK, DECAY_TIME, DECAY, HOLD_TIME, RELEASE, KINDS, STAGE,
    AT = 24, LENGTH = 26, INSTRUMENT, WAIT, SLIDE, LAST, LEVEL, STEPS_LEFT, SPEED_LEFT
};
/* LAST is two bytes: the high one is LEVEL too. The original has it so, and slides sound like it. */

#define BACK_TO_START   1
#define TURNS           2
#define SWAPS           4

sound_ram_t sound_ram;
uint8_t effect_wish, tune_wish, tune_again, sound_off, mixer;

static const uint8_t *row;          /* the tune: a pattern for each voice */
static uint8_t playing, speed, speed_left;

static uint8_t *voice(uint8_t n)
{
    return sound_ram.voices + n * VOICE_BYTES;
}

static uint8_t *effect(uint8_t n)
{
    return (uint8_t *)&sound_ram + n * EFFECT_BYTES;
}

static uint16_t get(const uint8_t *p)
{
    return p[0] | (uint16_t)p[1] << 8;
}

static void set(uint8_t *p, uint16_t v)
{
    p[0] = v;
    p[1] = v >> 8;
}

static void voice_off(uint8_t *v)
{
    mixer |= v[BIT];
    ay_write(7, mixer);
    v[ACTIVE] = v[NEXT] = v[SLIDE] = 0;
}

void player_silence(void)
{
    uint8_t i;

    playing = 0;
    for (i = 0; i < VOICES; ++i)
        voice_off(voice(i));
}

void player_open(void)
{
    const uint8_t *p = sound_data(EFFECT_TABLE);
    uint8_t i;

    for (i = 0; i < sizeof sound_ram.effects; ++i)
        sound_ram.effects[i] = *p++;
    for (i = 0; i < sizeof sound_ram.voices; ++i)
        sound_ram.voices[i] = 0;
    for (i = 0; i < VOICES; ++i)
        voice(i)[BIT] = 0x09 << i;
    mixer = 0x3F;
    player_silence();
}

static void tune_start(uint8_t n)
{
    if (sound_off)
        return;
    player_silence();
    speed = speed_left = sound_data(SPEEDS)[n];
    row = sound_data(get(sound_data(TUNES + 2 * n)));
    playing = 1;
}

#ifndef __SDCC
/* For the test: goes on where the original is. */
void player_state(const uint8_t *at, const uint8_t *mode, const uint8_t *s, const uint8_t *left)
{
    row = sound_data(get(at));
    playing = mode[0] == 0x44 ? 1 : mode[0] == 0x79 ? 2 : 0;
    speed = *s;
    speed_left = *left;
}
#endif

/* Gives each voice its next pattern. Returns 0 at the end of the tune. */
static uint8_t row_start(void)
{
    uint8_t i;

    for (i = 0; i < VOICES; ++i) {
        if (*row == 0xFF) {
            tune_wish = tune_again;
            if (!tune_again)
                player_silence();
            return 0;
        }
        voice(i)[AT] = 0;
        set(voice(i) + AT, get(sound_data(PATTERNS + 2 * *row++)));
        voice(i)[WAIT] = 1;
    }
    playing = 2;
    return 1;
}

static void note(uint8_t *v, uint8_t c)
{
    uint16_t pitch = get(sound_data(NOTES + 2 * (c >> 4))) >> (c & 7), was;
    uint8_t *e = effect(v[INSTRUMENT]);

    was = v[SLIDE] ? get(v + LAST) : pitch;
    set(e + PITCH, was);
    set(v + LAST, pitch);
}

/* Reads a voice's pattern to its next note. Returns 0 when the pattern ends. */
static uint8_t voice_read(uint8_t *v)
{
    const uint8_t *p = sound_data(get(v + AT)), *start = p;
    uint8_t c, n;

    for (;;) {
        c = *p++;
        n = c & 0x0F;
        if (!c)
            return 0;
        if (c < 0xC0) {
            note(v, c);
            v[NEXT] = v[INSTRUMENT] + 1;
            break;
        }
        if (c < 0xCF) {
            v[LENGTH] = sound_data(LENGTHS)[n];
        } else if (c == 0xCF) {
            break;
        } else if (c < 0xE0) {
            v[NEXT] = n + 1;
            break;
        } else if (c < 0xF0) {
            v[INSTRUMENT] = n + INSTRUMENTS;
        } else {
            v[SLIDE] = n;
        }
    }
    set(v + AT, get(v + AT) + (uint16_t)(p - start));
    v[WAIT] = v[LENGTH];
    return 1;
}

static void tune_step(void)
{
    uint8_t i;

    if (playing == 1 && !row_start())
        return;
    if (--speed_left)
        return;
    speed_left = speed;
    for (i = 0; i < VOICES; ++i) {
        if (--voice(i)[WAIT])
            continue;
        if (!voice_read(voice(i))) {
            if (row_start())
                --speed_left;
            return;
        }
    }
}

static void voice_start(uint8_t *v)
{
    const uint8_t *shape;
    uint8_t i;

    v[ACTIVE] = v[NEXT];
    for (i = 0; i < EFFECT_BYTES; ++i)
        v[i] = effect(v[NEXT] - 1)[i];
    v[NEXT] = 0;
    shape = sound_data(ENVELOPES + 8 * v[SHAPE]);
    for (i = 0; i < 8; ++i)
        v[ATTACK_TIME + i] = shape[i];
    v[STEPS_LEFT] = v[STEPS];
    v[SPEED_LEFT] = v[SPEED];
    if (!(v[REPEAT] & SWAPS)) {
        v[AGAIN] = v[PITCH];
        v[AGAIN + 1] = v[PITCH + 1];
    }
    v[LEVEL] = 0;
    mixer = (mixer | v[BIT]) & ~(v[KINDS] & v[BIT]);
    ay_write(7, mixer);
}

static void voice_ends(uint8_t *v)
{
    voice_off(v);
    v[NEXT] = v[FOLLOWS];
}

/* The volume. Returns 0 when the sound has died away. */
static uint8_t envelope(uint8_t *v, uint8_t n)
{
    uint8_t down;

    switch (v[STAGE]) {
    case 1:
        if (!--v[ATTACK_TIME])
            ++v[STAGE];
        down = v[LEVEL] + v[ATTACK];
        v[LEVEL] = down < v[LEVEL] ? 0xFF : down;
        break;
    case 3:
        if (!--v[HOLD_TIME])
            ++v[STAGE];
        return 1;
    default:
        if (v[STAGE] == 2) {
            if (!--v[DECAY_TIME])
                ++v[STAGE];
            down = v[DECAY];
        } else {
            down = v[RELEASE];
        }
        if (v[LEVEL] < down)
            return 0;
        v[LEVEL] -= down;
    }
    ay_write(8 + n, v[LEVEL] >> 4);
    return 1;
}

static void voice_step(uint8_t *v, uint8_t n)
{
    uint16_t pitch;
    int16_t to;
    uint8_t i;

    if (v[NEXT])
        voice_start(v);
    else if (!v[ACTIVE])
        return;
    if (!envelope(v, n)) {
        voice_ends(v);
        return;
    }
    pitch = get(v + PITCH);
    ay_write(2 * n, (uint8_t)(pitch >> 3));
    ay_write(2 * n + 1, pitch >> 11);
    if (v[SLIDE]) {
        to = get(v + LAST) - pitch;
        for (i = v[SLIDE]; i; --i)
            to >>= 1;
        pitch += to;
    } else {
        pitch += get(v + STEP);
    }
    if (--v[SPEED_LEFT])
        return;
    v[SPEED_LEFT] = v[SPEED];
    set(v + PITCH, pitch);
    if (--v[STEPS])
        return;
    if (!--v[TIMES]) {
        v[ACTIVE] = 0;
        voice_ends(v);
        return;
    }
    if (v[REPEAT] & SWAPS) {
        pitch = get(v + AGAIN);
        set(v + AGAIN, get(v + PITCH));
        set(v + PITCH, pitch);
    } else if (v[REPEAT]) {
        if (v[REPEAT] & TURNS)
            set(v + STEP, 0u - get(v + STEP));
        if (v[REPEAT] & BACK_TO_START)
            set(v + PITCH, get(v + AGAIN));
    }
    v[STEPS] = v[STEPS_LEFT];
}

/* An effect takes the first voice when that has nothing, a note, or an effect of no higher number. */
static void effect_take(void)
{
    uint8_t now = voice(0)[ACTIVE], b = effect_wish;

    effect_wish = 0;
    if (now && (b < 13 ? now < 13 && now > b : now < 13))
        return;
    voice(0)[NEXT] = b;
}

void player_step(void)
{
    uint8_t n;

    if (tune_wish) {
        n = tune_wish;
        tune_wish = 0;
        tune_again = n & 0x80 ? n : 0;
        tune_start((n - 1) & 0x7F);
    }
    effect_take();
    if (playing)
        tune_step();
    for (n = 0; n < VOICES; ++n)
        voice_step(voice(n), n);
}
