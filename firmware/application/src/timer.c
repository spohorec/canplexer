#include "timer.h"

#include <stdint.h>

#include <zephyr/kernel.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/gpio.h>

#include "output-ctrl.h"
#include "can.h"

// Timer state and time
static uint8_t timer_remaining_time;
static timer_state_t timer_state;


void one_sec_cb(struct k_timer *timer_id);
void one_sec_work_handler(struct k_work *work);

static void (*timer_complete_cb)(void);

K_TIMER_DEFINE(one_sec_timer, one_sec_cb, NULL);
K_WORK_DEFINE(one_sec_work, one_sec_work_handler);

static const uint8_t seven_seg_off   = 0x00;
static const uint8_t seven_seg_zero  = 0x3F;
static const uint8_t seven_seg_one   = 0x06;
static const uint8_t seven_seg_two   = 0x5B;
static const uint8_t seven_seg_three = 0x4F;
static const uint8_t seven_seg_four  = 0x66;
static const uint8_t seven_seg_five  = 0x6D;
static const uint8_t seven_seg_six   = 0x7D;
static const uint8_t seven_seg_seven = 0x07;
static const uint8_t seven_seg_eight = 0x7F;
static const uint8_t seven_seg_nine  = 0x6F;

static const uint8_t seven_segment_settings[11] = {
    seven_seg_zero,
    seven_seg_one,
    seven_seg_two,
    seven_seg_three,
    seven_seg_four,
    seven_seg_five,
    seven_seg_six,
    seven_seg_seven,
    seven_seg_eight,
    seven_seg_nine
};

/* Local Functions */
extern const struct gpio_dt_spec led2; 
void PutTimeOnDigits(uint8_t time_s, bool retransmit) {
    gpio_pin_toggle_dt(&led2);
    uint8_t n_minutes = time_s / 60;
    uint8_t n_secs = time_s - (n_minutes * 60);

    uint8_t digit_1 = n_minutes;
    uint8_t digit_2 = n_secs / 10;
    uint8_t digit_3 = n_secs % 10;

    output_ctrl_set_output(0, seven_segment_settings[digit_1]);
    output_ctrl_set_output(1, seven_segment_settings[digit_2]);
    output_ctrl_set_output(2, seven_segment_settings[digit_3]);

    if (retransmit) {
        can_msg_t msg;
        msg.cmd_code = ID_CMD_SET_OUTPUTS;
        msg.data[0] = time_s;
        can_transmit(&msg);
    }
}


void one_sec_cb(struct k_timer *timer_id)
{
    k_work_submit(&one_sec_work);
}

void one_sec_work_handler(struct k_work *work)
{
    if (timer_state == TIMER_STATE_RUNNING) {
        // decrement time remaining
        timer_remaining_time -= 1;
        // set digits
        PutTimeOnDigits(timer_remaining_time, true);
        if (timer_remaining_time == 0) {
            Timer_Clear();
            //NotifyTimerComplete();
            timer_complete_cb();
        }
    }
}


/* API */

int Timer_Init(void (*timer_complete_cb_arg)(void))
{
    timer_complete_cb = timer_complete_cb_arg;
    return 0;
}

timer_state_t Timer_GetState(void)
{
    return timer_state;
}

void Timer_SetTime(uint8_t n_secs)
{
    if (timer_state == TIMER_STATE_IDLE) {
        timer_remaining_time = n_secs;
        PutTimeOnDigits(timer_remaining_time, true);
    }
}

void Timer_Start(void)
{
    if (timer_state != TIMER_STATE_RUNNING) {
        timer_state = TIMER_STATE_RUNNING;
//        HAL_TIM_Base_Start_IT(htim);
        k_timer_start(&one_sec_timer, K_SECONDS(1), K_SECONDS(1));
    }
}

void Timer_Pause(void)
{
    if (timer_state == TIMER_STATE_RUNNING) {
//        HAL_TIM_Base_Stop_IT(htim);
        k_timer_stop(&one_sec_timer);
        timer_state = TIMER_STATE_PAUSED;
    }
}

void Timer_Clear(void)
{
    if (timer_state != TIMER_STATE_IDLE) {
  //      HAL_TIM_Base_Stop_IT(htim);
        k_timer_stop(&one_sec_timer);
        timer_state = TIMER_STATE_IDLE;
    }

    timer_remaining_time = 0;
    PutTimeOnDigits(timer_remaining_time, true);
}
