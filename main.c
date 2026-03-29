/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Park Sensörü Uygulaması (EXTI) - Rutin Kod
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include <stdio.h>
#include "lcd.h"

/* USER CODE BEGIN Includes */
/* Sen CubeMX'te isim vermeyi beceremediysen diye pin tanımlarını buraya zorla gömüyorum.
   Kendi lcd.c dosyan hata vermesin diye eklendi. */
#define LCD_RS_Pin GPIO_PIN_2
#define LCD_RS_GPIO_Port GPIOD
#define LCD_EN_Pin GPIO_PIN_3
#define LCD_EN_GPIO_Port GPIOD
#define LCD_D4_Pin GPIO_PIN_4
#define LCD_D4_GPIO_Port GPIOC
#define LCD_D5_Pin GPIO_PIN_13
#define LCD_D5_GPIO_Port GPIOC
#define LCD_D6_Pin GPIO_PIN_14
#define LCD_D6_GPIO_Port GPIOC
#define LCD_D7_Pin GPIO_PIN_15
#define LCD_D7_GPIO_Port GPIOC
/* USER CODE END Includes */

/* USER CODE BEGIN PTD */
volatile int8_t mesafe = 9;  // Uygulama varsayılan olarak 9'dan başlar [cite: 50]
volatile uint8_t sensor_aktif = 1;
volatile uint32_t son_kesme_zamani = 0;
char lcd_buffer[16];
/* USER CODE END PTD */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);

/* USER CODE BEGIN 0 */
// Pooling metodu yasak[cite: 66]. Bütün okumalar EXTI ile yapılıyor.
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin) {
    uint32_t su_an = HAL_GetTick();

    // 200ms Debounce: Mekanik buton titremesini engellemek için.
    // Bunu yazmazsan butona bir kez basarsın, kesme 5 kere tetiklenir.
    if (su_an - son_kesme_zamani > 200) {
        if (GPIO_Pin == GPIO_PIN_8) { // OK Butonu (PB8) - Aktif/Pasif [cite: 65]
            sensor_aktif = !sensor_aktif;
        }
        else if (GPIO_Pin == GPIO_PIN_13 && sensor_aktif) { // UP Butonu (PD13)
            if (mesafe < 9) mesafe++; // 0-9 aralığı sınırı [cite: 50]
        }
        else if (GPIO_Pin == GPIO_PIN_15 && sensor_aktif) { // DOWN Butonu (PD15)
            if (mesafe > 0) mesafe--; // 0-9 aralığı sınırı [cite: 50]
        }
        son_kesme_zamani = su_an;
    }
}
/* USER CODE END 0 */

int main(void)
{
  HAL_Init();
  SystemClock_Config();
  MX_GPIO_Init();

  /* USER CODE BEGIN 2 */
  LCD_Init(); // Senin kütüphanendeki başlangıç fonksiyonu

  // LCD Başlangıç Ekranları
  LCD_SetCursor(0, 0);
  LCD_Print("SCU BIL MUH"); // İster 1 [cite: 77]
  HAL_Delay(2000);

  LCD_Clear();
  LCD_SetCursor(0, 0);
  LCD_Print("DENEY-3 EXTI"); // İster 2 [cite: 79]
  LCD_SetCursor(1, 0);
  LCD_Print("Grup No: 1"); // Kendi grup numaranı buraya yaz [cite: 80]
  HAL_Delay(1000);
  LCD_Clear();
  /* USER CODE END 2 */

  /* Infinite loop */
  while (1)
  {
      /* USER CODE BEGIN 3 */
      sprintf(lcd_buffer, "Mesafe: %d      ", mesafe);
      LCD_SetCursor(0, 0);
      LCD_Print(lcd_buffer);

      if (!sensor_aktif) {
          GPIOE->ODR &= ~(0xFF); // Bütün LED'leri kapat
          HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_RESET); // Buzzer kapat [cite: 65]
          LCD_SetCursor(1, 0);
          LCD_Print("Sistem: PASIF   ");
          continue;
      }

      LCD_SetCursor(1, 0);
      LCD_Print("Sistem: AKTIF   ");

      if (mesafe == 9) {
          // Engel yok, ikaz yok [cite: 60]
          GPIOE->ODR &= ~(0xFF);
          HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_RESET);
      }
      else if (mesafe == 0) {
          // Çarpma durumu, bütün LED'ler ve Buzzer sürekli açık [cite: 61]
          GPIOE->ODR |= 0xFF;
          HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_SET);
      }
      else {
          // Mesafe 1-8 arası fasılalı ikazlar
          uint8_t led_sayisi = 9 - mesafe; // Mesafe düştükçe yanan LED artar [cite: 54]
          uint8_t led_mask = (1 << led_sayisi) - 1; // Bit kaydırma ile yanacak ledleri hesapla
          uint32_t periyot_gecikme = mesafe * 100; // x çarpanı için 100ms baz alındı [cite: 58]

          GPIOE->ODR = (GPIOE->ODR & ~0xFF) | led_mask;
          HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_SET); // Sesli ikaz başla [cite: 53]
          HAL_Delay(periyot_gecikme);

          if(!sensor_aktif) continue; // Bekleme sırasında kapatılırsa anında döngü başına atla

          GPIOE->ODR &= ~(0xFF);
          HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_RESET); // Sesli ikaz sus [cite: 53]
          HAL_Delay(periyot_gecikme);
      }
      /* USER CODE END 3 */
  }
}

void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 8;
  RCC_OscInitStruct.PLL.PLLN = 168;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 7;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
}

static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOE_CLK_ENABLE();

  /* LEDS PE0-PE7 Output Configuration */
  GPIO_InitStruct.Pin = GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_2|GPIO_PIN_3|GPIO_PIN_4|GPIO_PIN_5|GPIO_PIN_6|GPIO_PIN_7;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);
  GPIOE->ODR &= ~(0xFF); // Başlangıçta tüm ledler sönük

  /* BUZZER PA8 Output Configuration */
  GPIO_InitStruct.Pin = GPIO_PIN_8;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_RESET);

  /* LCD Data ve Control Pinleri */
  GPIO_InitStruct.Pin = GPIO_PIN_2|GPIO_PIN_3; // PD2 (RS), PD3 (EN) [cite: 71, 72]
  HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

  GPIO_InitStruct.Pin = GPIO_PIN_4|GPIO_PIN_13|GPIO_PIN_14|GPIO_PIN_15; // D4, D5, D6, D7 [cite: 73, 74, 75]
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /* EXTI Buttons Configuration - Düşen Kenar (Falling Edge) ve Pull-Up Aktif */
  GPIO_InitStruct.Pin = GPIO_PIN_8; // OK Butonu [cite: 45]
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING; // Düşen kenar tetiklemesi [cite: 84]
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  GPIO_InitStruct.Pin = GPIO_PIN_13|GPIO_PIN_15; // UP ve DOWN Butonları [cite: 45]
  HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

  /* EXTI NVIC Enable - KESMELERIN CALISMASI ICIN SART */
  HAL_NVIC_SetPriority(EXTI9_5_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI9_5_IRQn);
  HAL_NVIC_SetPriority(EXTI15_10_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);
}

/* USER CODE BEGIN 4 */
/* Kesme Yönlendiricileri (EXTI Line'ları) */
void EXTI9_5_IRQHandler(void)
{
  HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_8);
}

void EXTI15_10_IRQHandler(void)
{
  HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_13);
  HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_15);
}
/* USER CODE END 4 */

void Error_Handler(void)
{
  __disable_irq();
  while (1) { }
}
