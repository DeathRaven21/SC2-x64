/* Optional local PCM-bank check. Only counters and sample checksums are printed. */
#include "SC2Audio.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

typedef struct levels {
    unsigned frames, signal, stereo;
    float left, right;
    uint32_t checksum;
} levels;

static int measure(sc2_audio* ctx, const char* label, unsigned blocks, levels* result) {
    float data[1024];
    unsigned block, i;
    levels m = {0, 0, 0, 0, 0, 2166136261u};
    for (block = 0; block < blocks; ++block) {
        if (sc2_audio_render(ctx, data, 512)) return 0;
        for (i = 0; i < 512; ++i) {
            float l = data[2*i], r = data[2*i+1];
            uint32_t a, b;
            if (!isfinite(l) || !isfinite(r) || fabsf(l) > 1 || fabsf(r) > 1) return 0;
            if (fabsf(l) > m.left) m.left = fabsf(l);
            if (fabsf(r) > m.right) m.right = fabsf(r);
            m.signal += (l != 0 || r != 0);
            m.stereo += (l != r);
            ++m.frames;
            memcpy(&a, &l, sizeof(a));
            memcpy(&b, &r, sizeof(b));
            m.checksum = ((m.checksum ^ a) * 16777619u ^ b) * 16777619u;
        }
    }
    *result = m;
    printf("%s %u frames %u signal %u stereo %08x\n", label, m.frames, m.signal, m.stereo, m.checksum);
    return 1;
}

#define CHECK(test) do { if (!(test)) { \
    fprintf(stderr, "line %d failed: %s (%s)\n", __LINE__, #test, sc2_audio_error(ctx)); \
    sc2_audio_destroy(ctx); return 1; } } while (0)

int main(int argc, char** argv) {
    const sc2_point origin = {0, 0, 0}, ahead = {0, 0, -1}, up = {0, 1, 0};
    const sc2_point right = {1, 0, 0}, left = {-1, 0, 0}, far_away = {0, 0, 2000};
    const char* factory = "SC2/SC2/Buildings/CYBRAN/UCB0001/snd_UCB0001_landfactory_Construct_Loop";
    sc2_audio_info totals;
    sc2_voice voice, click;
    sc2_audio* ctx;
    levels m;
    if (argc != 3) {
        fprintf(stderr, "Usage: sc2_audio_projects <FEV directory> <PCM bank directory>\n");
        return 2;
    }
    ctx = sc2_audio_create();
    CHECK(ctx && sc2_audio_open(ctx, argv[1], argv[2], 1) == 0);
    CHECK(sc2_audio_query(ctx, &totals) == 0 && totals.projects == 2 &&
          totals.events == 2730 && totals.references == 2528 && totals.waves == 2101 && totals.banks == 9);
    CHECK(sc2_audio_listener(ctx, origin, ahead, up) == 0);
    CHECK(measure(ctx, "idle", 4, &m) && !m.signal);
    CHECK(sc2_audio_play(ctx, "SC2/MUSIC/Main_Menu", 1, NULL, &voice) == 0);
    CHECK(measure(ctx, "menu", 220, &m) && m.signal && m.stereo && m.left && m.right);
    CHECK(sc2_audio_category(ctx, "Music", 1, 1) == 0);
    CHECK(measure(ctx, "mute", 16, &m) && !m.signal && sc2_audio_active(ctx, voice));
    CHECK(sc2_audio_play(ctx, "SC2/SC2/Interface/Frontend/snd_UI_PC_Frontend_Select", 1, NULL, &click) == 0);
    CHECK(measure(ctx, "click", 60, &m) && m.signal && !sc2_audio_active(ctx, click));
    CHECK(sc2_audio_category(ctx, "Music", 1, 0) == 0 && sc2_audio_stop(ctx, voice) == 0);
    CHECK(sc2_audio_play(ctx, "SC2/VOC/COMPUTER/VOC_SC2_COMPUTER", 1, NULL, &voice) == 0);
    CHECK(measure(ctx, "voice", 512, &m) && m.signal && !m.stereo && !sc2_audio_active(ctx, voice));
    CHECK(sc2_audio_play(ctx, factory, 1, &right, &voice) == 0);
    CHECK(sc2_audio_parameter(ctx, voice, "SCREENPOS", 1) == 0);
    CHECK(measure(ctx, "right", 80, &m) && !m.left && m.right);
    CHECK(sc2_audio_move(ctx, voice, left) == 0);
    CHECK(measure(ctx, "left", 80, &m) && m.left && !m.right);
    CHECK(sc2_audio_move(ctx, voice, far_away) == 0);
    CHECK(measure(ctx, "far", 8, &m) && !m.signal);
    CHECK(sc2_audio_stop_all(ctx) == 0);
    CHECK(sc2_audio_play(ctx, "SC2/MUSIC/MP/Conditional_Music", 1, NULL, &voice) == 0);
    CHECK(sc2_audio_parameter(ctx, voice, "Battle_Level", 1) == 0);
    CHECK(measure(ctx, "battle", 130, &m) && m.signal && sc2_audio_active(ctx, voice));
    CHECK(sc2_audio_stop_all(ctx) == 0 && measure(ctx, "end", 12, &m) && !m.signal);
    CHECK(sc2_audio_query(ctx, &totals) == 0 && !totals.active && !totals.missing &&
          !totals.read_errors && totals.starts == 5 && totals.completed == 5);
    /* Private match with the PC camera over SC2_MP_001. Unpositioned 3D
       requests use world zero. Step, halt and gun reach zero gain at ~750,
       while the explosion is still audible at the same camera distance. */
    {
        const sc2_point eye = {669.5f, 70.68605f, 345.5f};
        const sc2_point down = {0, -1, 0}, north = {0, 0, -1};
        const char* distant[] = {
            "SC2/SC2/Commanders/UEF/UUL0001/snd_UUL0001_ACU_Move_Step",
            "SC2/SC2/Commanders/UEF/UUL0001/snd_UUL0001_ACU_Move_Stop",
            "SC2/SC2/Units/UEF/UUL0101/snd_UUL0101_Tank_Cannon_Dbl"
        };
        unsigned i;
        CHECK(sc2_audio_listener(ctx, eye, down, north) == 0);
        for (i = 0; i < 3; ++i) {
            CHECK(sc2_audio_play(ctx, distant[i], 1, NULL, &voice) == 0);
            CHECK(measure(ctx, "distant", 48, &m) && !m.signal);
            CHECK(sc2_audio_stop_all(ctx) == 0);
        }
        CHECK(sc2_audio_play(ctx, "SC2/SC2/Units/UEF/UUL0101/snd_UUL0101_Tank_Destroy",
                             1, NULL, &voice) == 0);
        CHECK(measure(ctx, "explosion", 80, &m) && m.signal);
        CHECK(sc2_audio_stop_all(ctx) == 0);
        CHECK(sc2_audio_play(ctx, distant[2], 1, &eye, &voice) == 0);
        CHECK(measure(ctx, "near", 48, &m) && m.signal);
        CHECK(sc2_audio_stop_all(ctx) == 0);
        CHECK(sc2_audio_query(ctx, &totals) == 0 && !totals.active && !totals.missing &&
              !totals.read_errors && totals.starts == 10 && totals.completed == 10);
    }
    sc2_audio_destroy(ctx);
    puts("2 projects, 9 banks, 2730 events, 2101 waves, 2528 references passed");
    return 0;
}
