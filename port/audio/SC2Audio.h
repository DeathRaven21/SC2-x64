#ifndef SC2_AUDIO_H
#define SC2_AUDIO_H
#include <stdint.h>

/* Portable, single-owner mixer. All calls on a handle must be serialized.
   Use one context per host. Samples are interleaved floats at 48 kHz.
   This library never opens an audio device or writes sample files. */
#if defined(_WIN32) && defined(SC2_AUDIO_SHARED)
# ifdef SC2_AUDIO_BUILD
#  define SC2_AUDIO_API __declspec(dllexport)
# else
#  define SC2_AUDIO_API __declspec(dllimport)
# endif
#elif defined(__GNUC__) && defined(SC2_AUDIO_SHARED)
# define SC2_AUDIO_API __attribute__((visibility("default")))
#else
# define SC2_AUDIO_API
#endif

#ifdef __cplusplus
extern "C" {
#endif
typedef struct sc2_audio sc2_audio;
typedef uint32_t sc2_voice;
typedef struct sc2_point { float x, y, z; } sc2_point;

enum sc2_audio_result {
    SC2_AUDIO_OK = 0,
    SC2_AUDIO_INVALID = 1,
    SC2_AUDIO_CLOSED = 2,
    SC2_AUDIO_FILES = 3,
    SC2_AUDIO_UNKNOWN = 4,
    SC2_AUDIO_REJECTED = 5,
    SC2_AUDIO_FAILURE = 6
};

enum { SC2_AUDIO_ABI = 1, SC2_AUDIO_RATE = 48000, SC2_AUDIO_CHANNELS = 2 };
typedef struct sc2_audio_info {
    uint32_t projects, banks, waves, events, references, active;
    uint64_t starts, completed, read_errors, missing;
} sc2_audio_info;

SC2_AUDIO_API uint32_t sc2_audio_version(void);
SC2_AUDIO_API sc2_audio* sc2_audio_create(void);
SC2_AUDIO_API void sc2_audio_destroy(sc2_audio* context);
/* All strings are UTF-8. Returned text belongs to the context until its next call. */
SC2_AUDIO_API const char* sc2_audio_error(const sc2_audio* context);
/* Projects contains SC2.fev and optionally SC2_DLC1.fev. Banks contains compatible
   PCM16 FSB4 files. A failed open leaves the previous session and voices intact. */
SC2_AUDIO_API int sc2_audio_open(sc2_audio* context, const char* projects,
                                 const char* banks, int include_dlc);
SC2_AUDIO_API int sc2_audio_query(sc2_audio* context, sc2_audio_info* info);
/* World coordinates are right-handed. The listener's right axis is
   forward cross up. The default view faces -Z with +Y up. */
SC2_AUDIO_API int sc2_audio_listener(sc2_audio* context, sc2_point position,
                                    sc2_point forward, sc2_point up);
SC2_AUDIO_API int sc2_audio_category(sc2_audio* context, const char* name,
                                    float volume, int muted);
/* A null position leaves 3D sources at world zero. The returned ID is valid until
   completion, stop or a successful reopen. A missing or finished ID is inactive. */
SC2_AUDIO_API int sc2_audio_play(sc2_audio* context, const char* event, float volume,
                                const sc2_point* position, sc2_voice* voice);
SC2_AUDIO_API int sc2_audio_active(sc2_audio* context, sc2_voice voice);
SC2_AUDIO_API int sc2_audio_move(sc2_audio* context, sc2_voice voice, sc2_point position);
SC2_AUDIO_API int sc2_audio_volume(sc2_audio* context, sc2_voice voice, float volume);
SC2_AUDIO_API int sc2_audio_parameter(sc2_audio* context, sc2_voice voice,
                                     const char* name, float value);
SC2_AUDIO_API int sc2_audio_reset(sc2_audio* context, sc2_voice voice);
/* Stop immediately, or release the sound using its authored fade-out. */
SC2_AUDIO_API int sc2_audio_stop(sc2_audio* context, sc2_voice voice);
SC2_AUDIO_API int sc2_audio_release(sc2_audio* context, sc2_voice voice);
SC2_AUDIO_API int sc2_audio_stop_all(sc2_audio* context);
/* Provide space for 2 * frames floats. Render on a mixer thread, which can read
   from disk. Queue the result for the host's real-time device callback. */
SC2_AUDIO_API int sc2_audio_render(sc2_audio* context, float* stereo, uint32_t frames);
/* Provide speakers * frames floats. Use 2 (L,R), 6 (L,R,C,LFE,BL,BR),
   or 8 (add SL,SR). Layout may change between calls. Invalid channel counts
   leave the voices and output buffer untouched. */
SC2_AUDIO_API int sc2_audio_render_interleaved(sc2_audio* context, float* output,
                                               uint32_t frames, uint32_t speakers);
#ifdef __cplusplus
}
#endif
#endif
