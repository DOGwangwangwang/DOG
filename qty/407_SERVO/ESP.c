#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/uart.h"

// 与STM32通信的UART配置
#define STM32_UART_NUM      UART_NUM_2    // 使用UART2
#define STM32_UART_BAUD     115200       // 波特率和STM32一致
#define STM32_UART_TX_PIN   17           // TX引脚：GPIO17
#define STM32_UART_RX_PIN   18           // RX引脚：GPIO18
#define UART_BUF_SIZE       1024

void app_main(void)
{
    // 1. 配置UART参数：8位数据、无校验、1停止位
    uart_config_t uart_config = {
        .baud_rate = STM32_UART_BAUD,
        .data_bits = UART_DATA_8_BITS,
        .parity    = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_APB,
    };

    // 2. 安装UART驱动、配置引脚
    uart_driver_install(STM32_UART_NUM, UART_BUF_SIZE * 2, UART_BUF_SIZE * 2, 0, NULL, 0);
    uart_param_config(STM32_UART_NUM, &uart_config);
    uart_set_pin(STM32_UART_NUM, 
                 STM32_UART_TX_PIN, 
                 STM32_UART_RX_PIN, 
                 UART_PIN_NO_CHANGE, 
                 UART_PIN_NO_CHANGE);

    printf("ESP32 start\n");

    // 3. 循环发送指令（对应你原来的loop逻辑）
    while (1) {
        // 发0度指令
        uart_write_bytes(STM32_UART_NUM, "0", 1);
        printf("sent 0\n");
        vTaskDelay(pdMS_TO_TICKS(2000));

        // 发90度指令
        uart_write_bytes(STM32_UART_NUM, "9", 1);
        printf("sent 90\n");
        vTaskDelay(pdMS_TO_TICKS(2000));

        // 发180度指令
        uart_write_bytes(STM32_UART_NUM, "8", 1);
        printf("sent 180\n");
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}
