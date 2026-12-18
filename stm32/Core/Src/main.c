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

  /*
  机械十三组作业

  Code Powered By Yizixi(伊茈茜,BG3ROW)
  想变成女孩子喵呜~
  */

  /*
                                                                    B
                                                                    A
                                                                B A Y E R
                                                                    E
                                                                    R
    Progynova 2mg
                          ++++++
                        ++++++++++      +
              ++++++++++++++  ++++++++++++++
             +++++++++++++      ++++++++ ++++
             ++++      +                  +++
            ++++                          ++++++
       +++++++++                          +++++++++++
     +++++++++              ++++++++++          +++++
     ++++      ++++      ++++++++++++++++        ++++
      +++     +++++    +++++         ++++++      ++++
      ++++    ++++    ++++              ++++    ++++
      ++++   ++++    ++++   +++++++++    +++++   +++++
    +++++    ++++   ++++   ++++++++++++   ++++     +++++
  +++++      +++    ++++   ++++    ++++    +++       ++++
  ++++       +++    ++++   +++     ++++    +++      +++++
   +++++     ++++    ++++          ++++   ++++    +++++
     +++++   ++++     +++++      +++++    ++++   ++++
       ++++   ++++     ++++++++++++++    ++++    ++++
      ++++     +++++       +++++++      ++++      +++
      ++++       +++++                +++++       ++++
      +++++        ++++++++      ++++++++    +++++++++
      +++++++++++     +++++++++++++++++    +++++++++
           ++++++            ++            ++++
              +++                  +      ++++
              ++++ ++++++++      +++++++++++++
               ++++++++++++++  ++++++++++++++
                  +      ++++++++++
                           ++++++
  */

/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "usb_device.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "usbd_cdc_if.h"
#include "servo.h"
#include "servo.c"
#include <iso646.h>
#include <stdint.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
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
TIM_HandleTypeDef htim2;
TIM_HandleTypeDef htim3;

UART_HandleTypeDef huart1;
UART_HandleTypeDef huart3;
DMA_HandleTypeDef hdma_usart3_rx;
DMA_HandleTypeDef hdma_usart3_tx;

/* USER CODE BEGIN PV */
TIM_HandleTypeDef *SERVO_TIM1 = &htim2;
TIM_HandleTypeDef *SERVO_TIM2 = &htim3;
UART_HandleTypeDef *USART_BLE = &huart3;

const double servo_middlepos[8]={135,135,135,135,
  135,135,135,135};
#define HAND_SIDE 2 //1右手 2左手

#define BLE_RX_SIZE 256
volatile uint8_t bluetooth_rx_buf[BLE_RX_SIZE];
volatile uint8_t bluetooth_rx_flag=0;
volatile uint16_t bluetooth_rx_len;

enum hand_cmds{
  HAND_ANGLE_DATA=0x00,
  HAND_INDEX_DATA=0x01,
  HAND_MIDDLE_DATA=0x02,
  HAND_RING_DATA=0x03,
  HAND_THUMB_DATA=0x04,
  HAND_CONNECTION_CHECK=0xAA,
  HAND_RESPONSE_SUCCESS=0xA1,
  HAND_RESPONSE_FINISH=0xA2,
  HAND_RESPONSE_ERROR=0xA0,
  HAND_COMMAND_RESETMIDDLE=0xF0,
  HAND_COMMAND_PERFORMANCE=0xF1,
  HAND_COMMAND_OPENHAND=0xF2,
  HAND_COMMAND_CLOSEHAND=0xF3,
  HAND_COMMAND_OPENHANDPROGRESSIVE=0xF4,
  HAND_COMMAND_SPREADHAND=0xF5,
  HAND_COMMAND_CLENCHHAND=0xF6,
  HAND_COMMAND_INDEXPOINTING=0xF7,
  HAND_COMMAND_NONONO=0xF8,
  HAND_COMMAND_PERFECT=0xF9,
  HAND_COMMAND_VICTORY=0xFA,
  HAND_COMMAND_PINCHED=0xFB,
  HAND_COMMAND_SCISSORS=0xFC,
  HAND_COMMAND_FUCK=0xFD,
};

struct serialPack{
  uint8_t header_flag[3];
  uint8_t command;
  uint8_t pack_size;
  union{
    uint8_t data[9];
    struct{
    int8_t singlefingerdata[2];
    uint8_t delaysingle;
    };
    struct{
      int8_t index_angle[2];
      int8_t middle_angle[2];
      int8_t ring_angle[2];
      int8_t thumb_angle[2];
      uint8_t delay;
    };
  };
};

struct serialPack bleRecvPack,bleSendPack;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_TIM2_Init(void);
static void MX_TIM3_Init(void);
static void MX_USART3_UART_Init(void);
static void MX_USART1_UART_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
void init_servos(void){
  servo_init(SERVO_TIM1);
  servo_init(SERVO_TIM2);
  HAL_GPIO_WritePin(GPIOA,
    GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_2|GPIO_PIN_3|GPIO_PIN_6|GPIO_PIN_7
    , GPIO_PIN_RESET);
  HAL_GPIO_WritePin(GPIOB,
    GPIO_PIN_0|GPIO_PIN_1
    , GPIO_PIN_RESET);
}
//move servo index
void moveServoIndex(uint8_t servo_index,double degree){
  uint8_t sindex=servo_index;
  if(servo_index>7){
    return;
  }
  if(servo_index<4){
    servo_setDegree(SERVO_TIM1,(uint32_t)(sindex<<2),degree);
  }else{
    sindex-=4;
    servo_setDegree(SERVO_TIM2,(uint32_t)(sindex<<2),degree);
  }
}
//Servos move to middlepoint
void resetServoMiddle(){
  for(int i=0;i<8;i++){
    moveServoIndex(i,servo_middlepos[i]);
  }
}
//Move fingers
void Move_Index(double deg1,double deg2){
  moveServoIndex(0, servo_middlepos[0]+deg1);
  moveServoIndex(1, servo_middlepos[1]+deg2);
}
void Move_Middle(double deg1,double deg2){
  moveServoIndex(2, servo_middlepos[2]+deg1);
  moveServoIndex(3, servo_middlepos[3]+deg2);
}
void Move_Ring(double deg1,double deg2){
  moveServoIndex(4, servo_middlepos[4]+deg1);
  moveServoIndex(5, servo_middlepos[5]+deg2);
}
void Move_Thumb(double deg1,double deg2){
  moveServoIndex(6, servo_middlepos[6]+deg1);
  moveServoIndex(7, servo_middlepos[7]+deg2);
}

//actions
void OpenHand(void){
    Move_Index (-35,35);
    Move_Middle (-35,35);
    Move_Ring (-35,35);
    Move_Thumb (-35,35);
}
void CloseHand(void){
    Move_Index (90,-90);
    Move_Middle (90,-90);
    Move_Ring (90,-90);
    Move_Thumb (90,-90);
}
void OpenHand_Progressive(void){
    Move_Index (-35,35);
    HAL_Delay(200);
    Move_Middle (-35,35);
    HAL_Delay(200);
    Move_Ring (-35,35);
    HAL_Delay(200);
    Move_Thumb (-35,35);
}
void SpreadHand(void){
    if (HAND_SIDE==1){
        Move_Index (4, 90);
        Move_Middle (-32, 32);
        Move_Ring (-90, -4);
        Move_Thumb (-90, -4);
    }
    if (HAND_SIDE==2){
        Move_Index (-60, 0);
        Move_Middle (-35, 35);
        Move_Ring (-4, 90);
        Move_Thumb (-4, 90);
    }
}
void ClenchHand(void){
    if (HAND_SIDE==1){
        Move_Index (-60, 0);
        Move_Middle (-35, 35);
        Move_Ring (0, 70);
        Move_Thumb (-4, 90);
    }
    if (HAND_SIDE==2){
        Move_Index (0, 60);
        Move_Middle (-35, 35);
        Move_Ring (-70, 0);
        Move_Thumb (-90, -4);
    }
}
void Index_Pointing(void){
    Move_Index (-40, 40);
    Move_Middle (90, -90);
    Move_Ring (90, -90);
    Move_Thumb (90, -90);
}
void Nonono(void){
  Index_Pointing();
  for(int i=0;i<3;i++){
        HAL_Delay(200);
        Move_Index (-10, 80);
        HAL_Delay(200);
        Move_Index (-80, 10);
  }
  Move_Index (-35, 35);
  HAL_Delay(400);
}
void Perfect(void){
  if (HAND_SIDE==1){
        Move_Index (50, -50);
        Move_Middle (0, -0);
        Move_Ring (-20, 20);
        Move_Thumb (65, 12);
  }
  
  if (HAND_SIDE==2){
        Move_Index (50, -50);
        Move_Middle (0, -0);
        Move_Ring (-20, 20);
        Move_Thumb (-12, -65);
  }
}
void Victory(void){
  if (HAND_SIDE==1){
        Move_Index (-15, 65);
        Move_Middle (-65, 15);
        Move_Ring (90, -90);
        Move_Thumb (90, -90);
  }
  
  if (HAND_SIDE==2){
        Move_Index (-65, 15);
        Move_Middle (-15, 65);
        Move_Ring (90, -90);
        Move_Thumb (90, -90);
  }
}
void Pinched(void){
  if (HAND_SIDE==1){
        Move_Index (90, -90);
        Move_Middle (90, -90);
        Move_Ring (90, -90);
        Move_Thumb (0, -75);
  }
  if (HAND_SIDE==2){
        Move_Index (90, -90);
        Move_Middle (90, -90);
        Move_Ring (90, -90);
        Move_Thumb (75, 5);
  }
}
void Scissors(void){
  Victory();
  if (HAND_SIDE==1){
        for (int i=0;i<3;i++){
            HAL_Delay(200);
            Move_Index (-50, 20);
            Move_Middle (-20, 50);
            
            HAL_Delay(200);
            Move_Index (-15, 65);
            Move_Middle (-65, 15);
        }
  }

  if (HAND_SIDE==2){
        for (int i=0;i<3;i++){
            HAL_Delay(200);
            Move_Index (-20, 50);
            Move_Middle (-50, 20);
            
            HAL_Delay(200);
            Move_Index (-65, 15);
            Move_Middle (-15, 65);
        }
  }
}
void Fuck(void){

  if (HAND_SIDE==1){
        Move_Index (90, -90);
        Move_Middle (-35, 35);
        Move_Ring (90, -90);
        Move_Thumb (0, -75);
  }
  if (HAND_SIDE==2){
        Move_Index (90, -90);
        Move_Middle (-35, 35);
        Move_Ring (90, -90);
        Move_Thumb (75, 0);
  }
}
//动作表演
void actions_performance(void){
        OpenHand();
        HAL_Delay(500);

        CloseHand();
        HAL_Delay(3000);

        OpenHand_Progressive();
        HAL_Delay(500);

        SpreadHand();
        HAL_Delay(600);
        ClenchHand();
        HAL_Delay(600);

        OpenHand();
        HAL_Delay(200);

        Index_Pointing();
        HAL_Delay(200);
        Nonono();
        HAL_Delay(500);
        
        OpenHand();
        HAL_Delay(300);

        Perfect();
        HAL_Delay(800);

        OpenHand();
        HAL_Delay(400);

        Victory();
        HAL_Delay(1000);
        Scissors();
        HAL_Delay(500);

        OpenHand();
        HAL_Delay(400);

        Pinched();
        HAL_Delay(1000);

        Fuck();
        HAL_Delay(800);
}
void send_pack(uint8_t command){
  bleSendPack.header_flag[0]=0xFF;
  bleSendPack.header_flag[1]=0xFF;
  bleSendPack.header_flag[2]=0xFF;
  bleSendPack.pack_size=0;
  bleSendPack.command=command;
  HAL_UART_Transmit_DMA(USART_BLE,(uint8_t*)&bleSendPack,5);
  HAL_Delay(100);
}
uint8_t servo_serialMove(void){
  if(bleRecvPack.pack_size==8 || bleRecvPack.pack_size==9){
    for(uint8_t i=0;i<8;i++){
      int8_t angledata=bleRecvPack.data[i];
      if(angledata>90 || angledata<-90){
        return 0;
      }
    }
    
    Move_Index((double)bleRecvPack.index_angle[0],(double)bleRecvPack.index_angle[1]);
    Move_Middle((double)bleRecvPack.middle_angle[0],(double)bleRecvPack.middle_angle[1]);
    Move_Ring((double)bleRecvPack.ring_angle[0],(double)bleRecvPack.ring_angle[1]);
    Move_Thumb((double)bleRecvPack.thumb_angle[0],(double)bleRecvPack.thumb_angle[1]);
    if(bleRecvPack.delay){
      send_pack(HAND_RESPONSE_SUCCESS);
      HAL_Delay(bleRecvPack.delay*100);
    }
    return 1;
  }else{
    return 0;
  }
}
uint8_t servo_serialSingle(void){
  enum hand_cmds cmd=bleRecvPack.command;
  if(bleRecvPack.pack_size==2 || bleRecvPack.pack_size==3){
    if(bleRecvPack.singlefingerdata[0]>90 || bleRecvPack.singlefingerdata[0]<-90
    ||bleRecvPack.singlefingerdata[1]>90 || bleRecvPack.singlefingerdata[1]<-90){
      return 0;
    }
    switch(cmd){
      case HAND_INDEX_DATA:
        Move_Index((double)bleRecvPack.singlefingerdata[0],(double)bleRecvPack.singlefingerdata[1]);
        break;
      case HAND_MIDDLE_DATA:
        Move_Middle((double)bleRecvPack.singlefingerdata[0],(double)bleRecvPack.singlefingerdata[1]);
        break;
      case HAND_RING_DATA:
        Move_Ring((double)bleRecvPack.singlefingerdata[0],(double)bleRecvPack.singlefingerdata[1]);
        break;
      case HAND_THUMB_DATA:
        Move_Thumb((double)bleRecvPack.singlefingerdata[0],(double)bleRecvPack.singlefingerdata[1]);
        break;
      default:
        return 0;
    }
    if(bleRecvPack.delaysingle){
      send_pack(HAND_RESPONSE_SUCCESS);
      HAL_Delay(bleRecvPack.delaysingle*100);
    }
    return 1;
  }else{
    return 0;
  }
}

void process_serialPack(void){
  enum hand_cmds cmd=bleRecvPack.command;
  //CDC_Transmit_FS((uint8_t*)"received command\r\n", 18);
  if(cmd==HAND_ANGLE_DATA){
    if(servo_serialMove()){
      send_pack(HAND_RESPONSE_FINISH);
    }else{
      send_pack(HAND_RESPONSE_ERROR);
    }
  }else if(cmd>=HAND_INDEX_DATA && cmd<=HAND_THUMB_DATA){
    if(servo_serialSingle()){
      send_pack(HAND_RESPONSE_FINISH);
    }else{
      send_pack(HAND_RESPONSE_ERROR);
    }
  }else{
    switch(cmd){
      case (HAND_CONNECTION_CHECK):
        send_pack(HAND_RESPONSE_SUCCESS);
        break;
      case (HAND_COMMAND_PERFORMANCE):
        send_pack(HAND_RESPONSE_SUCCESS);
        actions_performance();
        send_pack(HAND_RESPONSE_FINISH);
        break;
      case (HAND_COMMAND_OPENHAND):
        send_pack(HAND_RESPONSE_SUCCESS);
        OpenHand();
        send_pack(HAND_RESPONSE_FINISH);
        break;
      case (HAND_COMMAND_CLOSEHAND):
        send_pack(HAND_RESPONSE_SUCCESS);
        CloseHand();
        send_pack(HAND_RESPONSE_FINISH);
        break;
      case (HAND_COMMAND_OPENHANDPROGRESSIVE):
        send_pack(HAND_RESPONSE_SUCCESS);
        OpenHand_Progressive();
        send_pack(HAND_RESPONSE_FINISH);
        break;
      case (HAND_COMMAND_SPREADHAND):
        send_pack(HAND_RESPONSE_SUCCESS);
        SpreadHand();
        send_pack(HAND_RESPONSE_FINISH);
        break;
      case (HAND_COMMAND_CLENCHHAND):
        send_pack(HAND_RESPONSE_SUCCESS);
        ClenchHand();
        send_pack(HAND_RESPONSE_FINISH);
        break;
      case (HAND_COMMAND_INDEXPOINTING):
        send_pack(HAND_RESPONSE_SUCCESS);
        Index_Pointing();
        send_pack(HAND_RESPONSE_FINISH);
        break;
      case (HAND_COMMAND_NONONO):
        send_pack(HAND_RESPONSE_SUCCESS);
        Nonono();
        send_pack(HAND_RESPONSE_FINISH);
        break;
      case (HAND_COMMAND_PERFECT):
        send_pack(HAND_RESPONSE_SUCCESS);
        Perfect();
        send_pack(HAND_RESPONSE_FINISH);
        break;
      case (HAND_COMMAND_VICTORY):
        send_pack(HAND_RESPONSE_SUCCESS);
        Victory();
        send_pack(HAND_RESPONSE_FINISH);
        break;
      case (HAND_COMMAND_PINCHED):
        send_pack(HAND_RESPONSE_SUCCESS);
        Pinched();
        send_pack(HAND_RESPONSE_FINISH);
        break;
      case (HAND_COMMAND_SCISSORS):
        send_pack(HAND_RESPONSE_SUCCESS);
        Scissors();
        send_pack(HAND_RESPONSE_FINISH);
        break;
      case (HAND_COMMAND_FUCK):
        send_pack(HAND_RESPONSE_SUCCESS);
        Fuck(); 
        send_pack(HAND_RESPONSE_FINISH);
        break;
      case (HAND_COMMAND_RESETMIDDLE):
        send_pack(HAND_RESPONSE_SUCCESS);
        resetServoMiddle();
        send_pack(HAND_RESPONSE_FINISH);
        break;
      default:
        send_pack(HAND_RESPONSE_ERROR);
        break;
    }
  }
}
uint8_t bluetooth_packRead(void){
  if(!bluetooth_rx_flag || bluetooth_rx_len<5){return 0;}
  bluetooth_rx_flag = 0;
  for(uint16_t i = 0; i + 5 <= bluetooth_rx_len; i++){
    if(bluetooth_rx_buf[i]==0xFF && bluetooth_rx_buf[i+1]==0xFF && bluetooth_rx_buf[i+2]==0xFF){
        uint8_t pack_datasize = bluetooth_rx_buf[i+4];
        if(i + 5 + pack_datasize > bluetooth_rx_len) return 0;   // 防越界
        memset((uint8_t*)&bleRecvPack,0,sizeof(bleRecvPack));
        memcpy((uint8_t*)&bleRecvPack, (uint8_t*)&bluetooth_rx_buf[i], pack_datasize + 5);
        return 1;
    }
}
  return 0;
}

void bluetooth_DMAInit(void){
  HAL_UART_Receive_DMA(USART_BLE, (uint8_t*)bluetooth_rx_buf, BLE_RX_SIZE);
  __HAL_UART_ENABLE_IT(USART_BLE, UART_IT_IDLE);
}

void BLE_Recv_Event(void)
{
    if (__HAL_UART_GET_FLAG(USART_BLE, UART_FLAG_IDLE)) {
        __HAL_UART_CLEAR_IDLEFLAG(USART_BLE);
        HAL_UART_DMAStop(USART_BLE);
        uint16_t received = BLE_RX_SIZE - __HAL_DMA_GET_COUNTER(USART_BLE->hdmarx);
        //总个数-未满=当前接收数目
        bluetooth_rx_len = received;
        bluetooth_rx_flag = 1;
        HAL_UART_Receive_DMA(USART_BLE, (uint8_t*)bluetooth_rx_buf, BLE_RX_SIZE);
    }
}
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
  MX_DMA_Init();
  MX_TIM2_Init();
  MX_TIM3_Init();
  MX_USART3_UART_Init();
  MX_USB_DEVICE_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */
  init_servos();
  bluetooth_DMAInit();
  HAL_GPIO_WritePin(GPIOC,GPIO_PIN_13,GPIO_PIN_SET);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    if(bluetooth_packRead()){
      HAL_GPIO_WritePin(GPIOC,GPIO_PIN_13,GPIO_PIN_RESET);
      process_serialPack();
      HAL_GPIO_WritePin(GPIOC,GPIO_PIN_13,GPIO_PIN_SET);
    }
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
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_USB;
  PeriphClkInit.UsbClockSelection = RCC_USBCLKSOURCE_PLL_DIV1_5;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }

  /** Enables the Clock Security System
  */
  HAL_RCC_EnableCSS();
}

/**
  * @brief TIM2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM2_Init(void)
{

  /* USER CODE BEGIN TIM2_Init 0 */

  /* USER CODE END TIM2_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};

  /* USER CODE BEGIN TIM2_Init 1 */

  /* USER CODE END TIM2_Init 1 */
  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 71;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 19999;
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
  if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim2, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htim2, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_ConfigChannel(&htim2, &sConfigOC, TIM_CHANNEL_2) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_ConfigChannel(&htim2, &sConfigOC, TIM_CHANNEL_3) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_ConfigChannel(&htim2, &sConfigOC, TIM_CHANNEL_4) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM2_Init 2 */

  /* USER CODE END TIM2_Init 2 */
  HAL_TIM_MspPostInit(&htim2);

}

/**
  * @brief TIM3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM3_Init(void)
{

  /* USER CODE BEGIN TIM3_Init 0 */

  /* USER CODE END TIM3_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};

  /* USER CODE BEGIN TIM3_Init 1 */

  /* USER CODE END TIM3_Init 1 */
  htim3.Instance = TIM3;
  htim3.Init.Prescaler = 71;
  htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim3.Init.Period = 19999;
  htim3.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim3) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim3, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_Init(&htim3) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim3, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htim3, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_ConfigChannel(&htim3, &sConfigOC, TIM_CHANNEL_2) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_ConfigChannel(&htim3, &sConfigOC, TIM_CHANNEL_3) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_ConfigChannel(&htim3, &sConfigOC, TIM_CHANNEL_4) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM3_Init 2 */

  /* USER CODE END TIM3_Init 2 */
  HAL_TIM_MspPostInit(&htim3);

}

/**
  * @brief USART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

}

/**
  * @brief USART3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART3_UART_Init(void)
{

  /* USER CODE BEGIN USART3_Init 0 */

  /* USER CODE END USART3_Init 0 */

  /* USER CODE BEGIN USART3_Init 1 */

  /* USER CODE END USART3_Init 1 */
  huart3.Instance = USART3;
  huart3.Init.BaudRate = 9600;
  huart3.Init.WordLength = UART_WORDLENGTH_8B;
  huart3.Init.StopBits = UART_STOPBITS_1;
  huart3.Init.Parity = UART_PARITY_NONE;
  huart3.Init.Mode = UART_MODE_TX_RX;
  huart3.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart3.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart3) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART3_Init 2 */

  /* USER CODE END USART3_Init 2 */

}

/**
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMA1_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA1_Channel2_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel2_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel2_IRQn);
  /* DMA1_Channel3_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel3_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel3_IRQn);

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_RESET);

  /*Configure GPIO pin : PC13 */
  GPIO_InitStruct.Pin = GPIO_PIN_13;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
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
#ifdef USE_FULL_ASSERT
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
