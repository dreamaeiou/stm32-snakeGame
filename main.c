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

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "smg_bsp.h"
#include "oled.h"
#include <string.h>
#include <stdlib.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
// 贪吃蛇相关定义
typedef struct {
    uint8_t x; // 列编号 0..(GAME_WIDTH-1) （每列 8 像素）
    uint8_t y; // 页编号 0..(GAME_HEIGHT-1)
} Point;

typedef enum {
    DIR_UP,
    DIR_DOWN,
    DIR_LEFT,
    DIR_RIGHT
} Direction;

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define SNAKE_MAX_LENGTH 64
#define GAME_WIDTH 16  // 列数：128/8
#define GAME_HEIGHT 8  // 页数：64/8
#define MAX_PAGE_Y (GAME_HEIGHT - 2)
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */
// 贪吃蛇变量
Point snake_body[SNAKE_MAX_LENGTH];
uint8_t snake_length = 3;
Direction snake_dir = DIR_RIGHT;
Point food;
uint8_t game_over = 0;
uint8_t game_started = 0;
uint16_t score = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
void OLED_Display_Task(void);
void SMG_Display_Task(void);
void Key_Task(void);
void Data_Task(void);
void Logic_Task(void);

// 贪吃蛇相关函数
void init_snake_game(void);
void draw_snake_game(void);
void update_snake(void);
void generate_food(void);
uint8_t check_collision(void);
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
  MX_ADC1_Init();
  MX_I2C1_Init();
  MX_I2C2_Init();
  MX_SPI1_Init();
  MX_TIM1_Init();
  MX_TIM2_Init();
  MX_TIM3_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */
    OLED_Init();
    OLED_CLS();
    OLED_Display_String(32, 2, 8, 16, "SNAKE GAME", NORMAL, NO_ALGIN);
    HAL_Delay(3000);
    OLED_CLS();

    // 显示操作说明
    OLED_Display_String(0, 0, 8, 16, "INFO:", NORMAL, NO_ALGIN);
    OLED_Display_String(0, 2, 8, 16, "K0:LEFT,K2:RIGHT", NORMAL, NO_ALGIN);
    OLED_Display_String(0, 4, 8, 16, "K1:DOWN", NORMAL, NO_ALGIN);
    OLED_Display_String(0, 6, 8, 16, "WK_UP:PAUSE", NORMAL, NO_ALGIN);
    HAL_Delay(4000);
    OLED_CLS();

    // 初始化游戏
    init_snake_game();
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
*                         变量定义
***********************************************************************/
uint8_t         cur_pos = 1;

/*********************************************************************
*                         函数定义
**********************************************************************
* 函 数 名    : KeyEvent_TypeDef KeyScan(void)
* 函数功能    : 检测独立按键是否按下，按下则返回对应键值。每2ms执行一次。
* 输    入    : void
* 输    出    : KEY_UNPRESS：未有按键按下
                KEY0_PRESS:K0按下
                KEY1_PRESS:K1按下
                KEY2_PRESS:K2按下
                KEY3_PRESS:Kup按下
*/
KeyStateTypeDef KeyScan(void)
{
    static uint8_t key0_state = 1;
    static uint8_t key1_state = 1;
    static uint8_t key2_state = 1;
    static uint8_t wku_state  = 1;

    static uint32_t t0 = 0, t1 = 0, t2 = 0, t3 = 0;

    // 统一：按键低电平有效（0=按下）

    // --- KEY0 ---
    if (KEY0 == 0 && key0_state == 1) {
        if (uwTick - t0 > 20) {      // 20ms 稳定消抖
            key0_state = 0;
            return KEY0_PRESS;
        }
    } else if (KEY0 == 1) {
        key0_state = 1;
        t0 = uwTick;
    }

    // --- KEY1 ---
    if (KEY1 == 0 && key1_state == 1) {
        if (uwTick - t1 > 20) {
            key1_state = 0;
            return KEY1_PRESS;
        }
    } else if (KEY1 == 1) {
        key1_state = 1;
        t1 = uwTick;
    }

    // --- KEY2 ---
    if (KEY2 == 0 && key2_state == 1) {
        if (uwTick - t2 > 20) {
            key2_state = 0;
            return KEY2_PRESS;
        }
    } else if (KEY2 == 1) {
        key2_state = 1;
        t2 = uwTick;
    }

    // --- WK_UP ---
    if (WK_UP == 0 && wku_state == 1) {
        if (uwTick - t3 > 20) {
            wku_state = 0;
            return WKUP_PRESS;
        }
    } else if (WK_UP == 1) {
        wku_state = 1;
        t3 = uwTick;
    }

    return NONE_PRESS;
}


/**********************************************************************
* 函数功能    : 初始化贪吃蛇游戏
**********************************************************************/
void init_snake_game(void)
{
    // 初始化蛇身（列/页单位）
    snake_length = 3;
    snake_dir = DIR_RIGHT;
    game_over = 0;
    game_started = 0;
    score = 0;

    // 蛇的初始位置 (以列/页为单位)
    snake_body[0].x = 5;  // 第5列
    snake_body[0].y = 3;  // 第3页（字符高16会占用页3和页4）
    snake_body[1].x = 4;
    snake_body[1].y = 3;
    snake_body[2].x = 3;
    snake_body[2].y = 3;

    // 生成第一个食物
    generate_food();
}

/**********************************************************************
* 函数功能    : 生成食物
**********************************************************************/
void generate_food(void)
{
    uint8_t valid = 0;
    while (!valid) {
        // 随机列（0..GAME_WIDTH-1）
        food.x = rand() % GAME_WIDTH;
        // 随机页（0..MAX_PAGE_Y）
        food.y = rand() % (MAX_PAGE_Y + 1);

        // 检查食物是否在蛇身上（整格检查）
        valid = 1;
        for (uint8_t i = 0; i < snake_length; i++) {
            if (snake_body[i].x == food.x && snake_body[i].y == food.y) {
                valid = 0;
                break;
            }
        }
    }
}

/**********************************************************************
* 函数功能    : 检查碰撞
* 返回值      : 1-碰撞，0-无碰撞
**********************************************************************/
uint8_t check_collision(void)
{
    // 检查是否撞到自己（头与身上的任一段在同一列与同一页）
    for (uint8_t i = 1; i < snake_length; i++) {
        if (snake_body[0].x == snake_body[i].x && snake_body[0].y == snake_body[i].y) {
            return 1;
        }
    }

    // 额外越界检查（按列/页 wrap 已在 update_snake 中处理）
    return 0;
}

/**********************************************************************
* 函数功能    : 更新蛇的位置
**********************************************************************/
void update_snake(void)
{
    if (!game_started || game_over) return;

    // 移动蛇身（从尾巴开始）
    for (int i = snake_length - 1; i > 0; i--) {
        snake_body[i] = snake_body[i-1];
    }

    // 移动蛇头（按列/页整格移动）
    switch (snake_dir) {
        case DIR_UP:
            if (snake_body[0].y == 0) snake_body[0].y = MAX_PAGE_Y;
            else snake_body[0].y -= 1;
            break;
        case DIR_DOWN:
            if (snake_body[0].y >= MAX_PAGE_Y) snake_body[0].y = 0;
            else snake_body[0].y += 1;
            break;
        case DIR_LEFT:
            if (snake_body[0].x == 0) snake_body[0].x = GAME_WIDTH - 1;
            else snake_body[0].x -= 1;
            break;
        case DIR_RIGHT:
            if (snake_body[0].x >= (GAME_WIDTH - 1)) snake_body[0].x = 0;
            else snake_body[0].x += 1;
            break;
    }

    // 检查碰撞（自撞）
    if (check_collision()) {
        game_over = 1;
        // 死亡蜂鸣 1 秒
        HAL_GPIO_WritePin(BEEP_GPIO_Port, BEEP_Pin, GPIO_PIN_RESET); // 蜂鸣器响
        HAL_Delay(1000);
        HAL_GPIO_WritePin(BEEP_GPIO_Port, BEEP_Pin, GPIO_PIN_SET);   // 关闭蜂鸣器
        return;
    }

    // 检查是否吃到食物（整格比较）
    if (snake_body[0].x == food.x && snake_body[0].y == food.y) {
        // 增加蛇长度（在数组末尾新开一格，位置暂时与最后一段相同）
        if (snake_length < SNAKE_MAX_LENGTH - 1) {
            snake_body[snake_length] = snake_body[snake_length - 1];
            snake_length++;
        }

        // 生成新食物
        generate_food();

        // 增加分数
        score += 10;
    }
}

/**********************************************************************
* 函数功能    : 绘制贪吃蛇游戏画面
**********************************************************************/
void draw_snake_game(void)
{
    OLED_CLS();

    if (game_over) {
        OLED_Display_String(24, 2, 8, 16, "GAME OVER", NORMAL, NO_ALGIN);
        char score_str[20];
        sprintf(score_str, "Score:%d", score);
        OLED_Display_String(32, 4, 8, 16, score_str, NORMAL, NO_ALGIN);
        OLED_Display_String(8, 6, 8, 16, "Press K2 to restart", NORMAL, NO_ALGIN);
        return;
    }

    if (!game_started) {
        OLED_Display_String(24, 2, 8, 16, "SNAKE GAME", NORMAL, NO_ALGIN);
        OLED_Display_String(24, 4, 8, 16, "Press K2 to start", NORMAL, NO_ALGIN);
        return;
    }

    // 绘制蛇身 (用'@'表示蛇头，'O'表示身体)
    for (uint8_t i = 0; i < snake_length; i++) {
        char snake_char = (i == 0) ? '@' : 'O';
        char temp[2] = {snake_char, '\0'};
        OLED_Display_String(snake_body[i].x * 8, snake_body[i].y, 8, 16, temp, NORMAL, NO_ALGIN);
    }

    // 绘制食物 (用'#'表示)
    char food_char[2] = {'#', '\0'};
    OLED_Display_String(food.x * 8, food.y, 8, 16, food_char, NORMAL, NO_ALGIN);

    // 显示分数（放在顶行页0）
    // char score_str[20];
    // sprintf(score_str, "S:%d", score);
    // OLED_Display_String(0, 0, 8, 16, score_str, NORMAL, NO_ALGIN);
}

/**********************************************************************
* 函数功能    : OLED显示任务
**********************************************************************/
void OLED_Display_Task(void)
{
    static uint32_t last_display_time = 0;

    if ((uwTick - last_display_time) > 200) {  // 每200ms刷新一次游戏画面
        last_display_time = uwTick;
        draw_snake_game();
    }
}

/**********************************************************************
* 函数功能    : 数码管显示任务（显示分数）
**********************************************************************/
void SMG_Display_Task(void)
{
    static uint32_t Display_Tick;
    
    if((uwTick - Display_Tick) > 200)  // 每200ms刷新数码管
    {	
        Display_Tick = uwTick;		
        // 显示分数
        sprintf(Dsp_Bit, "%4u", score);  // 4位显示，右对齐
    }
    Seg_Tran();
}
/**********************************************************************
* 函数功能    : 按键任务
**********************************************************************/
void Key_Task(void)
{
    static uint32_t Key_Tick;

    if((uwTick - Key_Tick) > 2)
    {
        KeyStateTypeDef key = KeyScan();
        if (key != NONE_PRESS) {
            Key_Tick = uwTick;

            if (game_over && key == KEY2_PRESS) {
                // 重新开始游戏
                init_snake_game();
                game_started = 1;
                return;
            }

            if (key == WKUP_PRESS) {
                // 暂停/继续
                game_started = !game_started;
                return;
            }

            if (key == KEY2_PRESS && !game_started && !game_over) {
                // 开始游戏
                game_started = 1;
                return;
            }

            if (game_started && !game_over) {
								switch(key) {
										case KEY0_PRESS:  // 左转
												if (snake_dir == DIR_UP)    snake_dir = DIR_RIGHT;
												else if (snake_dir == DIR_DOWN)  snake_dir = DIR_LEFT;
												else if (snake_dir == DIR_LEFT)  snake_dir = DIR_UP;
												else if (snake_dir == DIR_RIGHT) snake_dir = DIR_DOWN;
												break;
										case KEY2_PRESS:  // 右转
												if (snake_dir == DIR_UP)    snake_dir = DIR_LEFT;
												else if (snake_dir == DIR_DOWN)  snake_dir = DIR_RIGHT;
												else if (snake_dir == DIR_LEFT)  snake_dir = DIR_DOWN;
												else if (snake_dir == DIR_RIGHT) snake_dir = DIR_UP;
												break;
										case KEY1_PRESS:  // 向下
												snake_dir = DIR_DOWN;
												break;
										case WKUP_PRESS:  // 向上
												snake_dir = DIR_UP;
												break;
								}
}

        }
    }
}

/**********************************************************************
* 函数功能    : 数据任务
**********************************************************************/
void Data_Task(void)
{
    static uint32_t Data_Tick;

    if((uwTick - Data_Tick) > 500)  // 每500ms更新蛇的位置
    {
        Data_Tick = uwTick;
        if (game_started && !game_over) {
            update_snake();
        }
    }
}

/**********************************************************************
* 函数功能    : 逻辑任务
**********************************************************************/
void Logic_Task(void)
{
    static uint32_t Logic_Tick;

    if((uwTick - Logic_Tick) > 1000)
    {
        Logic_Tick = Logic_Tick; // placeholder (no-op) 保持原样
        Logic_Tick = uwTick;
        // 可以添加其他逻辑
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
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint32_t line)
{
}
#endif /* USE_FULL_ASSERT */
