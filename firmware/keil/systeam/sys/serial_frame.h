#ifndef BALL_SERIAL_FRAME_H
#define BALL_SERIAL_FRAME_H

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

/* Accept header bytes in the payload. On a bad tail keep a possible next prefix. */
static inline bool frame_push(uint8_t *buf, uint8_t *used, uint8_t size, uint8_t byte)
{
    buf[(*used)++] = byte;
    while (*used) {
        if (buf[0] == 0xA3 && (*used == 1 || buf[1] == 0xB3)) {
            if (*used < size) return false;
            if (buf[size - 1] == 0xC3) {
                *used = 0;
                return true;
            }
        }
        --*used;
        memmove(buf, buf + 1, *used);
    }
    return false;
}

#endif
