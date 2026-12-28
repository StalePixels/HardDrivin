/* The original's pass in a Z80 core, and ours, side by side. usage: host MEMORY SEED PASSES TRACK LEFT MANUAL [-v] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "z80.h"
#include "rules.h"

uint8_t orig[65536];
static uint8_t m[65536], rows[8];
static uint8_t rd(void *u, uint16_t a) { (void)u; return m[a]; }
static void wr(void *u, uint16_t a, uint8_t v) { (void)u; if (a >= 0x4000) m[a] = v; }
static uint8_t in(z80 *z, uint8_t p)
{
    uint8_t r = 0xFF;
    if (p == 0xFE)
        for (int i = 0; i < 8; i++)
            if (!(z->b >> i & 1)) r &= rows[i];
    return r;
}
static void out(z80 *z, uint8_t p, uint8_t v) { (void)z; (void)p; (void)v; }
static z80 cpu;
static int call(uint16_t a)             /* 0: the time is over */
{
    cpu.sp = 0xFFFC; m[0xFFFC] = 0x34; m[0xFFFD] = 0x12; cpu.pc = a;
    for (long n = 0; cpu.pc != 0x1234; n++) {
        if (cpu.pc == 0xFF41) return 0;
        if (n > 20000000) { printf("the original does not return, pc %04x\n", cpu.pc); exit(2); }
        z80_step(&cpu);
    }
    return 1;
}
#define W(a) ((int16_t)(m[a] | m[(a) + 1] << 8))
static int bad;
static void same(const char *name, int ours, int theirs)
{
    if (ours != theirs) { printf(" %s %d, original %d;", name, ours, theirs); bad++; }
}
static void compare(void)
{
#define S(f, a) same(#f, f, W(a))
#define C(f, a) same(#f, (uint8_t)(f), m[a])
    S(drive.at.x, 0xA988); S(drive.at.y, 0xA98A); S(drive.at.z, 0xA98C);
    C(drive.at.pitch, 0xA98F); C(drive.at.yaw, 0xA990); C(drive.at.roll, 0xA991); C(drive.yaw_part, 0xA9A5);
    S(drive.vx, 0xA99C); S(drive.vy, 0xA99E); S(drive.vz, 0xA9A0);
    C(drive.turn_pitch, 0xA9A2); C(drive.turn_yaw, 0xA9A3); C(drive.turn_roll, 0xA9A4); C(drive.turn_part, 0xA9A6);
    C(drive.steer, 0x96AC); S(drive.speed, 0x965B); S(drive.rpm, 0x96AD); C(drive.gear, 0x96AB); C(drive.grip, 0x965D);
    C(drive.off_road, 0x951E); C(drive.loop, 0x955B); C(race.crash, 0x958B); C(race.ticks, 0x950B); C(race.seconds, 0x950C);
    C(race.minutes, 0x950D); C(race.off_time, 0x951F); C(race.start, 0x91DC); C(race.late, 0x91DD); C(race.gate, 0x91CC);
    C(race.score[0], 0x951B); C(race.score[1], 0x951C); C(race.score[2], 0x951D);
    C(race.lap[0], 0x954B); C(race.lap[1], 0x954C); C(race.lap[2], 0x954D); C(race.won, 0x960F);
    C(race.off_note, 0x91CE); C(race.gate_note, 0x91CF);
    for (int i = 0; i < CARS; i++) {
        char n[20];
        sprintf(n, "car %d node", i); same(n, cars[i].node, (uint16_t)W(0x900A + 16 * i));
        sprintf(n, "car %d phase", i); same(n, cars[i].phase, m[0x900C + 16 * i]);
        sprintf(n, "car %d speed", i); same(n, cars[i].speed, m[0x900D + 16 * i]);
        int a = 0xA9A7 + 10 * i;
        sprintf(n, "car %d x", i); same(n, things[i].at.x, W(a));
        sprintf(n, "car %d y", i); same(n, things[i].at.y, W(a + 2));
        sprintf(n, "car %d z", i); same(n, things[i].at.z, W(a + 4));
        sprintf(n, "car %d yaw", i); same(n, (uint8_t)things[i].at.yaw, m[a + 8]);
    }
}
/* Steers for the node of a path that is some way ahead. */
static int target = 1;
static uint8_t pilot(int track, int wild)
{
    static const int first[2] = { 0x7282, 0x7282 };
    uint8_t k = KEY_GAS;
    const node_t *n; double dx, dz, a;
    (void)track; (void)first;
    int lo = target, best = lo; double bd = 1e9;
    for (int i = lo - 3; i < lo + 12; i++) {
        int j = (i + 362) % 362; n = path_nodes(0x7282 + 9 * j);
        dx = n->x - drive.at.x; dz = n->z - drive.at.z; double d = dx * dx + dz * dz;
        if (d < bd) bd = d, best = i;
    }
    if (race.off_note) { bd = 1e18; for (int i = 0; i < 362; i++) { n = path_nodes(0x7282 + 9 * i); dx = n->x - drive.at.x; dz = n->z - drive.at.z; double d = dx * dx + dz * dz; if (d < bd) bd = d, best = i; } }
    target = best;
    n = path_nodes(0x7282 + 9 * ((target + 1 + (drive.speed > 150) + 362) % 362));
    dx = n->x - drive.at.x; dz = n->z - drive.at.z;
    a = atan2(dx, dz) * 128 / M_PI - drive.at.yaw;
    while (a > 128) a -= 256;
    while (a < -128) a += 256;
    double want = a * 9;
    if (want > 100) want = 100;
    if (want < -100) want = -100;
    if (drive.steer < want - 15) k |= KEY_RIGHT; else if (drive.steer > want + 15) k |= KEY_LEFT;
    if (fabs(a) > 6 && drive.speed > 120) k = (k & ~KEY_GAS) | KEY_BRAKE;
    if (wild) k ^= 1 << rand() % 7;
    return k;
}
int main(int argc, char **argv)
{
    int seed = atoi(argv[2]), passes = atoi(argv[3]), wildness = atoi(argv[4]), verbose = argc > 7, worst = 0;
    FILE *f = fopen(argv[1], "rb");
    if (!f || !fread(orig + 0x5DC0, 1, 0xFF78 - 0x5DC0, f)) return 2;
    fclose(f);
    memcpy(m, orig, 65536);
    /* No engine sound, and no replay: only what it leaves. */
    m[0x9E7E] = m[0x9E7F] = m[0x9E80] = 0;
    { static const uint8_t p[] = { 0xAF, 0x32, 0x8B, 0x95, 0xC3, 0xE0, 0xE9 }; memcpy(m + 0xF5D5, p, sizeof p); }
    z80_init(&cpu); cpu.read_byte = rd; cpu.write_byte = wr; cpu.port_in = in; cpu.port_out = out;
    srand(seed);
    m[0x950F] = race.left_side = atoi(argv[5]);
    m[0x96AF] = drive.manual = atoi(argv[6]);
    m[0x91DE] = 0xC0; m[0x91DF] = 1; drive.top = 0x1C0;
    race.best[0] = orig[0x964B]; race.best[1] = orig[0x964C]; race.best[2] = orig[0x964D];
    traffic_read();
    call(0xE1F8); race_start();
    for (int a = 0xAAD3; a <= 0xAAE3; a += 8) orig[a] = m[a];
    track_near();
    memset(rows, 0xFF, 8);
    int gates = 0, laps = 0, crashes = 0, again = 0, slides = 0, airs = 0, loops = 0;
    for (int n = 0; n < passes; n++) {
        keys = n < 3 ? 0 : pilot(0, rand() % 100 < wildness);
        if (rand() % 400 < wildness) keys |= KEY_ABORT;
        memset(rows, 0xFF, 8);
        if (keys & KEY_GAS) rows[2] &= ~1;
        if (keys & KEY_UP) rows[2] &= ~2;
        if (keys & KEY_BRAKE) rows[1] &= ~1;
        if (keys & KEY_DOWN) rows[1] &= ~2;
        if (keys & KEY_LEFT) rows[5] &= ~2;
        if (keys & KEY_RIGHT) rows[5] &= ~1;
        if (keys & KEY_CENTRE) rows[7] &= ~1;
        if (keys & KEY_ABORT) rows[4] &= ~1;
        if (wildness & 1 && n % 70 == 69 && !race.crash && !drive.loop) {       /* to some place on the path */
            int i = rand() % 361, v = rand() % 330;
            const node_t *p = path_nodes(0x7282 + 9 * i);
#define PUT(a, v) (m[a] = (uint8_t)(v), m[(a) + 1] = (uint16_t)(v) >> 8)
            target = i;
            drive.at.x = p->x; drive.at.y = p->y - 80 - rand() % 2 * 30; drive.at.z = p->z;
            drive.at.pitch = p->pitch; drive.at.yaw = p->yaw; drive.at.roll = p->roll;
            drive.vx = v * sin(p->yaw * M_PI / 128); drive.vz = v * cos(p->yaw * M_PI / 128); drive.speed = v; drive.vy = 0; drive.rpm = 7500;
            PUT(0xA988, drive.at.x); PUT(0xA98A, drive.at.y); PUT(0xA98C, drive.at.z);
            m[0xA98F] = drive.at.pitch; m[0xA990] = drive.at.yaw; m[0xA991] = drive.at.roll;
            track_near();
            PUT(0xA99C, drive.vx); PUT(0xA99E, 0); PUT(0xA9A0, drive.vz); PUT(0x965B, v); PUT(0x96AD, 7500);
        }
        int t = call(0x9E34);
        rules_pass(); track_near();
        if (!t != !!(did & DID_TIME_OUT)) { printf("pass %d: time over differs\n", n); return 1; }
        if (!t) {                       /* go on with more time */
            race.minutes = m[0x950D] = 5; race.seconds = m[0x950C] = 0x30;
            continue;
        }
        gates += !!(did & DID_GATE); laps += !!(did & DID_LAP); crashes += !!(did & DID_CRASH); again += !!(did & DID_RESTART);
        slides += drive.grip == 1; airs += drive.grip == 2; loops += drive.loop;
        if (verbose) printf("%d keys %02x x %d y %d z %d yaw %d pitch %d roll %d speed %d grip %d off %d gate %02x crash %02x node %d\n", n, keys, drive.at.x, drive.at.y, drive.at.z,
            (uint8_t)drive.at.yaw, drive.at.pitch, drive.at.roll, drive.speed, drive.grip, drive.off_road, race.gate, race.crash, target);
        for (int a = 0; a < 18 * 14; a += 14) if (m[0xA987] == 0xFC) { worst++; break; }
        compare();
        if (bad) { extern int16_t best_height; printf(" [list %02x ground %d original %d]", m[0xA987], best_height, W(0x960B)); for (int a = 0xF02C; a < W(0x918E) + 65536 && a < 0xF060; a += 4) printf(" (%d %d %d)", W(a), (int8_t)m[a + 2], (int8_t)m[a + 3]); printf(" seed %d pass %d\n", seed, n); return 1; }
    }
    printf("seed %d: %d passes equal. gates %d laps %d crashes %d restarts %d slides %d air %d loop %d full lists %d\n", seed, passes, gates, laps, crashes, again, slides, airs, loops, worst);
    return 0;
}
