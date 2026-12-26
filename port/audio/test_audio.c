/* Standalone ABI test. Only the synthetic tone in test_tone.py is needed. */
#include "SC2Audio.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define CHECK(test) do { if (!(test)) { \
    fprintf(stderr, "line %d failed: %s (%s)\n", __LINE__, #test, sc2_audio_error(ctx)); \
    sc2_audio_destroy(ctx); return 1; } } while (0)

static int constant(const float* data, unsigned frames, float expected) {
    unsigned i;
    for (i = 0; i < frames * 2; ++i) if (data[i] != expected) return 0;
    return 1;
}

int main(int argc, char** argv) {
    const char* base = "SC2/Test/Pulse";
    const char* dlc = "SC2_DLC1/Test/Pulse";
    const sc2_point origin = {0, 0, 0}, forward = {0, 0, -1}, up = {0, 1, 0};
    sc2_audio* ctx = sc2_audio_create();
    sc2_audio_info info;
    sc2_voice a, b, old;
    float out[512];
    unsigned i;
    CHECK(argc == 2 && ctx && sc2_audio_version() == SC2_AUDIO_ABI);
    CHECK(sc2_audio_render(ctx, out, 1) == SC2_AUDIO_CLOSED);
    CHECK(sc2_audio_open(ctx, argv[1], argv[1], 1) == 0);
    CHECK(sc2_audio_query(ctx, &info) == 0 && info.projects == 2 &&
          info.events == 2 && info.banks == 1 && info.waves == 1 && info.references == 2);
    CHECK(sc2_audio_listener(ctx, origin, forward, up) == 0);
    CHECK(sc2_audio_render(ctx, NULL, 0) == 0);
    CHECK(sc2_audio_render(ctx, NULL, 1) == SC2_AUDIO_INVALID);
    CHECK(sc2_audio_play(ctx, "missing", 1, NULL, &b) == SC2_AUDIO_UNKNOWN && !b);
    CHECK(sc2_audio_play(ctx, base, 1, NULL, &a) == 0 && sc2_audio_active(ctx, a));
    CHECK(sc2_audio_open(ctx, argv[1], "no-such-tone-bank", 1) == SC2_AUDIO_FILES);
    CHECK(strlen(sc2_audio_error(ctx)) && sc2_audio_active(ctx, a));
    CHECK(sc2_audio_move(ctx, a, origin) == 0);
    CHECK(sc2_audio_parameter(ctx, a, "absent", 2) == SC2_AUDIO_UNKNOWN);
    CHECK(sc2_audio_reset(ctx, a) == 0);
    CHECK(sc2_audio_render(ctx, out, 7) == 0 && constant(out, 7, .25f));
    CHECK(sc2_audio_volume(ctx, a, NAN) == SC2_AUDIO_INVALID);
    CHECK(sc2_audio_volume(ctx, a, .5f) == 0);
    CHECK(sc2_audio_render(ctx, out, 8) == 0 && constant(out, 8, .125f));
    CHECK(sc2_audio_category(ctx, "MASTER", 1, 1) == 0);
    CHECK(sc2_audio_render(ctx, out, 17) == 0 && constant(out, 17, 0));
    CHECK(sc2_audio_category(ctx, "master", .5f, 0) == 0);
    CHECK(sc2_audio_render(ctx, out, 65) == 0 && constant(out, 64, .0625f));
    CHECK(constant(out + 128, 1, 0) && !sc2_audio_active(ctx, a));
    CHECK(sc2_audio_stop(ctx, a) == SC2_AUDIO_UNKNOWN);
    CHECK(sc2_audio_play(ctx, dlc, 1, &origin, &b) == 0 && b != a);
    CHECK(sc2_audio_render(ctx, out, 3) == 0 && constant(out, 3, .125f));
    CHECK(sc2_audio_stop(ctx, b) == 0);
    CHECK(sc2_audio_render(ctx, out, 64) == 0 && constant(out, 64, 0));
    CHECK(sc2_audio_query(ctx, &info) == 0 && !info.active && !info.read_errors &&
          info.missing == 1 && info.starts == 2 && info.completed == 2);
    CHECK(sc2_audio_play(ctx, base, 1, NULL, &old) == 0);
    for (i = 0; i < 100; ++i) CHECK(sc2_audio_play(ctx, base, 1, NULL, &a) == 0);
    CHECK(sc2_audio_query(ctx, &info) == 0 && info.active == 100 && !sc2_audio_active(ctx, old));
    CHECK(sc2_audio_render(ctx, out, 1) == 0 && constant(out, 1, 1));
    CHECK(sc2_audio_stop_all(ctx) == 0 && !sc2_audio_active(ctx, a));
    CHECK(sc2_audio_play(ctx, dlc, 1, NULL, &old) == 0);
    CHECK(sc2_audio_open(ctx, argv[1], argv[1], 0) == 0 && !sc2_audio_active(ctx, old));
    CHECK(sc2_audio_play(ctx, dlc, 1, NULL, &a) == SC2_AUDIO_UNKNOWN);
    CHECK(sc2_audio_play(ctx, base, 1, NULL, &b) == 0 && b != old);
    CHECK(sc2_audio_render(ctx, out, 255) == 0 && constant(out, 96, .25f));
    CHECK(constant(out + 192, 159, 0));
    /* With the PC camera looking down and north at the top of the screen,
       world +X must reach the right channel. A half turn reverses it. */
    {
        const sc2_point down = {0, -1, 0}, north = {0, 0, -1}, south = {0, 0, 1};
        const sc2_point right = {1, 0, 0}, left = {-1, 0, 0};
        CHECK(sc2_audio_listener(ctx, origin, down, north) == 0);
        CHECK(sc2_audio_play(ctx, base, 1, &right, &b) == 0);
        CHECK(sc2_audio_render(ctx, out, 1) == 0 && out[0] == 0 && out[1] == .25f);
        CHECK(sc2_audio_move(ctx, b, left) == 0);
        CHECK(sc2_audio_render(ctx, out, 1) == 0 && out[0] == .25f && out[1] == 0);
        CHECK(sc2_audio_listener(ctx, origin, down, south) == 0);
        CHECK(sc2_audio_render(ctx, out, 1) == 0 && out[0] == 0 && out[1] == .25f);
    }
    sc2_audio_destroy(ctx);
    sc2_audio_destroy(NULL);
    printf("Native %u-bit C playback passed, 96 exact frames, base and DLC, 100 voices\n",
           (unsigned)(sizeof(void*) * 8));
    return 0;
}
