/* live_test.c - try the installed US-1800 through Core Audio, the same way an audio app does. Run with tools/live_test.sh.
 *   live_test meter [seconds=30]    live level of the 14 inputs; makes no sound
 *   live_test tone                  quiet 440 Hz tone (-34 dBFS): 2 s on output 1 (left), then 2 s on output 2 (right) */
#include <CoreAudio/CoreAudio.h>
#include <math.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#define IN_CH 14
#define OUT_CH 4
#define RATE 48000.0
static _Atomic float g_peak[IN_CH];
static _Atomic unsigned long g_frames;
static int g_tone;
static unsigned long g_pos;

static OSStatus io(AudioObjectID d, const AudioTimeStamp *now, const AudioBufferList *in, const AudioTimeStamp *it,
                   AudioBufferList *out, const AudioTimeStamp *ot, void *ref)
{
    (void)d; (void)now; (void)it; (void)ot; (void)ref;
    if (in && in->mNumberBuffers && in->mBuffers[0].mNumberChannels == IN_CH) {
        const float *p = in->mBuffers[0].mData; UInt32 n = in->mBuffers[0].mDataByteSize / (4 * IN_CH);
        for (int c = 0; c < IN_CH; c++) {
            float m = atomic_load(&g_peak[c]);
            for (UInt32 f = 0; f < n; f++) { float v = fabsf(p[f * IN_CH + c]); if (v > m) m = v; }
            atomic_store(&g_peak[c], m);
        }
        atomic_fetch_add(&g_frames, n);
    }
    if (out && out->mNumberBuffers && out->mBuffers[0].mNumberChannels == OUT_CH) {
        float *p = out->mBuffers[0].mData; UInt32 n = out->mBuffers[0].mDataByteSize / (4 * OUT_CH);
        memset(p, 0, out->mBuffers[0].mDataByteSize);
        for (UInt32 f = 0; g_tone && f < n; f++, g_pos++) {
            double t = g_pos / RATE, seg = fmod(t, 2.0); int ch = (int)(t / 2.0);
            if (ch > 1) continue;
            double env = fmin(1, fmin(seg, 2.0 - seg) / 0.05);          /* 50 ms fades: no clicks */
            p[f * OUT_CH + ch] = (float)(0.02 * env * sin(2 * M_PI * 440.0 * t));
        }
    }
    return 0;
}

int main(int argc, char **argv)
{
    g_tone = argc > 1 && !strcmp(argv[1], "tone");
    double secs = g_tone ? 4.3 : argc > 2 ? atof(argv[2]) : 30;
    if (!g_tone && (argc < 2 || strcmp(argv[1], "meter"))) { fprintf(stderr, "usage: live_test meter [seconds] | tone\n"); return 1; }
    CFStringRef uid = CFSTR("US1800-Userspace"); AudioObjectID dev = 0; UInt32 sz = sizeof dev;
    AudioObjectPropertyAddress a = { kAudioHardwarePropertyTranslateUIDToDevice, kAudioObjectPropertyScopeGlobal, kAudioObjectPropertyElementMain };
    if (AudioObjectGetPropertyData(kAudioObjectSystemObject, &a, sizeof uid, &uid, &sz, &dev) || !dev) { fprintf(stderr, "TASCAM US-1800 audio device not found\n"); return 1; }
    AudioDeviceIOProcID id; OSStatus s = AudioDeviceCreateIOProcID(dev, io, NULL, &id);
    if (!s) s = AudioDeviceStart(dev, id);
    if (s) { fprintf(stderr, "could not start audio (error %d)\n", (int)s); return 1; }
    if (g_tone) { printf("left (output 1), then right (output 2)...\n"); usleep((useconds_t)(secs * 1e6)); }
    uint64_t t0 = clock_gettime_nsec_np(CLOCK_UPTIME_RAW); unsigned long f0 = atomic_load(&g_frames);
    float best[IN_CH] = {0}; int tty = isatty(1);
    for (int k = 0; !g_tone && k < (int)(secs * 10); k++) {
        usleep(100000);
        if (tty && k) printf("\033[%dA", IN_CH);
        for (int c = 0; c < IN_CH; c++) {
            float v = atomic_exchange(&g_peak[c], 0); if (v > best[c]) best[c] = v;
            double db = v > 0 ? 20 * log10(v) : -144; int bar = (int)((db + 90) / 2); if (bar < 0) bar = 0; if (bar > 45) bar = 45;
            if (tty) printf("\033[Kin %2d %7.1f dB |%.*s\n", c + 1, db, bar, "#############################################");
        }
        fflush(stdout);
    }
    double rate = (atomic_load(&g_frames) - f0) / ((clock_gettime_nsec_np(CLOCK_UPTIME_RAW) - t0) / 1e9);
    AudioDeviceStop(dev, id); AudioDeviceDestroyIOProcID(dev, id);
    if (!g_tone) {
        int any = 0; printf("\nloudest (dB):");
        for (int c = 0; c < IN_CH; c++) { any |= best[c] > 0; printf(" %d:%.0f", c + 1, best[c] > 0 ? 20 * log10(best[c]) : -144.0); }
        printf("\nframes per second: %.0f\n", rate);
        if (!any) printf("Pure silence: allow Microphone for your terminal app in System Settings > Privacy & Security, then retry.\n");
    }
    return 0;
}
