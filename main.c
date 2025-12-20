/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2024 STMicroelectronics.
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
#include "adc.h"
#include "i2c.h"
#include "spi.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"
#include "HTU21D.h"
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "smg_bsp.h"
#include "oled.h"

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

/* USER CODE BEGIN PV */
/* PWM波生成和检测相关变量 */
uint16_t Captured_Value[3] = {0};
uint16_t Diff_Capture[2] = {0};
uint8_t Capture_Flag = 0;
uint8_t Style = 0;  // PWM样式号
uint16_t High_Time, Period;
uint16_t usCapt[2];              /* 存放TIM3复位模式下的捕获值 */

/* 温湿度报警系统相关变量 */
uint8_t cur_pos = 1;  // 光标位置
uint8_t alarm_flag = 0;  // 报警标志,0-正常,1-报警
float temp_threshold = 30.0f;  // 温度阈值
float humi_threshold = 80.0f;  // 湿度阈值
uint8_t setting_mode = 0;  // 0-正常显示,1-设置温度阈值,2-设置湿度阈值
uint8_t display_mode = 0;  // 0-温湿度显示,1-PWM显示模式

uint8_t Hour = 0;
uint8_t Min = 0;
uint8_t Sec = 0;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
void OLED_Display_Task(void);  
void SMG_Display_Task(void);
void Key_Task(void);
void Data_Task(void);
void Logic_Task(void);
void Alarm_Task(void); 
void PWM_Output_Update(void);  // PWM输出更新函数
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
  uint8_t Hours = 12;
  uint8_t Minutes = 31;
  uint8_t Seconds = 23;
  char buff[20];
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
  MX_ADC1_Init();
  MX_I2C1_Init();
  MX_I2C2_Init();
  MX_SPI1_Init();
  MX_TIM1_Init();
  MX_TIM2_Init();
  MX_TIM3_Init();
  MX_USART1_UART_Init();
  
  /* USER CODE BEGIN 2 */
  /* OLED初始化 */
  OLED_Init();
  OLED_CLS();
  OLED_Display_Chinese(64, 0, 16, 16, "温湿度报警系统", 1); // 居中显示
  OLED_Display_Image(0,2,128,48,(char*)Xiaoxun_128x48,NO_ALGIN);
  HAL_Delay(4000);
  OLED_CLS();
  
  OLED_Display_Image(0,0,11,7,(char*)Signal_11x7,NO_ALGIN);//显示信号格
  OLED_Display_Image(14,0,9,9,(char*)Bluetooth_9x9,NO_ALGIN);//显示蓝牙
  OLED_Display_String(64,0,8,16,"2024-11-12",NORMAL,CEN_ALIGN);//显示时间
  snprintf(buff,sizeof(buff),"%02d:%02d:%02d",Hours,Minutes,Seconds);
  OLED_Display_String(64,2,16,32,buff,REVERSE,CEN_ALIGN);//显示时间
  OLED_Display_Image(112,0,16,8,(char*)Bat_16x8,NO_ALGIN);//显示电量
  OLED_Display_Image(0,6,16,16,(char*)Menu_16x16,NO_ALGIN);//显示菜单
  OLED_Display_Image(112,6,16,16,(char*)Lock_16x16,NO_ALGIN);//显示锁屏
  OLED_Display_Chinese(64, 6, 16, 16, "星期一", 1); // 居中显示
  HAL_Delay(4000);
  OLED_CLS();
  
  /* PWM初始化 */
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_3);  /* 启动TIM2_CH3的PWM输出 */
  HAL_TIM_IC_Start(&htim3, TIM_CHANNEL_1);  /* 启动TIM3_CH1 IC */
  HAL_TIM_IC_Start(&htim3, TIM_CHANNEL_2);  /* 启动TIM3_CH2 IC */
  PWM_Output_Update();                      /* 按初始化设定更新一次PWM输出 */
  
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    OLED_Display_Task();  
    SMG_Display_Task();
    Key_Task();
    Data_Task();
    Logic_Task();
    Alarm_Task(); 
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
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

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
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC;
  PeriphClkInit.AdcClockSelection = RCC_ADCPCLK2_DIV6;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/*********************************************************************
*                         PWM捕获回调函数
**********************************************************************
* 函 数 名    : void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim) 
* 函数功能    : TM3_CH1的输入捕获中断回调，在这里完成对PWM波形的边沿捕获，并计算出PWM波形的脉宽和占空比
* 输   入    : void
* 输    出    : void
*/
void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim) 
{
    if (htim->Instance == TIM3 && htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1) 
  {
    switch (Capture_Flag)
        {
          case 0://第一次捕获 上升沿，记录波形初值在Captured_Value[0]
        Captured_Value[0] = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1);
        //下次捕获正脉冲的下降沿
        __HAL_TIM_SET_CAPTUREPOLARITY(htim, TIM_CHANNEL_1, TIM_ICPOLARITY_FALLING);
        Capture_Flag = 1;
            break;
          case 1://第二次捕获 正脉冲的下降沿，记录正脉宽值在Captured_Value[1]
         Captured_Value[1] = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1);
        //下次捕获下一个周期PWM波的上升沿
        __HAL_TIM_SET_CAPTUREPOLARITY(htim, TIM_CHANNEL_1, TIM_ICPOLARITY_RISING);
        Capture_Flag = 2;
            break;
      case 2://第三次捕获 下一个周期PWM波的上升沿，记录PWM周期结束值在Captured_Value[2]
        Captured_Value[2] = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1);
        //计算正脉宽和周期的计数值差
        Diff_Capture[0]  = Captured_Value[1] - Captured_Value[0];
        Diff_Capture[1]  = Captured_Value[2] - Captured_Value[0];
        //计数值的时基是1us，脉宽High_Time这里转换为0.1ms单位四舍五入
        High_Time = (Diff_Capture[0]+50)/100;
        //计数值的时基是1us，周期Period这里转换为1ms单位四舍五入
        Period = (Diff_Capture[1]+500)/1000;
        //此次上升沿检测作为下个周期的第一次捕获
        Captured_Value[0] = Captured_Value[2];
        __HAL_TIM_SET_CAPTUREPOLARITY(htim, TIM_CHANNEL_1, TIM_ICPOLARITY_FALLING);
        Capture_Flag = 1;
            break;
          default:
            break;
        }
    }
}

/**********************************************************************
* 函 数 名    : void PWM_Output_Update(void)
* 函数功能    : TIM2的 PWM波的脉宽参数更新
* 输   入    : void
* 输    出    : void
*/
void PWM_Output_Update(void)
{
  switch (Style)
    {
      case 0://脉宽0.5ms，舵机0度
      __HAL_TIM_SET_AUTORELOAD(&htim2, 20000);
      __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_3, 500);
        break;
    case 1://脉宽1ms，舵机45度
      __HAL_TIM_SET_AUTORELOAD(&htim2, 20000);
      __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_3, 1000);
        break;
    case 2://脉宽1.5ms，舵机90度
      __HAL_TIM_SET_AUTORELOAD(&htim2, 20000);
      __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_3, 1500);
        break;
    case 3://脉宽2ms，舵机135度
      __HAL_TIM_SET_AUTORELOAD(&htim2, 20000);
      __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_3, 2000);
        break;
    case 4://脉宽2.5ms，舵机180度
      __HAL_TIM_SET_AUTORELOAD(&htim2, 20000);
      __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_3, 2500);
        break;
    case 5://脉宽0.5ms，周期22ms
      __HAL_TIM_SET_AUTORELOAD(&htim2, 22000);
      __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_3, 500);
        break;
    case 6://脉宽1ms，周期24ms
      __HAL_TIM_SET_AUTORELOAD(&htim2, 24000);
      __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_3, 1000);
        break;
    case 7://脉宽1.5ms，周期26ms
      __HAL_TIM_SET_AUTORELOAD(&htim2, 26000);
      __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_3, 1500);
        break;
    case 8://脉宽2ms，周期28ms
      __HAL_TIM_SET_AUTORELOAD(&htim2, 28000);
      __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_3, 2000);
        break;
    case 9://脉宽2.5ms，周期30ms
      __HAL_TIM_SET_AUTORELOAD(&htim2, 30000);
      __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_3, 2500);
        break;
      default:
        break;
    }
}

/**********************************************************************
* 函 数 名    : KeyEvent_TypeDef KeyScan(void)
* 函数功能    : 检测独立按键是否按下，按下则返回对应键值。每2ms执行一次。
* 输   入    : void
* 输    出    : KEY_UNPRESS：未有按键按下
        KEY0_PRESS:K0按下
        KEY1_PRESS:K1按下
        KEY2_PRESS:K2按下
        KEY3_PRESS:Kup按下
*/
KeyStateTypeDef KeyScan(void)
{
    //lock用作按键锁，0为打开，1为关闭；第一次进入函数时被定义在静态存储区，
    //不随函数执行完成释放
    static uint8_t key0_value = 0xFF;
    static uint8_t key1_value = 0xFF;
    static uint8_t key2_value = 0xFF;
    static uint8_t keyup_value = 0x00;
    static uint8_t lock = 0;
    
    //2ms读取一次,读取前左移，将新读取的状态放在最低位，0为按下，1为抬起
    //连续8次都读取到按键按下，keyx_value值变为0x00时才触发按下事件
    key0_value <<= 1;
    key0_value |= KEY0;
    key1_value <<= 1;
    key1_value |= KEY1;
    key2_value <<= 1;    
    key2_value |= KEY2;
    keyup_value <<= 1;
    keyup_value |= WK_UP;
    
    if((!key0_value||!key1_value||!key2_value||(keyup_value==0xff))&&lock==0)    //如果任意一个按键触发且按键未上锁
    {
        lock = 1;                //上锁，并返回相应键值
        if(!key0_value)
            return KEY0_PRESS;
        else if(!key1_value)
            return KEY1_PRESS;
        else if(!key2_value)
            return KEY2_PRESS;
        else if(keyup_value==0xff)
            return WKUP_PRESS;
    }
    else if(key0_value && key1_value && key2_value && (keyup_value!=0xff) && (lock))            //如果已上锁且所有按键都不触发（触发按键已抬起）
    {
        lock = 0;                                                    
    }
    else{  }
    return NONE_PRESS;  
}

/**********************************************************************
* 函 数 名    : void OLED_Display_Task(void)
* 函数功能    : OLED显示任务
* 输   入    : void
* 输    出    : void
*/
void OLED_Display_Task(void)
{
    char buf[30];
    static uint32_t OLED_Display_Tick;
    
    if((uwTick - OLED_Display_Tick) > 200)
    {    
        OLED_Display_Tick = uwTick;        

        // 显示温湿度
        if(display_mode == 0) {
            snprintf(buf, sizeof(buf), "Temp = %2.2fC", read_temperature());
            OLED_Display_String(0, 0, 8, 16, buf, NORMAL, NO_ALGIN);
            
            snprintf(buf, sizeof(buf), "Humi = %2.2f%%", read_humidity());
            OLED_Display_String(0, 2, 8, 16, buf, NORMAL, NO_ALGIN);
        }
        else {
            // 显示PWM信息
            snprintf(buf, sizeof(buf), "PWM Mode: %d", Style);
            OLED_Display_String(0, 0, 8, 16, buf, NORMAL, NO_ALGIN);
            
            snprintf(buf, sizeof(buf), "High: %1.1fms", High_Time/10.0);
            OLED_Display_String(0, 2, 8, 16, buf, NORMAL, NO_ALGIN);
            
            snprintf(buf, sizeof(buf), "Period: %2ums", Period);
            OLED_Display_String(0, 4, 8, 16, buf, NORMAL, NO_ALGIN);
        }
        
        // 阈值设置显示
        if(setting_mode == 1)
        {
            snprintf(buf, sizeof(buf), "Set Temp: %2.1fC", temp_threshold);
            OLED_Display_String(0, 6, 8, 16, buf, REVERSE, NO_ALGIN);
        }
        else if(setting_mode == 2)
        {
            snprintf(buf, sizeof(buf), "Set Humi: %2.1f%%", humi_threshold);
            OLED_Display_String(0, 6, 8, 16, buf, REVERSE, NO_ALGIN);
        }
        else
        {
            snprintf(buf, sizeof(buf), "T:%2.1fC H:%2.1f%%", temp_threshold, humi_threshold);
            OLED_Display_String(0, 6, 8, 16, buf, NORMAL, NO_ALGIN);
        }
        
        // 报警显示
        if(alarm_flag)
        {
            OLED_Display_String(100, 0, 8, 16, "ALARM", REVERSE, NO_ALGIN);
        }
    }
}

/**********************************************************************
* 函 数 名    : void SMG_Display_Task(void)
* 函数功能    : 数码管显示任务
* 输   入    : void
* 输    出    : void
*/
void SMG_Display_Task(void)
{
    static uint32_t Display_Tick;
    
    if((uwTick - Display_Tick) > 500)
    {  
        Display_Tick = uwTick;
        
        if(alarm_flag)
        {
            // 报警显示"ALARM"
            sprintf(Dsp_Bit, "  ALARM  ");
        }
        else if(setting_mode == 1)
        {
            // 显示温度阈值设置
            sprintf(Dsp_Bit, "T:%2.1fC", temp_threshold);
        }
        else if(setting_mode == 2)
        {
            // 显示湿度阈值设置
            sprintf(Dsp_Bit, "H:%2.1f%%", humi_threshold);
        }
        else if(display_mode == 0)
        {
            // 显示温度读数
            sprintf(Dsp_Bit, "TEMP:%2.1f", read_temperature());
        }
        else
        {
            // 显示PWM信息
            TIM3_GetCapture(usCapt);
            //usCapt[1]对应高电平时长，计数值的时基是1us，脉宽High_Time这里转换为0.1ms单位四舍五入
            High_Time = (usCapt[1]+50)/100;
            //usCapt[0]对应周期时长，计数值的时基是1us，周期Period这里转换为1ms单位四舍五入
            Period = (usCapt[0]+500)/1000;    
            sprintf(Dsp_Bit, "F%1uH%1.1fP%2u", Style, High_Time/10.0, Period);
        }
    }
    Seg_Tran();
}

/**********************************************************************
* 函 数 名    : void Key_Task(void)
* 函数功能    : 根据检测的键值进行按键响应
* 输   入    : void
* 输    出    : void
*/
void Key_Task(void)
{
    static uint8_t State = 0;
    static uint32_t Key_Tick;
    
    if((uwTick - Key_Tick) > 2)
    {  
        switch (KeyScan())
        {
            case KEY0_PRESS:  // 加
                if(setting_mode == 1)
                {
                    temp_threshold += 0.5f;  // 温度阈值加
                    if(temp_threshold > 50.0f) temp_threshold = 50.0f;
                }
                else if(setting_mode == 2)
                {
                    humi_threshold += 1.0f;  // 湿度阈值加
                    if(humi_threshold > 100.0f) humi_threshold = 100.0f;
                }
                else if(display_mode == 1)
                {
                    // PWM模式下，切换PWM输出样式+1
                    Style = (Style == 9) ? 0 : Style + 1;
                    PWM_Output_Update();
                }
                else
                {
                    // 光标移动，向上
                    cur_pos == 1 ? cur_pos = 4 : cur_pos--;
                }
                break;
                
            case KEY1_PRESS:  // 减
                if(setting_mode == 1)
                {
                    temp_threshold -= 0.5f;  // 温度阈值减
                    if(temp_threshold < 0.0f) temp_threshold = 0.0f;
                }
                else if(setting_mode == 2)
                {
                    humi_threshold -= 1.0f;  // 湿度阈值减
                    if(humi_threshold < 0.0f) humi_threshold = 0.0f;
                }
                else if(display_mode == 1)
                {
                    // PWM模式下，切换PWM输出样式-1
                    Style = (Style == 0) ? 9 : Style - 1;
                    PWM_Output_Update();
                }
                else
                {
                    // 光标移动，向下
                    cur_pos == 4 ? cur_pos = 1 : cur_pos++;
                }
                break;
                
            case KEY2_PRESS:  // 确定/返回
                if(setting_mode == 0)
                {
                    // 正常显示模式
                    switch(cur_pos)
                    {
                        case 1:
                            setting_mode = 1;  // 设置温度
                            break;
                        case 2:
                            setting_mode = 2;  // 设置湿度
                            break;
                        case 3:
                            // 显示模式切换
                            display_mode = !display_mode;
                            OLED_CLS();
                            break;
                        case 4:
                            // 返回
                            setting_mode = 0;
                            break;
                        default:
                            break;
                    }
                }
                else
                {
                    // 设置模式
                    setting_mode = 0;
                }
                OLED_CLS();
                break;
                
            case WKUP_PRESS:  // 开关屏幕
                State = !State;
                if(!State)
                    OLED_ON();
                else
                    OLED_OFF();
                break;
                
            default:
                break;
        }
    }    
}

/**********************************************************************
* 函 数 名    : void Data_Task(void)
* 函数功能    : 数据采集任务
* 输   入    : void
* 输    出    : void
*/
void Data_Task(void)
{
  static uint32_t Data_Tick;
  
  if((uwTick - Data_Tick) > 1000)
  {  
    Data_Tick = uwTick;
    // 可以在这里添加其他数据采集任务
  }
}

/**********************************************************************
* 函 数 名    : void Logic_Task(void)
* 函数功能    : 逻辑判断任务
* 输   入    : void
* 输    出    : void
*/
void Logic_Task(void)
{
    static uint32_t Logic_Tick;
    
    if((uwTick - Logic_Tick) > 1000)
    {  
        Logic_Tick = uwTick;
        
        // 读取温湿度
        float temperature = read_temperature();
        float humidity = read_humidity();
        
        // 判断是否超过阈值
        if(temperature > temp_threshold || humidity > humi_threshold)
        {
            alarm_flag = 1;  // 报警
        }
        else
        {
            alarm_flag = 0;  // 正常
        }
    }
}

/**********************************************************************
* 函 数 名    : void Alarm_Task(void)
* 函数功能    : 报警任务
* 输   入    : void
* 输    出    : void
*/
void Alarm_Task(void)
{
    static uint16_t i = 0;
    static uint32_t Alarm_Tick;
    static uint8_t last_alarm_state = 0;
    
    if((uwTick - Alarm_Tick) < 200)
        return;
    
    Alarm_Tick = uwTick;
    
    // 报警状态改变时初始化
    if(last_alarm_state != alarm_flag)
    {
        // 报警停止:关闭所有LED和蜂鸣器
        if(alarm_flag == 0)
        {
            HAL_GPIO_WritePin(DS_GPIO_Port, DS_ALL, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(BEEP_GPIO_Port, BEEP_Pin, GPIO_PIN_RESET);
            i = 0;
        }
        last_alarm_state = alarm_flag;
        return;
    }
    
    // 未报警状态,直接返回
    if(!alarm_flag)
        return;
    
    // 报警效果(模式1)
    switch (i)
    {
        case 0:
            HAL_GPIO_WritePin(DS_GPIO_Port, DS_ALL, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(BEEP_GPIO_Port, BEEP_Pin, GPIO_PIN_RESET);
            i++;
            break;
        case 1:
            HAL_GPIO_WritePin(DS_GPIO_Port, DS_ALL, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(DS_GPIO_Port, DS3_Pin|DS4_Pin, GPIO_PIN_SET);
            i++;
            break;
        case 2:
            HAL_GPIO_WritePin(DS_GPIO_Port, DS_ALL, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(DS_GPIO_Port, DS2_Pin|DS5_Pin, GPIO_PIN_SET);
            i++;
            break;
        case 3:
            HAL_GPIO_WritePin(DS_GPIO_Port, DS_ALL, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(DS_GPIO_Port, DS1_Pin|DS6_Pin, GPIO_PIN_SET);
            i++;
            break;
        case 4:
            HAL_GPIO_WritePin(DS_GPIO_Port, DS_ALL, GPIO_PIN_SET);
            HAL_GPIO_WritePin(BEEP_GPIO_Port, BEEP_Pin, GPIO_PIN_SET);
            i = 0;
            break;
        default:
            i = 0;
            break;
    }
}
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