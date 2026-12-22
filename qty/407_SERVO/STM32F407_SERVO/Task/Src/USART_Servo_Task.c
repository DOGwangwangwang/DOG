#include "USART_Servo_Task.h"
#include "main.h"
#include "gpio.h"
#include "tim.h"
#include "usart.h"
#include "FreeRTOS.h"
#include "task.h"
#include "cmsis_os.h"

//计算校验和：ID + 指令 + 参数1H + 参数1L + 参数2H + 参数2L，累加取低8位
static uint8_t BusServo_CalcChecksum(uint8_t id, uint8_t cmd, uint8_t p1h, uint8_t p1l, uint8_t p2h, uint8_t p2l)
{
    uint16_t sum = id + cmd + p1h + p1l + p2h + p2l;
    return (uint8_t)(sum & 0xFF);
}

//发包函数
static void BusServo_SendPacket(BusServo_Handle_t *servo, uint8_t id, uint8_t cmd, uint8_t p1h, uint8_t p1l, uint8_t p2h, uint8_t p2l)
{
    uint8_t tx_buf[10];
    
    tx_buf[0] = SERVO_HEAD1;
    tx_buf[1] = SERVO_HEAD2;
    tx_buf[2] = id;
    tx_buf[3] = cmd;
    tx_buf[4] = p1h;   // 参数1高字节
    tx_buf[5] = p1l; // 参数1低字节
    tx_buf[6] = p2h;   // 参数2高字节
    tx_buf[7] = p2l; // 参数2低字节
    tx_buf[8] = BusServo_CalcChecksum(id, cmd, p1h, p1l, p2h, p2l);
    tx_buf[9] = SERVO_END;

    HAL_UART_Transmit(servo->huart, tx_buf, 10, 100);
}

//初始化舵机句柄
void BusServo_Init(BusServo_Handle_t *servo, UART_HandleTypeDef *huart)
{
    servo->huart = huart;
}

/**
 * @brief 1. 指定时间运动指令
 * @param position 目标位置 (根据协议，如果单位是度，0~270，视具体舵机而定)
 * @param time_ms 运动时间 (单位：20ms。例如填50，代表1秒)
 */
void BusServo_MoveTime(BusServo_Handle_t *servo, uint8_t id, int16_t angle_deg, uint16_t time_20ms)
{
    int16_t pos = angle_deg + POS_OFFSET;
    if (pos < 0)   pos = 0;
    if (pos > 240) pos = 240;          // 1 字节，别超 255
    if (time_20ms < 1)   time_20ms = 1;
    if (time_20ms > 255) time_20ms = 255;

    BusServo_SendPacket(servo, id, CMD_MOVE_TIME,
                   (uint8_t)pos, (uint8_t)time_20ms, 0x00, 0x01);
}

/**
 * @brief 2. LED控制指令
 */
void BusServo_SetLED(BusServo_Handle_t *servo, uint8_t id, uint8_t on_off)
{
    BusServo_SendPacket(servo, id, CMD_LED_CTRL, on_off, 0x00, 0x00, 0x00);
}

/**
 * @brief 3. 角度回读指令 (同时具有失电功能)
 */
void BusServo_DisableTorque(BusServo_Handle_t *servo, uint8_t id)
{
    BusServo_SendPacket(servo, id, CMD_READ_ANGLE, 0x00, 0x00, 0x00, 0x00);
}
extern UART_HandleTypeDef huart1;

BusServo_Handle_t Bus_Servo_1; // 舵机控制句柄

/**
 * @brief 舵机控制任务
 */
void Servo_Control_Task(void *argument)
{
    // 初始化舵机
    BusServo_Init(&Bus_Servo_1, &huart1);
	
    while(1)
    {
//        BusServo_SetLED(&Bus_Servo_1, 1, 0);
//		osDelay(1000);
//		
//		BusServo_SetLED(&Bus_Servo_1, 1, 1);
//		osDelay(1000);
        		
      
        BusServo_MoveTime(&Bus_Servo_1, 2, 0, 20);        

        osDelay(1000);      
       
        BusServo_MoveTime(&Bus_Servo_1, 2, 90, 20);
        
        osDelay(1000);	    
		
		BusServo_MoveTime(&Bus_Servo_1, 2, -90, 20);
        
        osDelay(1000);	   
    }
}
