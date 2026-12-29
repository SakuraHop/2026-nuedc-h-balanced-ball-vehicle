#include "key.h"

int task, sure;
volatile float shuiping_angle;

enum { PLUS, MINUS, CONFIRM, LEVEL, KEY_COUNT };
static volatile uint8_t pending;
static bool adjust_level;

static void debounce(unsigned index, bool pressed)
{
    static uint8_t ticks[KEY_COUNT];
    static bool down[KEY_COUNT];
    if (pressed == down[index]) {
        ticks[index] = 0;
    } else if (++ticks[index] >= 3) {  /* three 10 ms samples span 20 ms */
        down[index] = pressed;
        ticks[index] = 0;
        if (pressed) pending |= (uint8_t)(1U << index);
    }
}

void key_tick(void)
{
    debounce(PLUS, DL_GPIO_readPins(KEY_B_PORT, KEY_B_PLUS_PIN) == 0);
    debounce(MINUS, DL_GPIO_readPins(KEY_B_PORT, KEY_B_MINUS_PIN) == 0);
    debounce(CONFIRM, DL_GPIO_readPins(KEY_A_PORT, KEY_A_SURE_PIN) == 0);
    debounce(LEVEL, DL_GPIO_readPins(KEY_A_PORT, KEY_A_ANGLE_PIN) == 0);
}

void key_detection(void)
{
    uint32_t mask = __get_PRIMASK();
    __disable_irq();
    uint8_t events = pending;
    pending = 0;
    __set_PRIMASK(mask);
    if (events & (1U << LEVEL)) adjust_level = !adjust_level;
    int step = !!(events & (1U << PLUS)) - !!(events & (1U << MINUS));
    if (adjust_level) {
        shuiping_angle += 0.1f * step;
    } else {
        task += step;
        if (task < TASK_IDLE) task = TASK_IDLE;
        if (task > TASK_CAPTURE) task = TASK_CAPTURE;
    }
    if (events & (1U << CONFIRM)) sure = 1;
}
