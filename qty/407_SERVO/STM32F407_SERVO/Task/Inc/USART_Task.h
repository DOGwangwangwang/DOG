#ifndef __USART_TASK_H
#define __USART_TASK_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

/* ================= 用户可调参数 ================= */
#define USART6_RX_BUF_SIZE     256
#define USART6_TX_BUF_SIZE     256

#define USART6_RX_TASK_STACK   512
#define USART6_TX_TASK_STACK   512
#define USART6_RX_TASK_PRIO    3
#define USART6_TX_TASK_PRIO    2

/* ================= 外部句柄 ================= */
extern UART_HandleTypeDef huart6;
extern uint8_t usart6_rx_dma_buf[USART6_RX_BUF_SIZE];
extern volatile uint8_t g_servo_cmd;        /* 最近一次收到的命令字节 */
extern SemaphoreHandle_t g_servo_cmd_sem;   /* 新命令到达信号量 */


/* ================= 公共接口 ================= */
/* 在 main() 中 vTaskStartScheduler() 之前调用一次 */
void Usart6_StartTasks(void);

/* 任务入口（一般无需在外部调用） */
void Usart6_RxTask(void *argument);
void Usart6_TxTask(void *argument);

#ifdef __cplusplus
}
#endif

#endif /* __USART_TASK_H */
