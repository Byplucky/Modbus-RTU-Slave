/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "semphr.h"
#include "OlED.h"
#include "SHT30.h"
#include "modbus.h"
#include "ADC.h"
#include "tim.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */
extern  modbusHandler_t ModbusH;
extern  uint16_t ModbusDATA[8];
extern  uint16_t coils[1];            // 线圈
extern  uint16_t discreteInputs[1];   // 离散输入
extern  uint16_t inputRegs[4];        // 输入寄存器
extern  uint16_t holdingRegs[4];      // 保持寄存器
		uint16_t ADvalue[2];
		StackType_t puxADCStack[128];
		StackType_t puxPWMStack[128];
 SemaphoreHandle_t i2cMutex;  
 SemaphoreHandle_t xKeySemaphore;
 SemaphoreHandle_t xADCSemaphore;
 SHT30_DataTypeDef g_sht30_data; 
 
 TaskHandle_t sht30TaskHandle; //sht30读取任务
 TaskHandle_t oledTaskHandle;  //OLED显示任务
 TaskHandle_t modbusSlaveTaskHandle; //modbus从站接收任务
 TaskHandle_t KeyTaskHandle;   //按键翻转LED
 StaticTask_t ADCTaskHandle;
 StaticTask_t PWMTaskHandle;
/* USER CODE END Variables */
/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */
void StartSHT30Task(void *argument);
void StartOLEDTask(void *argument);
void StartmodbusSlaveTask(void *argument);
void StartKeyTask(void *argument);
void StartADCTask(void *argument);
void StartPWMTask(void *argument);
/* USER CODE END FunctionPrototypes */

void StartDefaultTask(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
	i2cMutex = xSemaphoreCreateMutex();
	xKeySemaphore = xSemaphoreCreateBinary();
	xADCSemaphore = xSemaphoreCreateBinary();
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of defaultTask */
//  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  xTaskCreate(StartSHT30Task, "SHT30Task",256, NULL,2, &sht30TaskHandle);
  xTaskCreate(StartOLEDTask, "OLEDTask",256, NULL,2, &oledTaskHandle);
  xTaskCreate(StartKeyTask, "KeyTask",128, NULL,2, &KeyTaskHandle);
  xTaskCreateStatic(StartADCTask, "ADCTask",128,NULL,1,puxADCStack, &ADCTaskHandle);
  xTaskCreateStatic(StartPWMTask, "PWMTask",128,NULL,2,puxPWMStack, &PWMTaskHandle);
//  xTaskCreate(StartmodbusSlaveTask, "modbusSlaveTask",128, NULL,3, &modbusSlaveTaskHandle);
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_StartDefaultTask */
/**
  * @brief  Function implementing the defaultTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void *argument)
{
  /* USER CODE BEGIN StartDefaultTask */
  /* Infinite loop */
  for(;;)

  {

  }
  /* USER CODE END StartDefaultTask */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */
void StartSHT30Task(void *argument){
	
      for(;;)
      {
	      xSemaphoreTake(i2cMutex, portMAX_DELAY);

          SHT30_ReadData(&g_sht30_data);     // 独占总线读SHT30

          xSemaphoreGive(i2cMutex);          // 还锁

          vTaskDelay(pdMS_TO_TICKS(1000));   // 延时放锁外!每秒读一次

  }
}

void StartOLEDTask(void *argument){
		
	  xSemaphoreTake(i2cMutex, portMAX_DELAY);
	  OLED_Init();
      xSemaphoreGive(i2cMutex);

      for(;;)
      {
          // 从共享数据换算温湿度
          uint16_t st  = (g_sht30_data.Temp_MSB << 8) | g_sht30_data.Temp_LSB;
          uint16_t srh = (g_sht30_data.Humi_MSB << 8) | g_sht30_data.Humi_LSB;
          float temperature = -45.0f + 175.0f * st  / 65535.0f;
          float humidity    = 100.0f * srh / 65535.0f;
		  float voltage_sensor = ADvalue[0] / 4095.0f *3.3f;
		  float voltage_resistor = ADvalue[1] / 4095.0f *3.3f;		  
		  inputRegs[0] = (uint16_t)(temperature *100);
		  inputRegs[1] = (uint16_t)(humidity * 100);
		  inputRegs[2] = (uint16_t)(voltage_sensor *100);
		  inputRegs[3] = (uint16_t)(voltage_resistor * 100);
          xSemaphoreTake(i2cMutex, portMAX_DELAY);
          OLED_Printf(0,  0, OLED_6X8, "T:%.1f C ", temperature);
          OLED_Printf(0, 12, OLED_6X8, "H:%.1f %% ", humidity);
		  if(coils[0]&0x0001){
		  OLED_Printf(0, 24, OLED_6X8, "LED:OFF ");
		  }
		  else
		  {
		   OLED_Printf(0, 24, OLED_6X8, "LED:ON ");
		  }
		  OLED_Printf(0, 36, OLED_6X8, "v_Resistor:%.1f",voltage_resistor);
		  OLED_Printf(0, 48, OLED_6X8, "v_Sensor:%.1f",voltage_sensor);
		  OLED_Printf(64, 0, OLED_6X8, "Duty:%.1f %%", (float)holdingRegs[0]/200.0f *100);
          OLED_Update();
          xSemaphoreGive(i2cMutex);

          vTaskDelay(pdMS_TO_TICKS(500));
      }

}

void StartKeyTask(void *argument){
	
	for(;;){
	if (xSemaphoreTake(xKeySemaphore, 100) == pdTRUE)
          {
              vTaskDelay(pdMS_TO_TICKS(20));          // 消抖延时
              if (HAL_GPIO_ReadPin(KEY_GPIO_Port, KEY_Pin) == GPIO_PIN_RESET) // 确认仍按下
              {
                  /* 翻转线圈第 0 位 */
				  HAL_GPIO_TogglePin(LED_GPIO_Port, LED_Pin);
                  coils[0] ^= 0x0001;
              }
			  
          }
	 HAL_GPIO_WritePin(LED_GPIO_Port, LED_Pin,
                            (coils[0] & 0x0001) ? GPIO_PIN_SET : GPIO_PIN_RESET);
	
	}

}
void StartPWMTask(void *argument){
	HAL_TIM_PWM_Start(&htim3,TIM_CHANNEL_1);
	
	for(;;){
	
		uint16_t duty = holdingRegs[0];
		if(duty > 200) 
		 duty = 200;          // 限幅,防止越界
		__HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, duty);
		vTaskDelay(pdMS_TO_TICKS(100));
	}

}

void StartADCTask(void *argument){
	HAL_ADCEx_Calibration_Start(&hadc1);
	
	for(;;){
		
		HAL_ADC_Start_DMA(&hadc1,(uint32_t *)ADvalue,2);   
		xSemaphoreTake(xADCSemaphore, 200);
		vTaskDelay(pdMS_TO_TICKS(1000));
}
}
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef* hadc){
	if(hadc->Instance == ADC1){	
	 BaseType_t xHigherPriorityTaskWoken = pdFALSE;
     xSemaphoreGiveFromISR(xADCSemaphore, &xHigherPriorityTaskWoken);
     portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
	}
}
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
	if(GPIO_Pin == KEY_Pin){	
	 BaseType_t xHigherPriorityTaskWoken = pdFALSE;
     xSemaphoreGiveFromISR(xKeySemaphore, &xHigherPriorityTaskWoken);
     portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
	}

}
/* USER CODE END Application */

