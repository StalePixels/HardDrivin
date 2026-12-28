/* Draws scenes on the Mac. usage: host MEMORY OUT.rgb  then lines on stdin: x y z pitch yaw roll */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "view.h"
uint8_t orig[65536];
int main(int argc, char **argv)
{
    FILE *f = fopen(argv[1], "rb"), *o = fopen(argv[2], "wb");
    (void)argc;
    if (!f || !o || !fread(orig + 0x5DC0, 1, 0xFF78 - 0x5DC0, f)) return 2;
    models_read(); traffic_read(); race_start();
    int x, y, z, p, w, r, most = 0, polys = 0;
    static uint8_t s[256 * 128];
    while (scanf("%d %d %d %d %d %d", &x, &y, &z, &p, &w, &r) == 6) {
        eye.x = 2 * x; eye.y = 2 * y; eye.z = 2 * z; eye.pitch = p * 256; eye.yaw = w * 256; eye.roll = r * 256;
        traffic_pass();
        place_count = 0; memset(places, 0, sizeof places);
        for (thing_t *t = things; t->type; t++) {
            if (abs(t->at.x - x) > 6400 || abs(t->at.z - z) > 6400) continue;
            place_t *q = &places[place_count++];
            q->x = 2 * t->at.x; q->y = 2 * t->at.y; q->z = 2 * t->at.z; q->type = t->type;
            q->pitch = t->at.pitch * 256; q->yaw = t->at.yaw * 256; q->roll = t->at.roll * 256;
        }
        place_count = TRACK_FIRST;
        for (int a = 0xAA38; (uint8_t)orig[a + 1] != 0x80; a += 8) {
            if (abs(B16(a) - x) > 6400 || abs(B16(a + 4) - z) > 6400) continue;
            place_t *q = &places[place_count++];
            q->x = 2 * B16(a); q->y = 2 * B16(a + 2); q->z = 2 * B16(a + 4); q->type = orig[a + 6]; q->yaw = orig[a + 7] * 256; q->pitch = q->roll = 0;
        }
        for (int i = 0; i < 128 * 256; i++) s[i] = i < 64 * 256 ? 192 + (i >> 11) : 5;
        scene_turn(); list_end = list; scene_build(); list_draw(s);
        polys = 0; for (const uint8_t *q = list; *q; q += 2 + 4 * (*q & 127)) polys++;
        if (list_end - list > most) most = list_end - list;
        fprintf(stderr, "places %d polygons %d bytes %ld\n", place_count, polys, (long)(list_end - list));
        fwrite(s, 1, sizeof s, o);
    }
    return 0;
}
