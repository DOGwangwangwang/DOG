#include "USART_Task.h"
#include "main.h"
#include "gpio.h"
#include "tim.h"
#include "usart.h"
#include "FreeRTOS.h"
#include "task.h"
#include "cmsis_os.h"
#include <string.h>

/* ================= 私有变量（只在本 .c 内可见） ================= */
uint8_t usart6_rx_dma_buf[USART6_RX_BUF_SIZE];
uint8_t usart6_tx_buf[USART6_TX_BUF_SIZE];

static SemaphoreHandle_t usart6_rx_sem = NULL;
static SemaphoreHandle_t usart6_tx_sem = NULL;

static volatile uint16_t usart6_rx_len = 0;
static volatile uint8_t  usart6_rx_err = 0;

volatile uint8_t g_servo_cmd = 0;
SemaphoreHandle_t g_servo_cmd_sem = NULL;

/* ================= 启动任务（创建信号量 + 任务） ================= */
void Usart6_StartTasks(void)
{
    static uint8_t started = 0;
    if (started) return;
    started = 1;

    if (usart6_rx_sem == NULL) {
        usart6_rx_sem = xSemaphoreCreateBinary();
    }
    if (usart6_tx_sem == NULL) {
        usart6_tx_sem = xSemaphoreCreateBinary();
        xSemaphoreGive(usart6_tx_sem);   /* 发送通道初始为空闲 */
    }
    if (g_servo_cmd_sem == NULL) g_servo_cmd_sem = xSemaphoreCreateBinary();

    xTaskCreate(Usart6_RxTask, "USART6_RX",
                USART6_RX_TASK_STACK, NULL,
                USART6_RX_TASK_PRIO, NULL);

    xTaskCreate(Usart6_TxTask, "USART6_TX",
                USART6_TX_TASK_STACK, NULL,
                USART6_TX_TASK_PRIO, NULL);
}

/* ================= 接收任务（回环测试） ================= */
void Usart6_RxTask(void *argument)
{
    (void)argument;

    /* 首次启动 DMA 空闲接收 */
    HAL_UARTEx_ReceiveToIdle_DMA(&huart6, usart6_rx_dma_buf, USART6_RX_BUF_SIZE);

    for (;;) {
        if (xSemaphoreTake(usart6_rx_sem, portMAX_DELAY) == pdTRUE) {

            if (usart6_rx_err) {
                usart6_rx_err = 0;
                /* 出错后直接重启接收即可 */
                __HAL_UART_CLEAR_OREFLAG(&huart6);
            }
            else if (usart6_rx_len > 0 && usart6_rx_len <= USART6_RX_BUF_SIZE) {
                uint16_t len = usart6_rx_len;
                
            g_servo_cmd = (uint8_t)(usart6_rx_dma_buf[0] - '0');
            xSemaphoreGive(g_servo_cmd_sem);   /* 唤醒 PWM 任务 */

                /* === 回环测试：把收到的数据原样回发给 ESP32 === */
                /* 若不需要回发，注释下面三行即可 */
//                xSemaphoreTake(usart6_tx_sem, portMAX_DELAY);
//                memcpy(usart6_tx_buf, usart6_rx_dma_buf, len);
//                HAL_UART_Transmit_DMA(&huart6, usart6_tx_buf, len);
            }

            /* 处理完成后再重启接收，避免 DMA 覆盖正在读取的数据 */
            HAL_UARTEx_ReceiveToIdle_DMA(&huart6, usart6_rx_dma_buf, USART6_RX_BUF_SIZE);
        }
    }
}

/* ================= 主动发送任务（可选） ================= */
void Usart6_TxTask(void *argument)
{
    (void)argument;

    const char *msg = "Hello ESP32 from USART6 DMA\r\n";
    const uint16_t len = (uint16_t)strlen(msg);

    for (;;) {
        /* 非阻塞方式占用发送通道，上一次未完成则跳过本次 */
        if (xSemaphoreTake(usart6_tx_sem, 0) == pdTRUE) {
            memcpy(usart6_tx_buf, msg, len);
            HAL_UART_Transmit_DMA(&huart6, usart6_tx_buf, len);
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

/* ================= HAL 回调（全局唯一） ================= */
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
    if (huart->Instance == USART6) {
        usart6_rx_len = Size;
        BaseType_t woken = pdFALSE;
        xSemaphoreGiveFromISR(usart6_rx_sem, &woken);
        portYIELD_FROM_ISR(woken);
    }
}

void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART6) {
        BaseType_t woken = pdFALSE;
        xSemaphoreGiveFromISR(usart6_tx_sem, &woken);
        portYIELD_FROM_ISR(woken);
    }
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART6) {
        usart6_rx_err = 1;
        BaseType_t woken = pdFALSE;
        xSemaphoreGiveFromISR(usart6_rx_sem, &woken);
        portYIELD_FROM_ISR(woken);
    }
}
