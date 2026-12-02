/* alice_audio.h - a small single-header library for your audio needs

In exactly ONE source file:
    #define ALICE_AUDIO_IMPLEMENTATION
    #include "alice_audio.h"

Backends (selected automatically):
    Windows (WinMM)
        link -lwinmm
    Linux (ALSA)
        link -lasound -lm -lpthread
    macOS (AudioQueue)
        link -framework AudioToolbox -framework CoreFoundation
    WebAssembly (Emscripten, Web Audio)
        selected automatically when compiling with emcc

        the browser will keep audio muted until the user clicked or pressed a key on the page.

Other platforms and custom backends:
    before the implementation include:
    #define ALICE_AUDIO_NO_BACKEND

    No device will be opened
    You can feed your own audio callback (SDL, JACK, an audio file writer, etc..)
    by calling alice_audio_read()

Optional configuration macros (define before the implementation include):
    ALICE_AUDIO_STATIC
        make all functions static
    ALICE_AUDIO_MALLOC / ALICE_AUDIO_CALLOC / ALICE_AUDIO_FREE
        override the allocator

How it works:
    push samples into a software queue with alice_audio_write()
    a backend drains that queue into the output device
    if the queue runs empty, the device will go silent until new samples are pushed

all functions are thread safe and may be called from any thread
synth voices are plain structs and are not thread safe
*/
#ifndef ALICE_AUDIO_H_INCLUDED
#define ALICE_AUDIO_H_INCLUDED

#include <stddef.h>
#include <stdint.h>

#ifndef ALICE_AUDIO_API
    #ifdef ALICE_AUDIO_STATIC
        #if defined(__GNUC__) || defined(__clang__)
            #define ALICE_AUDIO_API static __attribute__((unused))
        #else
            #define ALICE_AUDIO_API static
        #endif
    #else
        #define ALICE_AUDIO_API extern
    #endif
#endif

#ifdef __cplusplus
extern "C" {
#endif

////////////////////////////////////////////////////////////
//   Types   ///////////////////////////////////////
////////////////////////////////////////////

typedef struct alice_audio alice_audio;

typedef enum alice_audio_result {
    ALICE_AUDIO_OK = 0,
    ALICE_AUDIO_ERROR_ARGUMENT,
    ALICE_AUDIO_ERROR_MEMORY,
    ALICE_AUDIO_ERROR_DEVICE,
    ALICE_AUDIO_ERROR_THREAD,
    ALICE_AUDIO_ERROR_UNSUPPORTED
} alice_audio_result;

typedef struct alice_audio_config {
    uint32_t sample_rate;    // Hz, usually 44100 or 48000
    uint32_t channels;       // 1 or 2
    uint32_t buffer_frames;  // software queue size in frames (0 for default)
    uint32_t period_frames;  // chunk size handed to the device (0 for default)
    const char *device_name; // ALSA device name
    uint8_t start_playing;   // nonzero starts playback immediately
    uint8_t low_latency;     // nonzero selects smaller default periods
} alice_audio_config;

typedef enum alice_waveform {
    ALICE_WAVE_SINE = 0,
    ALICE_WAVE_SQUARE,
    ALICE_WAVE_TRIANGLE,
    ALICE_WAVE_SAWTOOTH,
    ALICE_WAVE_NOISE
} alice_waveform;

typedef enum alice_wav_format {
    ALICE_WAV_PCM_U8 = 1,
    ALICE_WAV_PCM_S16,
    ALICE_WAV_PCM_S24,
    ALICE_WAV_PCM_S32,
    ALICE_WAV_FLOAT32
} alice_wav_format;

typedef struct alice_wav {
    float *samples;
    uint32_t sample_rate;
    uint32_t channels;
    uint32_t frames;
} alice_wav;

typedef struct alice_synth_voice {
    double   frequency;         // Hz, current pitch (glides toward target_frequency)
    double   target_frequency;  // Hz
    double   sample_rate;       // Samples per second
    double   amplitude;         // 0.0 to 1.0
    double   attack_seconds;
    double   decay_seconds;
    double   sustain_level;     // 0.0 to 1.0
    double   release_seconds;
    double   pulse_width;       // square wave duty cycle, 0.01 to 0.99
    double   filter_cutoff;     // Hz, 0 = filter off
    double   vibrato_depth;     // semitones
    double   vibrato_rate;      // Hz
    double   tremolo_depth;     // 0.0 to 1.0
    double   tremolo_rate;      // Hz
    double   portamento_seconds;// 0 = off
    double   pitch_bend;        // semitones
    uint32_t waveform;          // alice_waveform
    uint32_t gate;              // nonzero enables the note

    // internal state
    double   phase;             // fraction of a cycle (0.0 to 1.0)
    double   phase_step;        // cycles per sample
    double   envelope;          // envelope level (0.0 to 1.0)
    double   release_level;     // envelope level when the note was released
    double   filter_state;
    double   modulation_phase;  // vibrato LFO
    double   tremolo_phase;     // tremolo LFO
    uint32_t noise_state;       // xorshift32 state
    uint32_t envelope_stage;
} alice_synth_voice;

////////////////////////////////////////////////////////////
//   Audio output   ////////////////////////////////
////////////////////////////////////////////

// initialize the audio engine with a config
ALICE_AUDIO_API void alice_audio_config_init(alice_audio_config *config);

// open an output device
// returns NULL upon failure
ALICE_AUDIO_API alice_audio *alice_audio_open(const alice_audio_config *config);

// close the audio device
// NULL tolerated
ALICE_AUDIO_API void alice_audio_close(alice_audio *audio);

// Start playback
ALICE_AUDIO_API alice_audio_result alice_audio_start(alice_audio *audio);

// Pause playback, preserving the sample queue
ALICE_AUDIO_API alice_audio_result alice_audio_pause(alice_audio *audio);

// push samples to the queue
// samples are interleaved signed 16-bit PCM
// returns the number of frames accepted (sometimes none or less)
ALICE_AUDIO_API uint32_t alice_audio_write(alice_audio *audio, const int16_t *samples, uint32_t frame_count);

// same as alice_audio_write() for interleaved float samples, clamped to [-1, 1]
ALICE_AUDIO_API uint32_t alice_audio_write_float(alice_audio *audio, const float *samples, uint32_t frame_count);

// discards frames from the queue up to frame_count and copies them out
// (with the master volume and mute applied)
// returns the number of frames copied
// when using ALICE_AUDIO_NO_BACKEND, this is how you drain the queue from your own audio callback
ALICE_AUDIO_API uint32_t alice_audio_read(alice_audio *audio, int16_t *out, uint32_t frame_count);

// currently queued frames
ALICE_AUDIO_API uint32_t alice_audio_queued(const alice_audio *audio);

// total queue size in frames
ALICE_AUDIO_API uint32_t alice_audio_capacity(const alice_audio *audio);

// the rate the device actually runs at
ALICE_AUDIO_API uint32_t alice_audio_sample_rate(const alice_audio *audio);
ALICE_AUDIO_API uint32_t alice_audio_channels(const alice_audio *audio);

// discard all queued samples
ALICE_AUDIO_API alice_audio_result alice_audio_flush(alice_audio *audio);

// last backend error (0 if there was none)
ALICE_AUDIO_API int32_t alice_audio_last_error(const alice_audio *audio);

ALICE_AUDIO_API void alice_audio_set_volume(alice_audio *audio, float volume);
ALICE_AUDIO_API float alice_audio_get_volume(const alice_audio *audio);
ALICE_AUDIO_API void alice_audio_set_muted(alice_audio *audio, int muted);
ALICE_AUDIO_API int alice_audio_is_muted(const alice_audio *audio);

ALICE_AUDIO_API uint32_t alice_audio_available(const alice_audio *audio);
ALICE_AUDIO_API uint32_t alice_audio_drop(alice_audio *audio, uint32_t frames);
ALICE_AUDIO_API uint32_t alice_audio_write_silence(alice_audio *audio, uint32_t frames);

ALICE_AUDIO_API uint32_t alice_audio_read_float(alice_audio *audio, float *out, uint32_t frames);

////////////////////////////////////////////////////////////
//   WAV   /////////////////////////////////////////
////////////////////////////////////////////

ALICE_AUDIO_API alice_audio_result alice_wav_decode(const void *data, size_t size, alice_wav *wav);
ALICE_AUDIO_API alice_audio_result alice_wav_encode(
    const float *samples, uint32_t frames, uint32_t channels,
    uint32_t sample_rate, alice_wav_format format, void **data, size_t *size
);
ALICE_AUDIO_API alice_audio_result alice_wav_load(const char *path, alice_wav *wav);
ALICE_AUDIO_API alice_audio_result alice_wav_save(
    const char *path, const float *samples, uint32_t frames, uint32_t channels,
    uint32_t sample_rate, alice_wav_format format
);
ALICE_AUDIO_API void alice_wav_free(alice_wav *wav);
ALICE_AUDIO_API void alice_wav_data_free(void *data);

////////////////////////////////////////////////////////////
//   Synth  ////////////////////////////////////////
////////////////////////////////////////////

ALICE_AUDIO_API void alice_synth_init(alice_synth_voice *voice, uint32_t sample_rate, alice_waveform waveform);
ALICE_AUDIO_API void alice_synth_set_frequency(alice_synth_voice *voice, double frequency_hz);
// standard midi, A4 is note 69 at 440 Hz
ALICE_AUDIO_API double alice_synth_midi_frequency(int midi_note);
ALICE_AUDIO_API void alice_synth_set_amplitude(alice_synth_voice *voice, double amplitude);
// note on / off
ALICE_AUDIO_API void alice_synth_gate(alice_synth_voice *voice, int enabled);
ALICE_AUDIO_API void alice_synth_set_envelope(alice_synth_voice *voice, double attack_seconds, double release_seconds);
ALICE_AUDIO_API void alice_synth_set_adsr(alice_synth_voice *voice, double attack_seconds, double decay_seconds, double sustain_level, double release_seconds);
ALICE_AUDIO_API void alice_synth_set_waveform(alice_synth_voice *voice, alice_waveform waveform);
ALICE_AUDIO_API void alice_synth_set_pulse_width(alice_synth_voice *voice, double pulse_width);
ALICE_AUDIO_API void alice_synth_set_filter(alice_synth_voice *voice, double cutoff_hz);
ALICE_AUDIO_API void alice_synth_set_vibrato(alice_synth_voice *voice, double depth_semitones, double rate_hz);
ALICE_AUDIO_API void alice_synth_set_tremolo(alice_synth_voice *voice, double depth, double rate_hz);
ALICE_AUDIO_API void alice_synth_set_portamento(alice_synth_voice *voice, double seconds);
ALICE_AUDIO_API void alice_synth_set_pitch_bend(alice_synth_voice *voice, double semitones);
ALICE_AUDIO_API void alice_synth_reset(alice_synth_voice *voice);
// render one sample
ALICE_AUDIO_API float alice_synth_next(alice_synth_voice *voice);
ALICE_AUDIO_API void alice_synth_mix(alice_synth_voice *voice, float *output, uint32_t frames, uint32_t channels, float pan);

#ifdef __cplusplus
}
#endif

#endif /* ALICE_AUDIO_H_INCLUDED */

////////////////////////////////////////////////////////////
//   Implementation   //////////////////////////////
////////////////////////////////////////////

#ifdef ALICE_AUDIO_IMPLEMENTATION
#ifndef ALICE_AUDIO_IMPLEMENTATION_ONCE
#define ALICE_AUDIO_IMPLEMENTATION_ONCE

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#if !defined(ALICE_AUDIO_MALLOC) && !defined(ALICE_AUDIO_CALLOC) && !defined(ALICE_AUDIO_FREE)
    #define ALICE_AUDIO_MALLOC(size)        malloc(size)
    #define ALICE_AUDIO_CALLOC(count, size) calloc((count), (size))
    #define ALICE_AUDIO_FREE(ptr)           free(ptr)
#elif !defined(ALICE_AUDIO_MALLOC) || !defined(ALICE_AUDIO_CALLOC) || !defined(ALICE_AUDIO_FREE)
    #error "alice_audio.h: define all of ALICE_AUDIO_MALLOC, ALICE_AUDIO_CALLOC and ALICE_AUDIO_FREE, or none"
#endif

// platform selector
#if defined(ALICE_AUDIO_NO_BACKEND)
    #define ALICE_BACKEND_NONE
#elif defined(__EMSCRIPTEN__)
    #define ALICE_BACKEND_WEBAUDIO
#elif defined(_WIN32)
    #define ALICE_BACKEND_WINMM
#elif defined(__APPLE__)
    #define ALICE_BACKEND_COREAUDIO
#elif defined(__linux__)
    #define ALICE_BACKEND_ALSA
#else
    #error "alice_audio.h: unsupported platform. Define ALICE_AUDIO_NO_BACKEND and use alice_audio_read()."
#endif

#if defined(_WIN32)
    #ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
    #endif
    #include <windows.h>
    #if defined(ALICE_BACKEND_WINMM)
        #include <mmsystem.h>
        #ifdef _MSC_VER
        #pragma comment(lib, "winmm.lib")
        #endif
    #endif

    typedef CRITICAL_SECTION alice_mutex;
    #define alice_mutex_init(m)    InitializeCriticalSection(m)
    #define alice_mutex_destroy(m) DeleteCriticalSection(m)
    #define alice_mutex_lock(m)    EnterCriticalSection(m)
    #define alice_mutex_unlock(m)  LeaveCriticalSection(m)
#else
    #include <pthread.h>

    typedef pthread_mutex_t alice_mutex;
    #define alice_mutex_init(m)    pthread_mutex_init((m), NULL)
    #define alice_mutex_destroy(m) pthread_mutex_destroy(m)
    #define alice_mutex_lock(m)    pthread_mutex_lock(m)
    #define alice_mutex_unlock(m)  pthread_mutex_unlock(m)
#endif

#if defined(ALICE_BACKEND_ALSA)
    #include <poll.h>
    #include <alsa/asoundlib.h>
    #define alice_sleep_ms(ms) poll(NULL, 0, (ms))
#endif

#if defined(ALICE_BACKEND_COREAUDIO)
    #include <AudioToolbox/AudioToolbox.h>
#endif

#if defined(ALICE_BACKEND_WEBAUDIO)
    #include <emscripten.h>
    #include <emscripten/html5.h>
#endif

////////////////////////////////////////////////////////////
//   Shared state   ////////////////////////////////
////////////////////////////////////////////

#define ALICE_DEFAULT_RATE          48000u
#define ALICE_DEFAULT_QUEUE_FRAMES  2048u
#define ALICE_MIN_PERIOD_FRAMES     32u
#define ALICE_MAX_QUEUE_FRAMES      (1u << 24)
#define ALICE_MAX_SAMPLE_RATE       768000u
#define ALICE_MAX_CHANNELS          2u
#define ALICE_SCRATCH_FRAMES        512u

struct alice_audio {
    uint32_t    rate;
    uint32_t    channels;
    uint32_t    capacity;   // queue size in frames
    uint32_t    period;     // chunk size in frames

    // lock protected
    alice_mutex lock;
    int16_t    *ring;       // capacity * channels samples
    uint32_t    read_pos;   // in frames
    uint32_t    write_pos;  // in frames
    uint32_t    queued;     // in frames
    int         playing;
    int         stop;
    int         muted;
    float       volume;
    int32_t     error;

    // backend stuff
#if defined(ALICE_BACKEND_WINMM)
    #define ALICE_WINMM_BLOCKS 4
    HWAVEOUT    wave;
    HANDLE      event;
    HANDLE      thread;
    WAVEHDR     headers[ALICE_WINMM_BLOCKS];
    int16_t    *blocks[ALICE_WINMM_BLOCKS];
    uint32_t    block_frames;
#elif defined(ALICE_BACKEND_ALSA)
    snd_pcm_t  *pcm;
    pthread_t   thread;
    int         thread_started;
    int         can_pause;
    int16_t    *scratch;
#elif defined(ALICE_BACKEND_COREAUDIO)
    #define ALICE_COREAUDIO_BUFFERS 3
    AudioQueueRef       queue;
    AudioQueueBufferRef buffers[ALICE_COREAUDIO_BUFFERS];
#elif defined(ALICE_BACKEND_WEBAUDIO)
    int         handle;
    long        timer;
    int         timer_set;
    uint32_t    chunk;
    double      lead;
    int16_t    *scratch;
#endif
};

#if !defined(ALICE_BACKEND_NONE)
static void alice_audio_set_error(alice_audio *a, int32_t code) {
    alice_mutex_lock(&a->lock);
    a->error = code;
    alice_mutex_unlock(&a->lock);
}
#endif

#if !defined(ALICE_BACKEND_NONE) && !defined(ALICE_BACKEND_COREAUDIO)
static void alice_audio_get_flags(alice_audio *a, int *playing, int *stop) {
    alice_mutex_lock(&a->lock);
    *playing = a->playing;
    *stop    = a->stop;
    alice_mutex_unlock(&a->lock);
}
#endif

////////////////////////////////////////////////////////////
//   Ring buffer   /////////////////////////////////
////////////////////////////////////////////

ALICE_AUDIO_API uint32_t alice_audio_write(alice_audio *a, const int16_t *samples, uint32_t frames) {
    uint32_t count, first;
    size_t ch;

    if (!a || !samples || frames == 0) return 0;
    ch = a->channels;

    alice_mutex_lock(&a->lock);
    count = a->capacity - a->queued;
    if (count > frames)
        count = frames;

    first = a->capacity - a->write_pos;
    if (first > count)
        first = count;

    memcpy(a->ring + (size_t)a->write_pos * ch, samples, (size_t)first * ch * sizeof(int16_t));
    if (count > first)
        memcpy(a->ring, samples + (size_t)first * ch, (size_t)(count - first) * ch * sizeof(int16_t));

    a->write_pos = (a->write_pos + count) % a->capacity;
    a->queued += count;
    alice_mutex_unlock(&a->lock);

    return count;
}

ALICE_AUDIO_API uint32_t alice_audio_read(alice_audio *a, int16_t *out, uint32_t frames) {
    uint32_t count, first;
    size_t ch;

    if (!a || !out || frames == 0) return 0;
    ch = a->channels;

    alice_mutex_lock(&a->lock);
    count = a->queued < frames ? a->queued : frames;

    first = a->capacity - a->read_pos;
    if (first > count)
        first = count;

    memcpy(out, a->ring + (size_t)a->read_pos * ch, (size_t)first * ch * sizeof(int16_t));
    if (count > first) {
        memcpy(out + (size_t)first * ch, a->ring, (size_t)(count - first) * ch * sizeof(int16_t));
    }

    a->read_pos = (a->read_pos + count) % a->capacity;
    a->queued -= count;

    if (a->muted || a->volume <= 0.0f) {
        memset(out, 0, (size_t)count * ch * sizeof(int16_t));
    } else if (a->volume != 1.0f) {
        size_t i, sample_count = (size_t)count * ch;
        for (i = 0; i < sample_count; ++i) {
            int32_t value = (int32_t)((float)out[i] * a->volume);
            if (value > 32767)
                value = 32767;
            if (value < -32768)
                value = -32768;

            out[i] = (int16_t)value;
        }
    }

    alice_mutex_unlock(&a->lock);
    return count;
}

ALICE_AUDIO_API uint32_t alice_audio_queued(const alice_audio *audio) {
    alice_audio *a = (alice_audio *)audio;
    uint32_t n;

    if (!a) return 0;

    alice_mutex_lock(&a->lock);
    n = a->queued;
    alice_mutex_unlock(&a->lock);

    return n;
}

ALICE_AUDIO_API alice_audio_result alice_audio_flush(alice_audio *a) {
    if (!a) return ALICE_AUDIO_ERROR_ARGUMENT;

    alice_mutex_lock(&a->lock);
    a->read_pos = 0;
    a->write_pos = 0;
    a->queued = 0;
    alice_mutex_unlock(&a->lock);
    return ALICE_AUDIO_OK;
}

ALICE_AUDIO_API uint32_t alice_audio_capacity(const alice_audio *a) {
    return a ? a->capacity : 0;
}

ALICE_AUDIO_API uint32_t alice_audio_sample_rate(const alice_audio *a) {
    return a ? a->rate : 0;
}

ALICE_AUDIO_API uint32_t alice_audio_channels(const alice_audio *a) {
    return a ? a->channels : 0;
}

ALICE_AUDIO_API int32_t alice_audio_last_error(const alice_audio *audio) {
    alice_audio *a = (alice_audio *)audio;
    int32_t error;

    if (!a) return ALICE_AUDIO_ERROR_ARGUMENT;

    alice_mutex_lock(&a->lock);
    error = a->error;
    alice_mutex_unlock(&a->lock);

    return error;
}

ALICE_AUDIO_API uint32_t alice_audio_write_float(alice_audio *a, const float *samples, uint32_t frames) {
    int16_t chunk[ALICE_SCRATCH_FRAMES * ALICE_MAX_CHANNELS];
    uint32_t total = 0;
    uint32_t channels;

    if (!a || !samples || frames == 0) return 0;
    channels = a->channels;

    while (total < frames) {
        uint32_t count = frames - total;
        uint32_t accepted, i;
        const float *src;

        if (count > ALICE_SCRATCH_FRAMES)
            count = ALICE_SCRATCH_FRAMES;
        src = samples + (size_t)total * channels;

        for (i = 0; i < count * channels; ++i) {
            float x = src[i];
            if (!(x == x))
                x = 0.0f;
            if (x > 1.0f)
                x = 1.0f;
            if (x < -1.0f)
                x = -1.0f;
            chunk[i] = (int16_t)(x * 32767.0f + (x >= 0.0f ? 0.5f : -0.5f));
        }

        accepted = alice_audio_write(a, chunk, count);
        total += accepted;
        if (accepted < count)
            break;
    }
    return total;
}

ALICE_AUDIO_API void alice_audio_set_volume(alice_audio *a, float volume) {
    if (!a) return;
    if (!(volume == volume) || volume < 0.0f)
        volume = 0.0f;
    if (volume > 4.0f)
        volume = 4.0f;
    alice_mutex_lock(&a->lock);
    a->volume = volume;
    alice_mutex_unlock(&a->lock);
}

ALICE_AUDIO_API float alice_audio_get_volume(const alice_audio *audio) {
    alice_audio *a = (alice_audio *)audio; float v;
    if (!a) return 0.0f;
    alice_mutex_lock(&a->lock);
    v = a->volume;
    alice_mutex_unlock(&a->lock);

    return v;
}

ALICE_AUDIO_API void alice_audio_set_muted(alice_audio *a, int muted) {
    if (!a) return;
    alice_mutex_lock(&a->lock);
    a->muted = muted != 0;
    alice_mutex_unlock(&a->lock);
}

ALICE_AUDIO_API int alice_audio_is_muted(const alice_audio *audio) {
    alice_audio *a = (alice_audio *)audio;
    int v;
    if (!a) return 0;
    alice_mutex_lock(&a->lock);
    v = a->muted;
    alice_mutex_unlock(&a->lock);

    return v;
}

ALICE_AUDIO_API uint32_t alice_audio_available(const alice_audio *audio) {
    alice_audio *a = (alice_audio *)audio; uint32_t v;
    if (!a) return 0;
    alice_mutex_lock(&a->lock);
    v = a->capacity - a->queued;
    alice_mutex_unlock(&a->lock);
    return v;
}

ALICE_AUDIO_API uint32_t alice_audio_drop(alice_audio *a, uint32_t frames) {
    uint32_t n;
    if (!a || !frames) return 0;
    alice_mutex_lock(&a->lock);
    n = frames < a->queued ? frames : a->queued;
    a->read_pos = (a->read_pos + n) % a->capacity;
    a->queued -= n;
    alice_mutex_unlock(&a->lock);

    return n;
}

ALICE_AUDIO_API uint32_t alice_audio_write_silence(alice_audio *a, uint32_t frames) {
    int16_t zero[ALICE_SCRATCH_FRAMES * ALICE_MAX_CHANNELS] = { 0 };
    uint32_t total = 0;
    if (!a) return 0;

    while (total < frames) {
        uint32_t n = frames - total, written;
        if (n > ALICE_SCRATCH_FRAMES) n = ALICE_SCRATCH_FRAMES;
        written = alice_audio_write(a, zero, n);

        total += written;
        if (written != n) break;
    }

    return total;
}

ALICE_AUDIO_API uint32_t alice_audio_read_float(alice_audio *a, float *out, uint32_t frames) {
    int16_t temp[ALICE_SCRATCH_FRAMES * ALICE_MAX_CHANNELS];
    uint32_t total = 0;
    if (!a || !out) return 0;

    while (total < frames) {
        uint32_t n = frames - total, got, i;
        if (n > ALICE_SCRATCH_FRAMES) n = ALICE_SCRATCH_FRAMES;
        got = alice_audio_read(a, temp, n);
        for (i = 0; i < got * a->channels; ++i) {
            out[(size_t)total * a->channels + i] = (float)temp[i] / 32768.0f;
        }
        total += got;
        if (got != n) break;
    }

    return total;
}

////////////////////////////////////////////////////////////
//   WAV   /////////////////////////////////////////
////////////////////////////////////////////

static uint16_t alice_wav_get16(const uint8_t *p) {
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

static uint32_t alice_wav_get32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void alice_wav_set16(uint8_t *p, uint16_t v) {
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
}

static void alice_wav_set32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

static float alice_wav_bits_to_float(uint32_t u) {
    float f;
    memcpy(&f, &u, sizeof f);
    return f;
}

static uint32_t alice_wav_float_to_bits(float f) {
    uint32_t u;
    memcpy(&u, &f, sizeof u);
    return u;
}

static float alice_wav_clamp(float x) {
    if (!(x == x)) return 0.0f;
    if (x > 1.0f) return 1.0f;
    if (x < -1.0f) return -1.0f;
    return x;
}

static int32_t alice_wav_quantize(float x, int bits) {
    double scale = (double)((uint32_t)1 << (bits - 1));
    double v = floor((double)x * scale + 0.5);

    if (v > scale - 1.0) v = scale - 1.0;
    if (v < -scale)      v = -scale;
    return (int32_t)v;
}

ALICE_AUDIO_API void alice_wav_free(alice_wav *wav) {
    if (!wav) return;
    ALICE_AUDIO_FREE(wav->samples);
    memset(wav, 0, sizeof(*wav));
}

ALICE_AUDIO_API void alice_wav_data_free(void *data) {
    ALICE_AUDIO_FREE(data);
}

ALICE_AUDIO_API alice_audio_result alice_wav_decode(const void *input, size_t size, alice_wav *wav) {
    const uint8_t *d = (const uint8_t *)input, *fmt = NULL, *pcm = NULL;
    size_t fmt_size = 0, pcm_size = 0, off = 12;
    uint32_t rate, frames, count, i;
    uint16_t encoding, channels, bits, align;
    float *out;

    if (!d || !wav || size < 12)
        return ALICE_AUDIO_ERROR_ARGUMENT;

    memset(wav, 0, sizeof(*wav));
    if (memcmp(d, "RIFF", 4) || memcmp(d + 8, "WAVE", 4))
        return ALICE_AUDIO_ERROR_UNSUPPORTED;

    while (off <= size && size - off >= 8) {
        const uint8_t *id = d + off;
        size_t n = alice_wav_get32(d + off + 4);
        size_t body = off + 8;
        size_t avail = size - body;
        int truncated = n > avail;

        if (!memcmp(id, "fmt ", 4) && !fmt) {
            if (truncated)
                return ALICE_AUDIO_ERROR_UNSUPPORTED;
            fmt = d + body;
            fmt_size = n;
        } else if (!memcmp(id, "data", 4) && !pcm) {
            pcm = d + body;
            pcm_size = truncated ? avail : n;
        }

        if (truncated)
            break;
        off = body + n + (n & 1u);
    }

    if (!fmt || fmt_size < 16 || !pcm)
        return ALICE_AUDIO_ERROR_UNSUPPORTED;

    encoding = alice_wav_get16(fmt);
    channels = alice_wav_get16(fmt + 2);
    rate     = alice_wav_get32(fmt + 4);
    align    = alice_wav_get16(fmt + 12);
    bits     = alice_wav_get16(fmt + 14);

    if (encoding == 0xFFFE) {
        if (fmt_size < 40)
            return ALICE_AUDIO_ERROR_UNSUPPORTED;
        encoding = alice_wav_get16(fmt + 24);
    }

    if ((encoding != 1 && encoding != 3) || !channels || channels > 8 || !rate)
        return ALICE_AUDIO_ERROR_UNSUPPORTED;

    if ((encoding == 3 && bits != 32)
    ||  (encoding == 1 && bits != 8 && bits != 16 && bits != 24 && bits != 32)
    ) return ALICE_AUDIO_ERROR_UNSUPPORTED;

    if (!align || align != channels * (bits / 8))
        return ALICE_AUDIO_ERROR_UNSUPPORTED;

    frames = (uint32_t)(pcm_size / align);
    if (!frames || (size_t)frames > SIZE_MAX / channels / sizeof(float))
        return ALICE_AUDIO_ERROR_UNSUPPORTED;

    count = frames * channels;

    out = (float *)ALICE_AUDIO_MALLOC((size_t)count * sizeof(float));
    if (!out) return ALICE_AUDIO_ERROR_MEMORY;

    for (i = 0; i < count; ++i) {
        const uint8_t *p = pcm + (size_t)i * (bits / 8);
        float x;

        if (encoding == 3) {
            x = alice_wav_bits_to_float(alice_wav_get32(p));
        } else if (bits == 8) {
            x = ((int)p[0] - 128) / 128.0f;
        } else if (bits == 16) {
            x = (float)(int16_t)alice_wav_get16(p) / 32768.0f;
        } else if (bits == 24) {
            int32_t v = (int32_t)((uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16));
            if (v & 0x800000)
                v |= (int32_t)0xFF000000;
            x = (float)v / 8388608.0f;
        } else {
            x = (float)((double)(int32_t)alice_wav_get32(p) / 2147483648.0);
        }

        out[i] = alice_wav_clamp(x);
    }

    wav->samples = out;
    wav->sample_rate = rate;
    wav->channels = channels;
    wav->frames = frames;

    return ALICE_AUDIO_OK;
}

ALICE_AUDIO_API alice_audio_result alice_wav_encode(
    const float *samples, uint32_t frames, uint32_t channels, uint32_t rate,
    alice_wav_format format, void **out_data, size_t *out_size
) {
    uint32_t bits, encoding, align, count, i;
    size_t bytes, pad, total;
    uint8_t *d;

    if (!samples || !frames || !channels || channels > 8 || !rate || !out_data || !out_size)
        return ALICE_AUDIO_ERROR_ARGUMENT;

    if (format == ALICE_WAV_PCM_U8) {
        bits = 8;
        encoding = 1;
    } else if (format == ALICE_WAV_PCM_S16) {
        bits = 16;
        encoding = 1;
    } else if (format == ALICE_WAV_PCM_S24) {
        bits = 24;
        encoding = 1;
    } else if (format == ALICE_WAV_PCM_S32) {
        bits = 32;
        encoding = 1;
    } else if (format == ALICE_WAV_FLOAT32) {
        bits = 32;
        encoding = 3;
    } else {
        return ALICE_AUDIO_ERROR_ARGUMENT;
    }

    align = channels * (bits / 8);
    if (rate > UINT32_MAX / align)
        return ALICE_AUDIO_ERROR_ARGUMENT;

    if ((size_t)frames > (SIZE_MAX - 45) / align)
        return ALICE_AUDIO_ERROR_ARGUMENT;

    bytes = (size_t)frames * align;
    pad = bytes & 1u;
    if (bytes > UINT32_MAX - 36 - pad)
        return ALICE_AUDIO_ERROR_ARGUMENT;

    total = 44 + bytes + pad;
    d = (uint8_t *)ALICE_AUDIO_CALLOC(1, total);
    if (!d) return ALICE_AUDIO_ERROR_MEMORY;

    memcpy(d, "RIFF", 4);
    alice_wav_set32(d + 4, (uint32_t)(total - 8));
    memcpy(d + 8, "WAVEfmt ", 8);
    alice_wav_set32(d + 16, 16);
    alice_wav_set16(d + 20, (uint16_t)encoding);
    alice_wav_set16(d + 22, (uint16_t)channels);
    alice_wav_set32(d + 24, rate);
    alice_wav_set32(d + 28, rate * align);
    alice_wav_set16(d + 32, (uint16_t)align);
    alice_wav_set16(d + 34, (uint16_t)bits);
    memcpy(d + 36, "data", 4);
    alice_wav_set32(d + 40, (uint32_t)bytes);

    count = frames * channels;
    for (i = 0; i < count; ++i) {
        float x = alice_wav_clamp(samples[i]);
        uint8_t *p = d + 44 + (size_t)i * (bits / 8);

        if (encoding == 3) {
            alice_wav_set32(p, alice_wav_float_to_bits(x));
        } else if (bits == 8) {
            p[0] = (uint8_t)(alice_wav_quantize(x, 8) + 128);
        } else if (bits == 16) {
            alice_wav_set16(p, (uint16_t)(int16_t)alice_wav_quantize(x, 16));
        } else if (bits == 24) {
            int32_t v = alice_wav_quantize(x, 24);
            p[0] = (uint8_t)v;
            p[1] = (uint8_t)(v >> 8);
            p[2] = (uint8_t)(v >> 16);
        } else {
            alice_wav_set32(p, (uint32_t)alice_wav_quantize(x, 32));
        }
    }

    *out_data = d;
    *out_size = total;
    return ALICE_AUDIO_OK;
}

ALICE_AUDIO_API alice_audio_result alice_wav_load(const char *path, alice_wav *wav) {
    FILE *f;
    long n;
    void *data;
    alice_audio_result r;

    if (!path || !wav)
        return ALICE_AUDIO_ERROR_ARGUMENT;

    f = fopen(path, "rb");
    if (!f) return ALICE_AUDIO_ERROR_ARGUMENT;

    if (fseek(f, 0, SEEK_END) || (n = ftell(f)) < 0 || fseek(f, 0, SEEK_SET)) {
        fclose(f);
        return ALICE_AUDIO_ERROR_ARGUMENT;
    }

    if (n < 12) {
        fclose(f);
        return ALICE_AUDIO_ERROR_UNSUPPORTED;
    }

    data = ALICE_AUDIO_MALLOC((size_t)n);
    if (!data) {
        fclose(f);
        return ALICE_AUDIO_ERROR_MEMORY;
    }

    if (fread(data, 1, (size_t)n, f) != (size_t)n) {
        ALICE_AUDIO_FREE(data);
        fclose(f);
        return ALICE_AUDIO_ERROR_ARGUMENT;
    }

    fclose(f);
    r = alice_wav_decode(data, (size_t)n, wav);
    ALICE_AUDIO_FREE(data);

    return r;
}

ALICE_AUDIO_API alice_audio_result alice_wav_save(
    const char *path, const float *samples, uint32_t frames, uint32_t channels,
    uint32_t rate, alice_wav_format format
) {
    void *data = NULL;
    size_t size = 0;
    FILE *f;
    alice_audio_result r;

    if (!path) return ALICE_AUDIO_ERROR_ARGUMENT;

    r = alice_wav_encode(samples, frames, channels, rate, format, &data, &size);
    if (r != ALICE_AUDIO_OK)
        return r;

    f = fopen(path, "wb");
    if (!f) {
        ALICE_AUDIO_FREE(data);
        return ALICE_AUDIO_ERROR_ARGUMENT;
    }

    r = fwrite(data, 1, size, f) == size ? ALICE_AUDIO_OK : ALICE_AUDIO_ERROR_ARGUMENT;
    if (fclose(f) != 0 && r == ALICE_AUDIO_OK)
        r = ALICE_AUDIO_ERROR_ARGUMENT;
    ALICE_AUDIO_FREE(data);

    return r;
}

#if defined(ALICE_BACKEND_WINMM)

static uint32_t alice_winmm_blocks_in_flight(const alice_audio *a) {
    uint32_t i, n = 0;
    for (i = 0; i < ALICE_WINMM_BLOCKS; ++i)
        if (a->headers[i].dwFlags & WHDR_INQUEUE)
            ++n;
    return n;
}

static int alice_winmm_submit(alice_audio *a, uint32_t slot) {
    WAVEHDR *h = &a->headers[slot];
    uint32_t available, frames;
    size_t frame_bytes = (size_t)a->channels * sizeof(int16_t);

    if (h->dwFlags & WHDR_INQUEUE)
        return 0;

    available = alice_audio_queued(a);
    if (available == 0)
        return 0;
    if (available < a->block_frames && alice_winmm_blocks_in_flight(a) > 1)
        return 0;

    if (h->dwFlags & WHDR_PREPARED)
        waveOutUnprepareHeader(a->wave, h, sizeof(*h));

    frames = alice_audio_read(a, a->blocks[slot], a->block_frames);
    if (frames == 0) return 0;

    ZeroMemory(h, sizeof(*h));
    h->lpData = (LPSTR)a->blocks[slot];
    h->dwBufferLength = (DWORD)(frames * frame_bytes);

    if (waveOutPrepareHeader(a->wave, h, sizeof(*h)) != MMSYSERR_NOERROR
    ||  waveOutWrite(a->wave, h, sizeof(*h)) != MMSYSERR_NOERROR
    ) {
        alice_audio_set_error(a, -1);
        return 0;
    }

    return 1;
}

static DWORD WINAPI alice_winmm_worker(LPVOID arg) {
    alice_audio *a = (alice_audio *)arg;
    uint32_t next_slot = 0;

    for (;;) {
        int playing, stop;
        alice_audio_get_flags(a, &playing, &stop);
        if (stop) break;

        if (playing) {
            while (alice_winmm_submit(a, next_slot)) {
                next_slot = (next_slot + 1) % ALICE_WINMM_BLOCKS;
            }
        }

        WaitForSingleObject(a->event, 2);
    }
    return 0;
}

static void alice_backend_close(alice_audio *a) {
    uint32_t i;

    if (a->thread) {
        alice_mutex_lock(&a->lock);
        a->stop = 1;
        alice_mutex_unlock(&a->lock);
        SetEvent(a->event);
        WaitForSingleObject(a->thread, INFINITE);
        CloseHandle(a->thread);
        a->thread = NULL;
    }
    if (a->wave) {
        waveOutReset(a->wave);
        for (i = 0; i < ALICE_WINMM_BLOCKS; ++i)
            if (a->headers[i].dwFlags & WHDR_PREPARED)
                waveOutUnprepareHeader(a->wave, &a->headers[i], sizeof(WAVEHDR));
        waveOutClose(a->wave);
        a->wave = NULL;
    }

    if (a->event) CloseHandle(a->event);

    for (i = 0; i < ALICE_WINMM_BLOCKS; ++i) {
        ALICE_AUDIO_FREE(a->blocks[i]);
    }
}

static alice_audio_result alice_backend_open(alice_audio *a, const alice_audio_config *cfg) {
    WAVEFORMATEX fmt;
    uint32_t i;
    (void)cfg;

    a->block_frames = a->period;
    for (i = 0; i < ALICE_WINMM_BLOCKS; ++i) {
        a->blocks[i] = (int16_t *)ALICE_AUDIO_CALLOC((size_t)a->block_frames * a->channels, sizeof(int16_t));
        if (!a->blocks[i])
            return ALICE_AUDIO_ERROR_MEMORY;
    }

    a->event = CreateEvent(NULL, FALSE, FALSE, NULL);
    if (!a->event) return ALICE_AUDIO_ERROR_THREAD;

    ZeroMemory(&fmt, sizeof(fmt));
    fmt.wFormatTag      = WAVE_FORMAT_PCM;
    fmt.nChannels       = (WORD)a->channels;
    fmt.nSamplesPerSec  = a->rate;
    fmt.wBitsPerSample  = 16;
    fmt.nBlockAlign     = (WORD)(a->channels * sizeof(int16_t));
    fmt.nAvgBytesPerSec = fmt.nSamplesPerSec * fmt.nBlockAlign;
    if (waveOutOpen(&a->wave, WAVE_MAPPER, &fmt, (DWORD_PTR)a->event, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) {
        a->wave = NULL;
        return ALICE_AUDIO_ERROR_DEVICE;
    }

    a->thread = CreateThread(NULL, 0, alice_winmm_worker, a, 0, NULL);
    if (!a->thread) return ALICE_AUDIO_ERROR_THREAD;
    
    return ALICE_AUDIO_OK;
}

static void alice_backend_set_playing(alice_audio *a, int playing) {
    if (!a->wave) return;
    if (playing)
        waveOutRestart(a->wave);
    else
        waveOutPause(a->wave);
    
    SetEvent(a->event);
}

#elif defined(ALICE_BACKEND_ALSA)

static void alice_alsa_write_all(alice_audio *a, const int16_t *data, uint32_t frames) {
    while (frames > 0) {
        snd_pcm_sframes_t r = snd_pcm_writei(a->pcm, data, frames);
        if (r < 0) {
            int recovered = snd_pcm_recover(a->pcm, (int)r, 1);
            if (recovered < 0)
            {
                alice_audio_set_error(a, (int32_t)recovered);
                alice_sleep_ms(10);
                return;
            }
            continue;
        }

        data   += (size_t)r * a->channels;
        frames -= (uint32_t)r;
    }
}

static void *alice_alsa_worker(void *arg) {
    alice_audio *a = (alice_audio *)arg;
    int device_paused = 0;

    for (;;) {
        int playing, stop;
        uint32_t frames;

        alice_audio_get_flags(a, &playing, &stop);
        if (stop) break;
        if (!playing) {
            if (!device_paused) {
                if (a->can_pause) {
                    snd_pcm_pause(a->pcm, 1);
                } else {
                    snd_pcm_drop(a->pcm);
                    snd_pcm_prepare(a->pcm);
                }
                device_paused = 1;
            }
            alice_sleep_ms(5);
            continue;
        }
        if (device_paused) {
            if (a->can_pause) snd_pcm_pause(a->pcm, 0);

            device_paused = 0;
        }

        frames = alice_audio_read(a, a->scratch, a->period);
        if (frames == 0) {
            alice_sleep_ms(1);
            continue;
        }

        alice_alsa_write_all(a, a->scratch, frames);
    }

    return NULL;
}

static void alice_backend_close(alice_audio *a) {
    if (a->thread_started) {
        alice_mutex_lock(&a->lock);
        a->stop = 1;
        alice_mutex_unlock(&a->lock);
        pthread_join(a->thread, NULL);
        a->thread_started = 0;
    }
    if (a->pcm) {
        snd_pcm_close(a->pcm);
        a->pcm = NULL;
    }
    ALICE_AUDIO_FREE(a->scratch);
    a->scratch = NULL;
}

static alice_audio_result alice_backend_open(alice_audio *a, const alice_audio_config *cfg) {
    snd_pcm_hw_params_t *hw;
    unsigned int rate;
    snd_pcm_uframes_t period, buffer;
    int dir = 0;

    if (snd_pcm_open(&a->pcm, cfg->device_name ? cfg->device_name : "default", SND_PCM_STREAM_PLAYBACK, 0) < 0) {
        a->pcm = NULL;
        return ALICE_AUDIO_ERROR_DEVICE;
    }

    snd_pcm_hw_params_alloca(&hw);
    if (snd_pcm_hw_params_any(a->pcm, hw) < 0
    ||  snd_pcm_hw_params_set_access(a->pcm, hw, SND_PCM_ACCESS_RW_INTERLEAVED) < 0
    ||  snd_pcm_hw_params_set_format(a->pcm, hw, SND_PCM_FORMAT_S16_LE) < 0
    ||  snd_pcm_hw_params_set_channels(a->pcm, hw, a->channels) < 0
    ) return ALICE_AUDIO_ERROR_DEVICE;

    snd_pcm_hw_params_set_rate_resample(a->pcm, hw, 1);
    rate = a->rate;
    if (snd_pcm_hw_params_set_rate_near(a->pcm, hw, &rate, &dir) < 0)
        return ALICE_AUDIO_ERROR_DEVICE;
    
    a->rate = rate;

    period = a->period;
    if (snd_pcm_hw_params_set_period_size_near(a->pcm, hw, &period, &dir) < 0)
        return ALICE_AUDIO_ERROR_DEVICE;

    buffer = period * 4;
    if (buffer < a->rate / 50)
        buffer = a->rate / 50;

    if (snd_pcm_hw_params_set_buffer_size_near(a->pcm, hw, &buffer) < 0)
        return ALICE_AUDIO_ERROR_DEVICE;

    if (snd_pcm_hw_params(a->pcm, hw) < 0)
        return ALICE_AUDIO_ERROR_DEVICE;

    snd_pcm_hw_params_get_period_size(hw, &period, &dir);
    a->period = (uint32_t)period;
    a->can_pause = snd_pcm_hw_params_can_pause(hw) != 0;

    if (snd_pcm_prepare(a->pcm) < 0)
        return ALICE_AUDIO_ERROR_DEVICE;

    a->scratch = (int16_t *)ALICE_AUDIO_CALLOC((size_t)a->period * a->channels, sizeof(int16_t));
    if (!a->scratch)
        return ALICE_AUDIO_ERROR_MEMORY;

    if (pthread_create(&a->thread, NULL, alice_alsa_worker, a) != 0)
        return ALICE_AUDIO_ERROR_THREAD;

    a->thread_started = 1;

    return ALICE_AUDIO_OK;
}

static void alice_backend_set_playing(alice_audio *a, int playing) {
    (void)a;
    (void)playing;
}

// TODO: fix, it's buggy
#elif defined(ALICE_BACKEND_COREAUDIO)

static void alice_coreaudio_callback(void *user, AudioQueueRef queue, AudioQueueBufferRef buffer) {
    alice_audio *a = (alice_audio *)user;
    uint32_t capacity_frames = buffer->mAudioDataBytesCapacity / (a->channels * sizeof(int16_t));
    uint32_t frames = alice_audio_read(a, (int16_t *)buffer->mAudioData, capacity_frames);

    if (frames < capacity_frames) {
        memset(
            (int16_t *)buffer->mAudioData + (size_t)frames * a->channels,
            0,
            (size_t)(capacity_frames - frames) * a->channels * sizeof(int16_t)
        );
    }
    buffer->mAudioDataByteSize = capacity_frames * a->channels * (uint32_t)sizeof(int16_t);
    if (AudioQueueEnqueueBuffer(queue, buffer, 0, NULL) != 0)
        alice_audio_set_error(a, ALICE_AUDIO_ERROR_DEVICE);
}

static void alice_backend_close(alice_audio *a) {
    if (a->queue) {
        AudioQueueStop(a->queue, true);
        AudioQueueDispose(a->queue, true);
        a->queue = NULL;
    }
}

static alice_audio_result alice_backend_open(alice_audio *a, const alice_audio_config *cfg) {
    AudioStreamBasicDescription fmt;
    uint32_t i, bytes;

    memset(&fmt, 0, sizeof(fmt));
    fmt.mSampleRate       = (Float64)a->rate;
    fmt.mFormatID         = kAudioFormatLinearPCM;
    fmt.mFormatFlags      = kLinearPCMFormatFlagIsSignedInteger | kLinearPCMFormatFlagIsPacked;
    fmt.mBitsPerChannel   = 16;
    fmt.mChannelsPerFrame = a->channels;
    fmt.mFramesPerPacket  = 1;
    fmt.mBytesPerFrame    = a->channels * (uint32_t)sizeof(int16_t);
    fmt.mBytesPerPacket   = fmt.mBytesPerFrame;

    if (AudioQueueNewOutput(&fmt, alice_coreaudio_callback, a, NULL, NULL, 0, &a->queue) != 0) {
        a->queue = NULL;
        return ALICE_AUDIO_ERROR_DEVICE;
    }

    bytes = a->period * fmt.mBytesPerFrame;
    for (i = 0; i < ALICE_COREAUDIO_BUFFERS; ++i) {
        if (AudioQueueAllocateBuffer(a->queue, bytes, &a->buffers[i]) != 0) {
            return ALICE_AUDIO_ERROR_MEMORY;
        }
        a->buffers[i]->mAudioDataByteSize = bytes;
        memset(a->buffers[i]->mAudioData, 0, bytes);
        AudioQueueEnqueueBuffer(a->queue, a->buffers[i], 0, NULL);
    }

    if (cfg->start_playing && AudioQueueStart(a->queue, NULL) != 0)
        return ALICE_AUDIO_ERROR_DEVICE;

    return ALICE_AUDIO_OK;
}

static void alice_backend_set_playing(alice_audio *a, int playing) {
    if (!a->queue) return;
    if (playing)
        AudioQueueStart(a->queue, NULL);
    else
        AudioQueuePause(a->queue);
}

#elif defined(ALICE_BACKEND_WEBAUDIO)

EM_JS(int, alice_web_audio_open, (int rate, int channels, int *actual_rate), {
    var AC = (typeof window !== "undefined") ? (window.AudioContext || window.webkitAudioContext) : null;
    if (!AC) { return 0; }
    var A = Module["aliceAudio"];
    if (!A) {
        A = Module["aliceAudio"] = {
            next: 1,
            devs: {},
            unlock: null
        };
    }
    var ctx = null;
    try {
        ctx = new AC({
            sampleRate: rate,
            latencyHint: "interactive"
        });
    } catch (e) {
        try {
            ctx = new AC();
        } catch (e2) {
            return 0;
        }
    }

    var id = A.next++;
    A.devs[id] = { ctx: ctx, ch: channels, next: 0, paused: false };
    HEAP32[actual_rate >>> 2] = Math.round(ctx.sampleRate);

    if (!A.unlock) {
        A.events = ["pointerdown", "pointerup", "mousedown", "keydown", "touchend"];
        A.unlock = function() {
            for (var k in A.devs) {
                var d = A.devs[k];
                if (!d.paused && d.ctx.state === "suspended") {
                    d.ctx.resume().catch(function() { });
                }
            }
        };
        for (var i = 0; i < A.events.length; i++) {
            document.addEventListener(A.events[i], A.unlock, true);
        }
    }
    return id;
});

EM_JS(void, alice_web_audio_close, (int id), {
    var A = Module["aliceAudio"];
    if (!A || !A.devs[id]) { return; }
    try {
        A.devs[id].ctx.close().catch(function() { });
    } catch (e) { }
    
    delete A.devs[id];
    if (Object.keys(A.devs).length === 0) {
        for (var i = 0; i < A.events.length; i++) {
            document.removeEventListener(A.events[i], A.unlock, true);
        }
        Module["aliceAudio"] = null;
    }
});

EM_JS(void, alice_web_audio_set_playing, (int id, int playing), {
    var A = Module["aliceAudio"];
    if (!A || !A.devs[id]) { return; }
    var d = A.devs[id];
    d.paused = !playing;
    try {
        if (playing) {
            d.ctx.resume().catch(function() { });
        } else {
            d.ctx.suspend().catch(function() { });
        }
    } catch (e) { }
});

EM_JS(double, alice_web_audio_lead, (int id), {
    var A = Module["aliceAudio"];
    if (!A || !A.devs[id]) { return 1e9; }
    var d = A.devs[id];
    var l = d.next - d.ctx.currentTime;
    return l > 0 ? l : 0;
});

EM_JS(void, alice_web_audio_submit, (int id, const short *samples, int frames), {
    var A = Module["aliceAudio"];
    if (!A || !A.devs[id] || frames <= 0) { return; }
    var d = A.devs[id];
    var ctx = d.ctx;
    var ch = d.ch;
    var buf = ctx.createBuffer(ch, frames, ctx.sampleRate);
    var base = samples >>> 1;
    for (var c = 0; c < ch; c++) {
        var out = buf.getChannelData(c);
        for (var i = 0; i < frames; i++) { out[i] = HEAP16[base + i * ch + c] / 32768; }
    }
    var src = ctx.createBufferSource();
    src.buffer = buf;
    src.connect(ctx.destination);
    var now = ctx.currentTime;
    if (d.next < now) { d.next = now + 0.005; }
    src.start(d.next);
    d.next += frames / ctx.sampleRate;
});

static void alice_web_audio_tick(void *user) {
    alice_audio *a = (alice_audio *)user;
    int playing, stop;
    double lead;

    alice_audio_get_flags(a, &playing, &stop);
    if (!playing || stop)
        return;

    lead = alice_web_audio_lead(a->handle);
    while (lead < a->lead) {
        uint32_t frames = alice_audio_read(a, a->scratch, a->chunk);
        if (frames == 0)
            break;
        alice_web_audio_submit(a->handle, a->scratch, (int)frames);
        lead += (double)frames / (double)a->rate;
    }
}

static void alice_backend_close(alice_audio *a) {
    if (a->timer_set) {
        emscripten_clear_interval(a->timer);
        a->timer_set = 0;
    }
    if (a->handle) {
        alice_web_audio_close(a->handle);
        a->handle = 0;
    }
    ALICE_AUDIO_FREE(a->scratch);
    a->scratch = NULL;
}

static alice_audio_result alice_backend_open(alice_audio *a, const alice_audio_config *cfg) {
    int actual = 0;
    double interval_ms;

    a->handle = alice_web_audio_open((int)a->rate, (int)a->channels, &actual);
    if (!a->handle || actual <= 0)
        return ALICE_AUDIO_ERROR_DEVICE;
    a->rate = (uint32_t)actual;

    a->chunk = a->period;
    if (a->chunk < a->rate / 100u)
        a->chunk = a->rate / 100u;
    a->lead = cfg->low_latency ? 0.03 : 0.06;
    if (a->lead < 3.0 * (double)a->chunk / (double)a->rate)
        a->lead = 3.0 * (double)a->chunk / (double)a->rate;

    a->scratch = (int16_t *)ALICE_AUDIO_CALLOC((size_t)a->chunk * a->channels, sizeof(int16_t));
    if (!a->scratch)
        return ALICE_AUDIO_ERROR_MEMORY;

    if (!cfg->start_playing)
        alice_web_audio_set_playing(a->handle, 0);

    interval_ms = 500.0 * (double)a->chunk / (double)a->rate;
    if (interval_ms < 4.0)
        interval_ms = 4.0;
    a->timer = emscripten_set_interval(alice_web_audio_tick, interval_ms, a);
    a->timer_set = 1;
    return ALICE_AUDIO_OK;
}

static void alice_backend_set_playing(alice_audio *a, int playing) {
    if (a->handle)
        alice_web_audio_set_playing(a->handle, playing);
}

#else // No backend

static void alice_backend_close(alice_audio *a) { (void)a; }
static alice_audio_result alice_backend_open(alice_audio *a, const alice_audio_config *cfg) {
    (void)a;
    (void)cfg;
    return ALICE_AUDIO_OK;
}
static void alice_backend_set_playing(alice_audio *a, int playing) { (void)a; (void)playing; }

#endif /* backends */

ALICE_AUDIO_API void alice_audio_config_init(alice_audio_config *config) {
    if (!config) return;
    config->sample_rate   = ALICE_DEFAULT_RATE;
    config->channels      = 2;
    config->buffer_frames = ALICE_DEFAULT_QUEUE_FRAMES;
    config->period_frames = 128;
    config->device_name   = NULL;
    config->start_playing = 1;
    config->low_latency   = 1;
}

static int alice_audio_sanitize_config(alice_audio_config *c) {
    uint32_t min_period = ALICE_MIN_PERIOD_FRAMES;

    if (c->sample_rate == 0
    ||  c->sample_rate > ALICE_MAX_SAMPLE_RATE
    )   return 0;
    
    if (c->channels == 0
    ||  c->channels > ALICE_MAX_CHANNELS
    )   return 0;

    if (c->buffer_frames > ALICE_MAX_QUEUE_FRAMES
    ||  c->period_frames > ALICE_MAX_QUEUE_FRAMES / 2
    )   return 0;

    if (c->buffer_frames == 0)
        c->buffer_frames = ALICE_DEFAULT_QUEUE_FRAMES;
    if (c->period_frames == 0)
        c->period_frames = c->low_latency ? 128 : 512;

#if defined(ALICE_BACKEND_WINMM)

    if (min_period < c->sample_rate / 100)
        min_period = c->sample_rate / 100;
#endif
    if (c->period_frames < min_period)
        c->period_frames = min_period;

    if (c->buffer_frames < c->period_frames * 2)
        c->buffer_frames = c->period_frames * 2;

    return 1;
}

ALICE_AUDIO_API alice_audio *alice_audio_open(const alice_audio_config *input) {
    alice_audio_config cfg;
    alice_audio *a;

    alice_audio_config_init(&cfg);
    if (input) cfg = *input;

    if (!alice_audio_sanitize_config(&cfg))
        return NULL;

    a = (alice_audio *)ALICE_AUDIO_CALLOC(1, sizeof(*a));
    if (!a) return NULL;
    a->rate     = cfg.sample_rate;
    a->channels = cfg.channels;
    a->capacity = cfg.buffer_frames;
    a->period   = cfg.period_frames;
    a->playing  = cfg.start_playing != 0;
    a->volume   = 1.0f;

    a->ring = (int16_t *)ALICE_AUDIO_CALLOC((size_t)a->capacity * a->channels, sizeof(int16_t));
    if (!a->ring) {
        ALICE_AUDIO_FREE(a);
        return NULL;
    }
    alice_mutex_init(&a->lock);

    if (alice_backend_open(a, &cfg) != ALICE_AUDIO_OK) {
        alice_backend_close(a);
        alice_mutex_destroy(&a->lock);
        ALICE_AUDIO_FREE(a->ring);
        ALICE_AUDIO_FREE(a);
        return NULL;
    }

    return a;
}

ALICE_AUDIO_API void alice_audio_close(alice_audio *a) {
    if (!a) return;
    alice_backend_close(a);
    alice_mutex_destroy(&a->lock);
    ALICE_AUDIO_FREE(a->ring);
    ALICE_AUDIO_FREE(a);
}

static alice_audio_result alice_audio_set_playing(alice_audio *a, int playing) {
    if (!a) return ALICE_AUDIO_ERROR_ARGUMENT;

    alice_mutex_lock(&a->lock);
    a->playing = playing;
    alice_mutex_unlock(&a->lock);
    alice_backend_set_playing(a, playing);

    return ALICE_AUDIO_OK;
}

ALICE_AUDIO_API alice_audio_result alice_audio_start(alice_audio *a) { return alice_audio_set_playing(a, 1); }
ALICE_AUDIO_API alice_audio_result alice_audio_pause(alice_audio *a) { return alice_audio_set_playing(a, 0); }

////////////////////////////////////////////////////////////
//   Synth   ///////////////////////////////////////
////////////////////////////////////////////

#define ALICE_PI 3.14159265358979323846

enum {
    ALICE_STAGE_IDLE = 0,
    ALICE_STAGE_ATTACK,
    ALICE_STAGE_DECAY,
    ALICE_STAGE_SUSTAIN,
    ALICE_STAGE_RELEASE
};

static double alice_clamp(double x, double lo, double hi) {
    if (x != x) x = 0.0;
    return x < lo ? lo : (x > hi ? hi : x);
}

static double alice_seconds(double x) {
    return alice_clamp(x, 0.0, 1e6);
}

static double alice_poly_blep(double t, double dt) {
    if (t < dt) {
        t /= dt;
        return t + t - t * t - 1.0;
    }

    if (t > 1.0 - dt) {
        t = (t - 1.0) / dt;
        return t * t + t + t + 1.0;
    }
    return 0.0;
}

static double alice_synth_rate(const alice_synth_voice *v) {
    return v->sample_rate > 0.0 ? v->sample_rate : (double)ALICE_DEFAULT_RATE;
}

ALICE_AUDIO_API void alice_synth_init(alice_synth_voice *v, uint32_t rate, alice_waveform wave) {
    if (!v) return;
    memset(v, 0, sizeof(*v));
    v->sample_rate     = rate ? (double)rate : (double)ALICE_DEFAULT_RATE;
    v->amplitude       = 0.25;
    v->attack_seconds  = 0.002; // short ramp to avoid on/off clicking
    v->decay_seconds   = 0.08;
    v->sustain_level   = 0.7;
    v->release_seconds = 0.02;
    v->pulse_width     = 0.5;
    v->vibrato_rate    = 5.0;
    v->tremolo_rate    = 5.0;
    v->waveform        = (uint32_t)wave;
    v->noise_state     = 0x1234ABCDu;
    v->target_frequency = 440.0;
    alice_synth_set_frequency(v, 440.0);
}

ALICE_AUDIO_API double alice_synth_midi_frequency(int note) {
    return 440.0 * pow(2.0, ((double)note - 69.0) / 12.0);
}

ALICE_AUDIO_API void alice_synth_set_frequency(alice_synth_voice *v, double hz) {
    if (!v) return;

    v->target_frequency = alice_clamp(hz, 0.0, alice_synth_rate(v) * 0.5);
    if (v->portamento_seconds <= 0.0)
        v->frequency = v->target_frequency;
    v->phase_step = v->frequency / alice_synth_rate(v);
}

ALICE_AUDIO_API void alice_synth_set_amplitude(alice_synth_voice *v, double amp) {
    if (v) v->amplitude = alice_clamp(amp, 0.0, 1.0);
}

ALICE_AUDIO_API void alice_synth_gate(alice_synth_voice *v, int enabled) {
    if (!v) return;
    if (enabled && !v->gate) {
        v->envelope_stage = ALICE_STAGE_ATTACK;
    } else if (!enabled && v->gate) {
        v->envelope_stage = ALICE_STAGE_RELEASE;
        v->release_level = v->envelope;
    }
    v->gate = enabled ? 1u : 0u;
}

ALICE_AUDIO_API void alice_synth_set_envelope(alice_synth_voice *v, double attack, double release) {
    if (!v) return;
    v->attack_seconds  = alice_seconds(attack);
    v->release_seconds = alice_seconds(release);
}

ALICE_AUDIO_API void alice_synth_set_adsr(alice_synth_voice *v, double attack, double decay, double sustain, double release) {
    if (!v) return;
    v->attack_seconds  = alice_seconds(attack);
    v->decay_seconds   = alice_seconds(decay);
    v->sustain_level   = alice_clamp(sustain, 0.0, 1.0);
    v->release_seconds = alice_seconds(release);
}

ALICE_AUDIO_API void alice_synth_set_waveform(alice_synth_voice *v, alice_waveform wave) {
    if (v && (unsigned)wave <= (unsigned)ALICE_WAVE_NOISE)
        v->waveform = (uint32_t)wave;
}

ALICE_AUDIO_API void alice_synth_set_pulse_width(alice_synth_voice *v, double width) {
    if (v) v->pulse_width = alice_clamp(width, 0.01, 0.99);
}

ALICE_AUDIO_API void alice_synth_set_filter(alice_synth_voice *v, double cutoff) {
    if (!v) return;
    v->filter_cutoff = cutoff > 0.0 ? alice_clamp(cutoff, 1.0, alice_synth_rate(v) * 0.5) : 0.0;
}

ALICE_AUDIO_API void alice_synth_set_vibrato(alice_synth_voice *v, double depth, double rate) {
    if (!v) return;
    v->vibrato_depth = alice_clamp(depth, 0.0, 24.0);
    v->vibrato_rate  = alice_clamp(rate, 0.0, 20000.0);
}

ALICE_AUDIO_API void alice_synth_set_tremolo(alice_synth_voice *v, double depth, double rate) {
    if (!v) return;
    v->tremolo_depth = alice_clamp(depth, 0.0, 1.0);
    v->tremolo_rate  = alice_clamp(rate, 0.0, 20000.0);
}

ALICE_AUDIO_API void alice_synth_set_portamento(alice_synth_voice *v, double seconds) {
    if (v) v->portamento_seconds = alice_seconds(seconds);
}

ALICE_AUDIO_API void alice_synth_set_pitch_bend(alice_synth_voice *v, double semitones) {
    if (v) v->pitch_bend = alice_clamp(semitones, -48.0, 48.0);
}

ALICE_AUDIO_API void alice_synth_reset(alice_synth_voice *v) {
    if (!v) return;
    v->phase = 0.0;
    v->envelope = 0.0;
    v->release_level = 0.0;
    v->filter_state = 0.0;
    v->modulation_phase = 0.0;
    v->tremolo_phase = 0.0;
    v->gate = 0;
    v->envelope_stage = ALICE_STAGE_IDLE;
}

static double alice_synth_oscillator(alice_synth_voice *v) {
    double t = v->phase;
    double dt = v->phase_step;

    switch (v->waveform) {
    case ALICE_WAVE_SQUARE: {
        double width = alice_clamp(v->pulse_width, 0.01, 0.99);
        double x = t < width ? 1.0 : -1.0;
        x += alice_poly_blep(t, dt);
        x -= alice_poly_blep(fmod(t + 1.0 - width, 1.0), dt);
        return x;
    }

    case ALICE_WAVE_TRIANGLE:
        return 1.0 - 4.0 * fabs(t - 0.5);

    case ALICE_WAVE_SAWTOOTH:
        return 2.0 * t - 1.0 - alice_poly_blep(t, dt);

    case ALICE_WAVE_NOISE:
        if (v->noise_state == 0)
            v->noise_state = 0x1234ABCDu;
        v->noise_state ^= v->noise_state << 13;
        v->noise_state ^= v->noise_state >> 17;
        v->noise_state ^= v->noise_state << 5;
        return (double)v->noise_state / 2147483647.5 - 1.0;

    case ALICE_WAVE_SINE:
    default:
        return sin(2.0 * ALICE_PI * t);
    }
}

static void alice_synth_envelope_step(alice_synth_voice *v, double rate) {
    if (v->gate) {
        if (v->envelope_stage <= ALICE_STAGE_ATTACK) {

            v->envelope += v->attack_seconds > 0.0
                ? 1.0 / (v->attack_seconds * rate)
                : 1.0;

            if (v->envelope >= 1.0) {
                v->envelope = 1.0;
                v->envelope_stage = ALICE_STAGE_DECAY;
            }
        } else if (v->envelope_stage == ALICE_STAGE_DECAY) {
            v->envelope -= v->decay_seconds > 0.0
                ? (1.0 - v->sustain_level) / (v->decay_seconds * rate)
                : 1.0;

            if (v->envelope <= v->sustain_level) {
                v->envelope = v->sustain_level;
                v->envelope_stage = ALICE_STAGE_SUSTAIN;
            }
        }
    } else {
        if (v->envelope > v->release_level)
            v->release_level = v->envelope;

        if (v->release_seconds > 0.0)
            v->envelope -= v->release_level / (v->release_seconds * rate);
        else
            v->envelope = 0.0;

        if (v->envelope <= 0.0) {
            v->envelope = 0.0;
            v->release_level = 0.0;
            v->envelope_stage = ALICE_STAGE_IDLE;
        }
    }
}

static float alice_synth_tick(alice_synth_voice *v) {
    double rate = alice_synth_rate(v);
    double frequency = v->frequency, tremolo, x;

    if (v->portamento_seconds > 0.0) {
        double difference = v->target_frequency - v->frequency;

        if (fabs(difference) < 0.01)
            v->frequency = v->target_frequency;
        else {
            v->frequency
            +=  difference
            *   (1.0 - exp(-4.0 / (v->portamento_seconds * rate)));
        }
    } else {
        v->frequency = v->target_frequency;
    }
    frequency = v->frequency;

    v->modulation_phase += v->vibrato_rate / rate;
    if (v->modulation_phase >= 1.0)
        v->modulation_phase -= floor(v->modulation_phase);
    
    if (v->pitch_bend != 0.0 || v->vibrato_depth != 0.0) {
        double modulation = sin(2.0 * ALICE_PI * v->modulation_phase);
        frequency *= pow(2.0, (v->pitch_bend + modulation * v->vibrato_depth) / 12.0);
    }

    frequency = alice_clamp(frequency, 0.0, rate * 0.5);
    v->phase_step = frequency / rate;

    x = alice_synth_oscillator(v);
    v->phase += v->phase_step;
    if (v->phase >= 1.0) v->phase -= floor(v->phase);

    alice_synth_envelope_step(v, rate);

    if (v->filter_cutoff > 0.0) {
        double coefficient
        =   1.0
        -   exp(-2.0 * ALICE_PI * v->filter_cutoff / rate);

        v->filter_state
        +=  coefficient
        *   (x - v->filter_state);

        x = v->filter_state;
    }

    v->tremolo_phase += v->tremolo_rate / rate;
    if (v->tremolo_phase >= 1.0)
        v->tremolo_phase -= floor(v->tremolo_phase);
    
    tremolo
    =   1.0
    -   v->tremolo_depth
    *   (0.5 - 0.5 * sin(2.0 * ALICE_PI * v->tremolo_phase));

    return (float)(x * v->amplitude * v->envelope * tremolo);
}

ALICE_AUDIO_API float alice_synth_next(alice_synth_voice *v) {
    return v ? alice_synth_tick(v) : 0.0f;
}

ALICE_AUDIO_API void alice_synth_mix(alice_synth_voice *v, float *out, uint32_t frames, uint32_t channels, float pan) {
    uint32_t i;
    float left, right;
    double angle;

    if (!v || !out || (channels != 1 && channels != 2))
        return;

    if (!v->gate && v->envelope <= 0.0) {
        v->phase = fmod(v->phase + (double)frames * v->phase_step, 1.0);
        return;
    }

    // equal power panning
    angle = (alice_clamp((double)pan, -1.0, 1.0) + 1.0) * (ALICE_PI / 4.0);
    left  = (float)cos(angle);
    right = (float)sin(angle);

    for (i = 0; i < frames; ++i) {
        float s = alice_synth_tick(v);
        if (channels == 1) {
            out[i] += s;
        } else {
            out[i * 2]     += s * left;
            out[i * 2 + 1] += s * right;
        }
    }
}

#endif /* ALICE_AUDIO_IMPLEMENTATION_ONCE */
#endif /* ALICE_AUDIO_IMPLEMENTATION */