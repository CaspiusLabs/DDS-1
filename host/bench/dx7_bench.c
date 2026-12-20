/* DDS-1: pomiar kosztu silnika DX7 z fm1_open (web/synth) na PC.
 * Renderuje N rownoczesnych glosow w blokach 128 ramek przy 44,1 kHz
 * i podaje czas na blok oraz obciazenie CPU wzgledem czasu rzeczywistego. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "synth_dx7.h"
#include "fm_patch.h"

#define RATE 44100u
#define BLOCK 128u

static double now_s(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}

static double run(unsigned voices, unsigned program, double seconds,
                  unsigned *active_out, int64_t *checksum)
{
    synth_dx7_t *s = synth_dx7_create((uint8_t)voices, RATE, BLOCK);
    if (!s) { fprintf(stderr, "synth_dx7_create failed\n"); exit(1); }
    uint8_t patch[SYNTH_DX7_EXPANDED_PATCH_BYTES];
    groove_fm_factory(patch, program);
    /* Sustain pedal on, so released voices keep sounding. */
    const uint8_t pedal[3] = {0xB0, 64, 127};
    synth_dx7_midi(s, patch, pedal, 3);
    for (unsigned v = 0; v < voices; ++v) {
        uint8_t on[3] = {0x90, (uint8_t)(36 + (v * 5) % 60), 100};
        synth_dx7_midi(s, patch, on, 3);
    }
    int32_t buf[BLOCK];
    unsigned blocks = (unsigned)(seconds * RATE / BLOCK);
    /* Warm-up: 0.1 s, not timed. */
    for (unsigned b = 0; b < 35; ++b) { memset(buf, 0, sizeof buf); synth_dx7_render(s, buf, BLOCK); }
    int64_t sum = 0;
    double t0 = now_s();
    for (unsigned b = 0; b < blocks; ++b) {
        memset(buf, 0, sizeof buf);
        synth_dx7_render(s, buf, BLOCK);
        sum += buf[b % BLOCK];
    }
    double dt = now_s() - t0;
    *active_out = synth_dx7_active(s);
    *checksum = sum;
    synth_dx7_destroy(s);
    return dt / blocks; /* seconds per block */
}

int main(int argc, char **argv)
{
    unsigned program = argc > 1 ? (unsigned)atoi(argv[1]) : 0;
    double seconds = argc > 2 ? atof(argv[2]) : 5.0;
    const double block_period = (double)BLOCK / RATE;
    printf("program %u, %.1f s audio per run, block %u @ %u Hz (%.3f ms)\n",
           program, seconds, BLOCK, RATE, block_period * 1e3);
    printf("voices active  us/block  CPU%%  us/voice/block\n");
    const unsigned counts[] = {1, 4, 8, 12, 16, 24, 32};
    for (unsigned i = 0; i < sizeof counts / sizeof *counts; ++i) {
        unsigned active; int64_t sum;
        double t = run(counts[i], program, seconds, &active, &sum);
        printf("%6u %6u %9.2f %5.1f %10.2f  (chk %lld)\n", counts[i], active,
               t * 1e6, 100.0 * t / block_period, t * 1e6 / counts[i],
               (long long)sum);
    }
    return 0;
}
