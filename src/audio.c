#include "audio.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define SAMPLE_RATE 44100
#define MAX_SAMPLES 44100  // 1 second max
#ifndef PI
#define PI 3.14159265358979f
#endif

static Sound sndTrade;
static Sound sndCombo;
static Sound sndPillage;
static Sound sndTierUp;
static Sound sndEasterEgg;
static Music bgMusic;

// Generate a sine wave tone (used by other Gen* functions pattern)
static Wave GenTone(float freq, float duration, float volume) __attribute__((unused));
static Wave GenTone(float freq, float duration, float volume) {
    int sampleCount = (int)(SAMPLE_RATE * duration);
    if (sampleCount > MAX_SAMPLES) sampleCount = MAX_SAMPLES;

    float *data = (float *)malloc(sampleCount * sizeof(float));
    for (int i = 0; i < sampleCount; i++) {
        float t = (float)i / SAMPLE_RATE;
        float envelope = 1.0f - t / duration; // linear fade out
        data[i] = sinf(2.0f * 3.14159f * freq * t) * volume * envelope;
    }

    Wave wave = {
        .frameCount = sampleCount,
        .sampleRate = SAMPLE_RATE,
        .sampleSize = 32,
        .channels = 1,
        .data = data
    };
    return wave;
}

// Generate a two-note rising tone
static Wave GenRising(float freq1, float freq2, float duration, float volume) {
    int sampleCount = (int)(SAMPLE_RATE * duration);
    if (sampleCount > MAX_SAMPLES) sampleCount = MAX_SAMPLES;

    float *data = (float *)malloc(sampleCount * sizeof(float));
    int half = sampleCount / 2;
    for (int i = 0; i < sampleCount; i++) {
        float t = (float)i / SAMPLE_RATE;
        float freq = (i < half) ? freq1 : freq2;
        float localT = (i < half) ? (float)i / half : (float)(i - half) / (sampleCount - half);
        float envelope = (1.0f - localT * 0.5f) * (1.0f - (float)i / sampleCount * 0.3f);
        data[i] = sinf(2.0f * 3.14159f * freq * t) * volume * envelope;
    }

    Wave wave = {
        .frameCount = sampleCount,
        .sampleRate = SAMPLE_RATE,
        .sampleSize = 32,
        .channels = 1,
        .data = data
    };
    return wave;
}

// Generate an arpeggio (multiple rising notes)
static Wave GenArpeggio(const float *freqs, int noteCount, float noteDur, float volume) {
    int totalSamples = (int)(SAMPLE_RATE * noteDur * noteCount);
    if (totalSamples > MAX_SAMPLES) totalSamples = MAX_SAMPLES;

    float *data = (float *)malloc(totalSamples * sizeof(float));
    int samplesPerNote = (int)(SAMPLE_RATE * noteDur);

    for (int i = 0; i < totalSamples; i++) {
        int noteIdx = i / samplesPerNote;
        if (noteIdx >= noteCount) noteIdx = noteCount - 1;
        float t = (float)i / SAMPLE_RATE;
        float localT = (float)(i % samplesPerNote) / samplesPerNote;
        float envelope = (1.0f - localT) * (1.0f - (float)i / totalSamples * 0.2f);
        data[i] = sinf(2.0f * 3.14159f * freqs[noteIdx] * t) * volume * envelope;
    }

    Wave wave = {
        .frameCount = totalSamples,
        .sampleRate = SAMPLE_RATE,
        .sampleSize = 32,
        .channels = 1,
        .data = data
    };
    return wave;
}

// Generate a low drone
static Wave GenDrone(float freq, float duration, float volume) {
    int sampleCount = (int)(SAMPLE_RATE * duration);
    if (sampleCount > MAX_SAMPLES) sampleCount = MAX_SAMPLES;

    float *data = (float *)malloc(sampleCount * sizeof(float));
    for (int i = 0; i < sampleCount; i++) {
        float t = (float)i / SAMPLE_RATE;
        float envelope = sinf(3.14159f * t / duration); // fade in and out
        float wave_val = sinf(2.0f * 3.14159f * freq * t) * 0.6f
                       + sinf(2.0f * 3.14159f * freq * 1.5f * t) * 0.3f
                       + sinf(2.0f * 3.14159f * freq * 0.5f * t) * 0.1f;
        data[i] = wave_val * volume * envelope;
    }

    Wave wave = {
        .frameCount = sampleCount,
        .sampleRate = SAMPLE_RATE,
        .sampleSize = 32,
        .channels = 1,
        .data = data
    };
    return wave;
}

void AudioInit(void) {
    InitAudioDevice();
    G.audioEnabled = true;

    // Trade success: short rising tone
    Wave wTrade = GenRising(440.0f, 660.0f, 0.25f, 0.15f);
    sndTrade = LoadSoundFromWave(wTrade);
    UnloadWave(wTrade);

    // Combo: two-note ascending chime
    Wave wCombo = GenRising(523.0f, 784.0f, 0.3f, 0.18f);
    sndCombo = LoadSoundFromWave(wCombo);
    UnloadWave(wCombo);

    // Pillage: low tense drone
    Wave wPillage = GenDrone(80.0f, 0.8f, 0.12f);
    sndPillage = LoadSoundFromWave(wPillage);
    UnloadWave(wPillage);

    // Tier up: triumphant short fanfare
    float fanfare[] = {523.0f, 659.0f, 784.0f, 1047.0f};
    Wave wTier = GenArpeggio(fanfare, 4, 0.12f, 0.16f);
    sndTierUp = LoadSoundFromWave(wTier);
    UnloadWave(wTier);

    // Easter egg: magical sparkle arpeggio
    float sparkle[] = {880.0f, 1109.0f, 1319.0f, 1568.0f, 1760.0f};
    Wave wEgg = GenArpeggio(sparkle, 5, 0.08f, 0.14f);
    sndEasterEgg = LoadSoundFromWave(wEgg);
    UnloadWave(wEgg);

    // Background music: medieval ambient loop — longer, richer
    {
        float dur = 12.0f; // 12 second loop for more variety
        int samples = (int)(SAMPLE_RATE * dur);
        float *pcm = (float *)malloc(samples * sizeof(float));

        // Four harmonic phases (3s each) to create chord progression
        // Dm -> Am -> Bb -> Am (medieval feel)
        float chords[][3] = {
            {146.83f, 174.61f, 220.0f},   // Dm: D3, F3, A3
            {110.0f,  130.81f, 164.81f},   // Am: A2, C3, E3
            {116.54f, 146.83f, 174.61f},   // Bb: Bb2, D3, F3
            {110.0f,  130.81f, 164.81f},   // Am: A2, C3, E3
        };
        int chordCount = 4;
        float chordDur = dur / chordCount;

        for (int i = 0; i < samples; i++) {
            float t = (float)i / SAMPLE_RATE;
            float val = 0.0f;

            // Determine current chord with smooth crossfade
            int ci = (int)(t / chordDur);
            if (ci >= chordCount) ci = chordCount - 1;
            float localT = t - ci * chordDur;
            float blend = 1.0f;
            float xfade = 0.4f; // crossfade zone in seconds
            if (localT < xfade && ci > 0) blend = localT / xfade;

            // Current chord tones
            for (int n = 0; n < 3; n++) {
                float freq = chords[ci][n];
                float phase = 2.0f * PI * freq * t;
                float lfo = 0.5f + 0.5f * sinf(2.0f * PI * (0.12f + n * 0.05f) * t);
                val += sinf(phase) * lfo * 0.035f * blend;
            }
            // Previous chord fade-out during crossfade
            if (localT < xfade && ci > 0) {
                float prevBlend = 1.0f - localT / xfade;
                for (int n = 0; n < 3; n++) {
                    float freq = chords[ci-1][n];
                    float phase = 2.0f * PI * freq * t;
                    float lfo = 0.5f + 0.5f * sinf(2.0f * PI * (0.12f + n * 0.05f) * t);
                    val += sinf(phase) * lfo * 0.035f * prevBlend;
                }
            }

            // High shimmer — pentatonic melody note (slow arpeggio)
            float shimmerNotes[] = {440.0f, 523.25f, 587.33f, 659.25f, 523.25f};
            int shimIdx = ((int)(t * 0.8f)) % 5;
            float shimEnv = 0.5f + 0.5f * sinf(2.0f * PI * 0.8f * t);
            val += sinf(2.0f * PI * shimmerNotes[shimIdx] * t) * 0.012f * shimEnv;

            // Sub-bass drone
            val += sinf(2.0f * PI * 73.42f * t) * 0.025f;

            // Smooth crossfade at loop boundaries
            float fade = 1.0f;
            int fadeLen = SAMPLE_RATE / 4; // 250ms fade
            if (i < fadeLen) fade = (float)i / fadeLen;
            else if (i > samples - fadeLen) fade = (float)(samples - i) / fadeLen;

            pcm[i] = val * fade;
        }

        // Convert float PCM to 16-bit PCM WAV in memory
        int dataBytes = samples * 2; // 16-bit = 2 bytes per sample
        int wavSize = 44 + dataBytes;
        unsigned char *wav = (unsigned char *)malloc(wavSize);

        // WAV header
        memcpy(wav, "RIFF", 4);
        int chunkSize = wavSize - 8;
        memcpy(wav + 4, &chunkSize, 4);
        memcpy(wav + 8, "WAVE", 4);
        memcpy(wav + 12, "fmt ", 4);
        int fmtSize = 16; memcpy(wav + 16, &fmtSize, 4);
        short audioFmt = 1; memcpy(wav + 20, &audioFmt, 2); // PCM
        short channels = 1; memcpy(wav + 22, &channels, 2);
        int sr = SAMPLE_RATE; memcpy(wav + 24, &sr, 4);
        int byteRate = SAMPLE_RATE * 2; memcpy(wav + 28, &byteRate, 4);
        short blockAlign = 2; memcpy(wav + 32, &blockAlign, 2);
        short bitsPerSample = 16; memcpy(wav + 34, &bitsPerSample, 2);
        memcpy(wav + 36, "data", 4);
        memcpy(wav + 40, &dataBytes, 4);

        // Convert float samples to 16-bit
        short *out = (short *)(wav + 44);
        for (int i = 0; i < samples; i++) {
            float s = pcm[i];
            if (s > 1.0f) s = 1.0f;
            if (s < -1.0f) s = -1.0f;
            out[i] = (short)(s * 32767.0f);
        }
        free(pcm);

        bgMusic = LoadMusicStreamFromMemory(".wav", wav, wavSize);
        free(wav);
        bgMusic.looping = true;
        SetMusicVolume(bgMusic, 0.5f);
        PlayMusicStream(bgMusic);
    }
}

void AudioClose(void) {
    UnloadMusicStream(bgMusic);
    UnloadSound(sndTrade);
    UnloadSound(sndCombo);
    UnloadSound(sndPillage);
    UnloadSound(sndTierUp);
    UnloadSound(sndEasterEgg);
    CloseAudioDevice();
}

void AudioPlayTrade(void)     { if (G.audioEnabled) PlaySound(sndTrade); }
void AudioPlayCombo(void)     { if (G.audioEnabled) PlaySound(sndCombo); }
void AudioPlayPillage(void)   { if (G.audioEnabled) PlaySound(sndPillage); }
void AudioPlayTierUp(void)    { if (G.audioEnabled) PlaySound(sndTierUp); }
void AudioPlayEasterEgg(void) { if (G.audioEnabled) PlaySound(sndEasterEgg); }

void AudioToggleMusic(bool mute) {
    if (mute) {
        PauseMusicStream(bgMusic);
    } else {
        ResumeMusicStream(bgMusic);
    }
}

void AudioUpdateMusic(void) {
    UpdateMusicStream(bgMusic);
}
