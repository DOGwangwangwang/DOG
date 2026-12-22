#include "LED_Task.h"
#include "main.h"
#include "gpio.h"
#include "tim.h"
#include "usart.h"
#include "FreeRTOS.h"
#include "task.h"
#include "cmsis_os.h"

void LED_Task(void *argument)
{

    while(1)
    {
	  HAL_GPIO_TogglePin(GPIOC,LED1_Pin);
	  osDelay(200);
	  
	  HAL_GPIO_TogglePin(GPIOC,LED2_Pin);
	  osDelay(200);
    }
}

