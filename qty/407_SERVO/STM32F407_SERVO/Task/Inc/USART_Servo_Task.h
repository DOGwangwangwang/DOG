#ifndef __USART_SERVO_TASK_H
#define __USART_SERVO_TASK_H

#include "usart.h"

//协议头
#define SERVO_HEAD1       0xFA
#define SERVO_HEAD2       0xAF

//ID
#define CMD_MOVE_TIME     0x01 // 指定时间运动
#define CMD_LED_CTRL      0x04 // LED灯开关
#define CMD_READ_ANGLE    0x02 // 角度回读/失电
#define CMD_CHANGE_ID     0xCD // 修改ID
#define CMD_SET_OFFSET    0xD2 // 设置角度校正
#define CMD_READ_OFFSET   0xD4 // 读角度校正

//结束码
#define SERVO_END         0xED

#define POS_OFFSET  120   // UBTech 惯例：位置 = 角度 + 120；若实测不对改成 0

//总线舵机结构体
typedef struct {
    UART_HandleTypeDef *huart;  // 绑定的串口句柄 (例如 &huart2)
    //osMutexId_t txMutex;        // 串口发送互斥锁，防止多任务冲突
} BusServo_Handle_t;

void Servo_Control_Task(void *argument);

#endif
