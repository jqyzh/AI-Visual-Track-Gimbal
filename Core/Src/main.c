/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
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
#include "main.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#define level 1
#define Vertical 2
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */
uint8_t state = 0;       // 状�?�机位置
uint8_t rx_data[7];      // 存储整包数据
int16_t x_angle;           //x角度
int16_t y_angle;          //y角度
uint8_t temp_data;       //�?次接收的数据变量
// 定义两个舵机的当前角度（�?机默认停在正中间 135度）
float current_x_angle = 135.0f; 
float current_y_angle = 135.0f;

// 定义 PID 的比例系�? Kp (这是你需要调的灵魂参�?)
// 如果云台追得太慢，把 0.05f 改大 (比如 0.1f)
// 如果云台来回疯狂抖动 (震荡)，把 0.05f 改小 (比如 0.02f)
float Kp_X = 0.05f; 
float Kp_Y = 0.05f; 

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
int CCR (int angle)         //把角度转CCR
{   if(angle<=270&&angle>=0)
	{
	return 500 + (angle / 270.0) * 2000;
	}
	else{
	return 1500;
	}
}

void spin (int angle,uint8_t position)      //控制哪个舵机转多少度
{	int ccr=CCR(angle);
	if (position==Vertical)
		{__HAL_TIM_SET_COMPARE(&htim3,TIM_CHANNEL_1,ccr);    //竖直是T3通道1�?>PA6
	}

	else {
		__HAL_TIM_SET_COMPARE(&htim3,TIM_CHANNEL_2,ccr);     //水平是T3通道2->PA7
	}
}

/*数据包格式：0xAA(帧头) 0xXX(X角度高位) 0xXX(X角度低位) 0xXX(y角度高位) 0xXX(y角度低位) 0xyy(校验�?)*/

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) { //串口的回�?
	
    static uint8_t count = 0;
	
	
	if (huart->Instance == USART1) { // 判断是否是串口一
		switch(state){
			case 0:         //找帧�?
				if(temp_data==0xAA){
					rx_data[0]=temp_data;
					state=1;
					count=1;     //迎接后面的数据，校验位和帧尾
				}
				else{
					state=0;
				}
		break;
		
			case 1:         //接收数据和校�?
				rx_data[count++]=temp_data;
				if(count>=6){
					uint8_t i;
					uint8_t sum = 0;
					for(i=0;i<5;i++){
						sum+=rx_data[i];
					}
					if(sum==rx_data[5]){          //校验成功
						x_angle=(rx_data[1]<<8|rx_data[2]);
						spin(x_angle,level);        //水平转动
						y_angle=(rx_data[3]<<8|rx_data[4]);
						spin(y_angle,Vertical);     //竖直转动
						state=0;
						count=0;
						HAL_GPIO_WritePin(GPIOC,GPIO_PIN_13,GPIO_PIN_SET);  //收到就灯�?
					}
				}
		}
	} 

	HAL_UART_Receive_IT(&huart1,&temp_data,1);
}

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_TIM3_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */
HAL_TIM_PWM_Start(&htim3,TIM_CHANNEL_1);
HAL_TIM_PWM_Start(&htim3,TIM_CHANNEL_2);

HAL_UART_Receive_IT(&huart1,&temp_data,1);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */

	
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
