#include "PWM_Task.h"
#include "main.h"
#include "gpio.h"
#include "tim.h"
#include "usart.h"
#include "FreeRTOS.h"
#include "task.h"
#include "cmsis_os.h"
#include "USART_Task.h"
#include "semphr.h"

#define SERVO_MAX_ANGLE     270.0f
#define SERVO_MIN_PULSE     500    // 0度对应的高电平时间 500us
#define SERVO_MAX_PULSE     2500   // 180度对应的高电平时间 2500us

void Servo_SetAngle(float angle);

void PWM_Task(void *argument)
{
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);

    while(1)
    {
        if (xSemaphoreTake(g_servo_cmd_sem, portMAX_DELAY) == pdTRUE) {

            float angle;

            switch (g_servo_cmd) {
                case 0:  angle = 0.0f;   break;
                case 8:  angle = 90.0f;  break;
                case 9:  angle = 180.0f; break;
                default: continue;   /* 无效命令，忽略，继续等下一个 */
            }

            Servo_SetAngle(angle);
        }
    }
}

void Servo_SetAngle(float angle)
{
    // 1. 限制角度范围，防止越界打坏舵机
    if (angle > SERVO_MAX_ANGLE) angle = SERVO_MAX_ANGLE;
    if (angle < 0.0f) angle = 0.0f;
    
    // 2. 将角度(0~180)映射到脉宽(500~2500)
    // 公式: 脉宽 = 最小脉宽 + (角度 / 180) * (最大脉宽 - 最小脉宽)
    uint32_t pulse_width = SERVO_MIN_PULSE + (uint32_t)((angle / SERVO_MAX_ANGLE) * (SERVO_MAX_PULSE - SERVO_MIN_PULSE));
    
    // 3. 因为是1us计数一次，所以直接将 pulse_width 写入 CCR 即可
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, pulse_width);
}
