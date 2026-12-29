#ifndef BALL_WIT_FRAME_H
#define BALL_WIT_FRAME_H

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

/* WIT 0x51/52/53 frames contain four little-endian words and an 8-bit sum. */
typedef struct {
    uint8_t data[11];
    uint8_t used;
} WitFrame;

static inline bool wit_push(WitFrame *frame, uint8_t byte)
{
    uint8_t *p = frame->data;
    p[frame->used++] = byte;
    while (frame->used) {
        if (p[0] == 0x55 && (frame->used == 1 || (p[1] >= 0x51 && p[1] <= 0x53))) {
            if (frame->used < sizeof(frame->data)) return false;
            uint8_t sum = 0;
            for (unsigned i = 0; i < 10; ++i) sum += p[i];
            if (sum == p[10]) {
                frame->used = 0;
                return true;
            }
        }
        /* A truncated packet may contain the start of the next packet. */
        --frame->used;
        memmove(p, p + 1, frame->used);
    }
    return false;
}

static inline float wit_axis(const WitFrame *frame, unsigned offset, float scale)
{
    int16_t raw = (int16_t)(frame->data[offset] | (frame->data[offset + 1] << 8));
    return (float)raw / 32768.0f * scale;
}

/* 25 samples at 100 Hz. Saturate to avoid revalidating a disconnected sensor. */
#define IMU_EXPIRY_TICKS 25U

static inline void wit_age(volatile uint8_t *age)
{
    if (*age < IMU_EXPIRY_TICKS) ++*age;
}

#endif
