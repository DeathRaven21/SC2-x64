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
    const float center = .25f * sqrtf(.5f);
    CHECK(argc == 3 && ctx && sc2_audio_version() == SC2_AUDIO_ABI);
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
    CHECK(sc2_audio_render(ctx, out, 7) == 0 && constant(out, 7, center));
    CHECK(sc2_audio_volume(ctx, a, NAN) == SC2_AUDIO_INVALID);
    CHECK(sc2_audio_volume(ctx, a, .5f) == 0);
    CHECK(sc2_audio_render(ctx, out, 8) == 0 && constant(out, 8, center*.5f));
    CHECK(sc2_audio_category(ctx, "MASTER", 1, 1) == 0);
    CHECK(sc2_audio_render(ctx, out, 17) == 0 && constant(out, 17, 0));
    CHECK(sc2_audio_category(ctx, "master", .5f, 0) == 0);
    CHECK(sc2_audio_render(ctx, out, 65) == 0 && constant(out, 64, center*.25f));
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
    CHECK(sc2_audio_render(ctx, out, 255) == 0 && constant(out, 96, center));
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
    /* The PC sends a point at screen right to the right side on 7.1 and
       to an equal front/rear pair on 5.1. Surround skips the LFE channel. */
    {
        const sc2_point right = {1,0,0}, front = {0,0,-1}, above = {0,1,0};
        const sc2_point diagonal = {.34202014f,0,-.93969262f};
        CHECK(sc2_audio_listener(ctx, origin, forward, up) == 0);
        CHECK(sc2_audio_move(ctx, b, right) == 0);
        for (i = 0; i < 16; ++i) out[i] = -3;
        CHECK(sc2_audio_render_interleaved(ctx, out, 1, 4) == SC2_AUDIO_INVALID);
        CHECK(sc2_audio_render_interleaved(ctx, out, 1, 0) == SC2_AUDIO_INVALID);
        CHECK(sc2_audio_render_interleaved(ctx, NULL, 1, 8) == SC2_AUDIO_INVALID);
        CHECK(sc2_audio_render_interleaved(ctx, NULL, 0, 6) == 0);
        CHECK(out[0] == -3 && out[15] == -3);
        CHECK(sc2_audio_render_interleaved(ctx, out, 1, 8) == 0 && out[8] == -3);
        for (i = 0; i < 8; ++i) CHECK(out[i] == (i == 7 ? .25f : 0));
        CHECK(sc2_audio_render_interleaved(ctx, out, 1, 6) == 0);
        for (i = 0; i < 6; ++i) CHECK(out[i] == (i == 1 || i == 5 ? center : 0));
        CHECK(sc2_audio_move(ctx, b, front) == 0);
        CHECK(sc2_audio_render_interleaved(ctx, out, 1, 8) == 0);
        for (i = 0; i < 8; ++i) CHECK(out[i] == (i == 2 ? .25f : 0));
        CHECK(sc2_audio_move(ctx, b, above) == 0);
        CHECK(sc2_audio_render_interleaved(ctx, out, 1, 6) == 0);
        for (i = 0; i < 6; ++i) CHECK(out[i] == (i == 3 ? 0 : .25f*sqrtf(2.f)/5));
        CHECK(sc2_audio_move(ctx, b, diagonal) == 0);
        CHECK(sc2_audio_render_interleaved(ctx, out, 1, 8) == 0);
        /* The PC fixed-point projection maps this 20 degree direction to 23. */
        CHECK(fabsf(out[1]-.25f*sqrtf(23.f/45.f)) < 1.e-6f);
        CHECK(fabsf(out[2]-.25f*sqrtf(22.f/45.f)) < 1.e-6f);
        CHECK(sc2_audio_render(ctx, out, 87) == 0 && sc2_audio_active(ctx, b));
        CHECK(sc2_audio_render(ctx, out, 1) == 0 && !sc2_audio_active(ctx, b));
        CHECK(sc2_audio_open(ctx, argv[1], argv[1], 1) == 0);
        CHECK(sc2_audio_play(ctx, dlc, 1, &right, &b) == 0);
        CHECK(sc2_audio_render_interleaved(ctx, out, 1, 8) == 0);
        CHECK(out[0] == .25f && out[1] == .25f && constant(out+2, 3, 0));
    }
    /* A one-millisecond attack and release both last exactly 48 frames.
       Releasing twice must not restart a tail or change its gain. */
    CHECK(sc2_audio_open(ctx, argv[2], argv[2], 0) == 0);
    CHECK(sc2_audio_listener(ctx, origin, forward, up) == 0);
    CHECK(sc2_audio_play(ctx, base, 1, NULL, &b) == 0);
    CHECK(sc2_audio_render(ctx, out, 17) == 0);
    CHECK(sc2_audio_render(ctx, out+34, 31) == 0);
    for (i = 0; i < 48; ++i) CHECK(fabsf(out[2*i]-center*(i/48.f)) < 1.e-6f);
    CHECK(sc2_audio_release(ctx, b) == 0 && sc2_audio_active(ctx, b));
    CHECK(sc2_audio_render(ctx, out, 5) == 0);
    CHECK(sc2_audio_release(ctx, b) == 0);
    CHECK(sc2_audio_render(ctx, out+10, 47) == 0);
    for (i = 0; i < 48; ++i) CHECK(fabsf(out[2*i]-center*(1.f-i/48.f)) < 1.e-6f);
    CHECK(!sc2_audio_active(ctx, b) && constant(out+96, 4, 0));
    CHECK(sc2_audio_play(ctx, base, 1, NULL, &b) == 0);
    CHECK(sc2_audio_render(ctx, out, 24) == 0 && sc2_audio_release(ctx, b) == 0);
    CHECK(sc2_audio_render(ctx, out, 47) == 0 && sc2_audio_active(ctx, b));
    CHECK(out[0] == center*.5f && out[92] > 0.f);
    CHECK(sc2_audio_render(ctx, out, 1) == 0 && !sc2_audio_active(ctx, b));
    CHECK(sc2_audio_play(ctx, base, 1, NULL, &b) == 0);
    CHECK(sc2_audio_render(ctx, out, 8) == 0 && sc2_audio_release(ctx, b) == 0);
    CHECK(sc2_audio_stop(ctx, b) == 0 && !sc2_audio_active(ctx, b));
    CHECK(sc2_audio_render(ctx, out, 48) == 0 && constant(out, 48, 0));
    sc2_audio_destroy(ctx);
    sc2_audio_destroy(NULL);
    printf("Native %u-bit C playback passed, 96 frames, base and DLC, 100 voices, stereo, 5.1, 7.1 and fades\n",
           (unsigned)(sizeof(void*) * 8));
    return 0;
}
