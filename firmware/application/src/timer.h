#ifndef ARENA_CLOCK__TIMER_H
#define ARENA_CLOCK__TIMER_H

#include <stdint.h>
#include <stdbool.h>

typedef enum {
    TIMER_STATE_IDLE = 0,
    TIMER_STATE_RUNNING,
    TIMER_STATE_PAUSED,
} timer_state_t;

timer_state_t Timer_GetState(void);

int Timer_Init(void (*timer_complete_cb_arg)(void));
void Timer_SetTime(uint8_t n_secs);
void Timer_Start(void);
void Timer_Pause(void);
void Timer_Clear(void);

void PutTimeOnDigits(uint8_t time_s, bool retransmit); //TODO this belongs somewhere else


#endif // ARENA_CLOCK__TIMER_H
