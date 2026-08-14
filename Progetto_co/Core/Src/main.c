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
#include "dma.h"
#include "i2c.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "ssd1306.h"
#include "math.h"
#include "stdio.h"
#include "string.h"
#include <stdio.h>
#include "graph.h"
#include "ds3231.h"
#include "ModeManager.h"
#include "DataStructure.h"
#include "stdlib.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define ADC_NUM_CHANNEL 2 // Numero canali ADC

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
char msg[256];

Graph ppg_graph;
Graph ecg_graph;
Graph hr_graph;
Graph hrv_graph;
uint8_t current_mode = 0; //gestisce il cambio di modalità
uint16_t timer3_counter = 0; // contatore per 30 secondi
Date_Time date;
Signal ppg;
Signal ecg;
HeartMetrics heart_rate;

//Buffer ADC
volatile uint16_t data_out[ADC_NUM_CHANNEL];
static int process_flag = 0; // 0 per PPG, 1 per ECG

//Button debouncing
volatile uint8_t debounce_in_progress = 0;
const uint32_t debounce_delay = 40000; // debounce delay in microseconds (20 ms)

Date_Time first_measure;

const unsigned char image[32] = { 0x00, 0x00, // 00000000 00000000
		0x18, 0x18, // 00011000 00011000
		0x3C, 0x3C, // 00111100 00111100
		0x7E, 0x7E, // 01111110 01111110
		0xFF, 0xFF, // 11111111 11111111
		0xFF, 0xFF, // 11111111 11111111
		0xFF, 0xFF, // 11111111 11111111
		0xFF, 0xFF, // 11111111 11111111
		0x7F, 0xFE, // 01111111 11111110
		0x7F, 0xFE, // 01111111 11111110
		0x3F, 0xFC, // 00111111 1111100
		0x1F, 0xF8, // 00011111 11111000
		0x0F, 0xF0, // 00001111 11110000
		0x07, 0xE0, // 00000111 11100000
		0x03, 0xC0, // 00000011 11000000
		0x01, 0x80  // 00000001 10000000

		};

const unsigned char image_alert[32] = { 0x00, 0x00, // 00000000 00000000
		0x18, 0x18, // 00011000 00011000
		0x3C, 0x3C, // 00111100 00111100
		0x7E, 0x7E, // 01111110 01111110
		0xFF, 0xFF, // 11111111 11111111
		0xFC, 0xFF, // 11111100 11111111
		0xFC, 0xFF, // 11111100 11111111
		0xFC, 0xFF, // 11111100 11111111
		0x7C, 0xFE, // 01111100 11111110
		0x7C, 0xFE, // 01111100 11111110
		0x3F, 0xFC, // 00111111 11111100
		0x1F, 0xF8, // 00011111 11111000
		0x0C, 0xF0, // 00001100 11110000
		0x04, 0xE0, // 00000100 11100000
		0x03, 0xC0, // 00000011 11000000
		0x01, 0x80  // 00000001 10000000

		};

/* Doppio buffer per acquisizione dati */

float *current_ppg_buffer;
float *processing_ppg_buffer;

float *current_ecg_buffer;
float *processing_ecg_buffer;

volatile int ppg_buffer_full = 0;
volatile int ecg_buffer_full = 0;
volatile int ppg_sample_count = 0;
volatile int ecg_sample_count = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
void set_PWM_LED(Signal *signal);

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
  MX_DMA_Init();
  MX_ADC2_Init();
  MX_TIM2_Init();
  MX_I2C3_Init();
  MX_USART2_UART_Init();
  MX_TIM3_Init();
  /* USER CODE BEGIN 2 */
	ssd1306_Init(&hi2c3);
	HAL_TIM_Base_Start_IT(&htim3);
	HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);
	initMode();
	__HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, 0);
	init_signal(&ppg, 0, 4095, "PPG");
	init_signal(&ecg, 0, 4095, "ECG");
	init_HeartMetrics(&heart_rate);
	init_graph(&ppg_graph);
	init_graph(&ecg_graph);
	init_graph(&hr_graph);
	init_graph(&hrv_graph);
	current_ppg_buffer = (float*) malloc(PLOT_INTERVAL * sizeof(float));
	processing_ppg_buffer = (float*) malloc(PLOT_INTERVAL * sizeof(float));
	current_ecg_buffer = (float*) malloc(PLOT_INTERVAL * sizeof(float));
	processing_ecg_buffer = (float*) malloc(PLOT_INTERVAL * sizeof(float));

	//	SetUp(&hi2c3); //Da settare se ds3231 da 0/0/000 0:0:0
	sprintf(msg,
			"\n\rData e ora \t Heart Rate \t Heart Rate Variability \t Num. samples \t Sampling window\n\r");
	HAL_UART_Transmit_DMA(&huart2, (uint8_t*) msg, strlen(msg));
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
	while (1) {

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

  /** Configure the main internal regulator output voltage
  */
  HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1_BOOST);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = RCC_PLLM_DIV4;
  RCC_OscInitStruct.PLL.PLLN = 85;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
  RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc) {
	static int ppg_index = 0;
	static int ecg_index = 0;

	if (process_flag == 0) {

		HAL_GPIO_WritePin(Led_Sensor_GPIO_Port, Led_Sensor_Pin, GPIO_PIN_RESET);
		ppg.disconnected_flag = 0;
		add_signal_values(&ppg, data_out[0]);
		filter_ppg_signal(&ppg);
		if (check_signal(&ppg) == 1) {
			ppg.count_bad_sensor = 0;

			if (current_mode == 0)
				set_PWM_LED(&ppg);

			current_ppg_buffer[ppg_index++] =
					ppg.filtered_values[ppg.num_values];
			ppg_sample_count++;
			if (ppg_index >= PLOT_INTERVAL) {
				ppg_index = 0;
				ppg_buffer_full = 1;

				float *temp = current_ppg_buffer;
				current_ppg_buffer = processing_ppg_buffer;
				processing_ppg_buffer = temp;

				process_data(processing_ppg_buffer, &ppg_graph, current_mode,
						&ppg);
			}
			ppg.num_values++;
		} else {
			ppg.count_bad_sensor++;

			if (ppg.count_bad_sensor > 15 && ppg.disconnected_flag == 0) {
				ppg.disconnected_flag = 1;
				__HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, 0);

				HAL_GPIO_WritePin(Led_Sensor_GPIO_Port, Led_Sensor_Pin,
						GPIO_PIN_SET);
			}
		}

		process_flag = 1;
	} else {
		add_signal_values(&ecg, data_out[1]);

		if (current_mode != MODE_HOME) {

			filter_ecg_signal(&ecg);
			if (ecg.disconnected_flag == 0) {
				set_PWM_LED(&ecg);
			} else if (ppg.disconnected_flag == 0) {
				set_PWM_LED(&ppg);
			}
			if (HAL_GPIO_ReadPin(LO_Plus_GPIO_Port, LO_Plus_Pin)
					== GPIO_PIN_RESET
					&& (HAL_GPIO_ReadPin(LO_Minus_GPIO_Port, LO_Minus_Pin)
							== GPIO_PIN_RESET)) {

				ecg.disconnected_flag = 0;
				current_ecg_buffer[ecg_index++] =
						ecg.filtered_values[ecg.num_values];
				ecg_sample_count++;
				if (ecg_index >= PLOT_INTERVAL) {
					ecg_index = 0;
					ecg_buffer_full = 1;

					float *temp = current_ecg_buffer;
					current_ecg_buffer = processing_ecg_buffer;
					processing_ecg_buffer = temp;

					process_data(processing_ecg_buffer, &ecg_graph,
							current_mode, &ecg);
				}
				ecg.num_values++;
				ecg.count_bad_sensor = 0;
			} else {
				ecg.count_bad_sensor++;
				if (ecg.count_bad_sensor > 15 && ecg.disconnected_flag == 0) {
					ecg.disconnected_flag = 1;
				}
			}
			Date_Time d = ppg.measurement_time[ppg.num_values - 1];
			if (ppg.count_bad_sensor == 0 && ecg.count_bad_sensor == 0) {
				sprintf(msg,
						"%2d/%2d/%4d %2d:%2d:%2d \t %10.1f \t %10.1f \t %10.1f \t %10.1f\n\r",
						d.Date, d.Month, d.Year, d.Hours, d.Minutes, d.Seconds,
						ppg.values[ppg.num_values - 1],
						ppg.filtered_values[ppg.num_values - 1],
						ecg.values[ppg.num_values - 1],
						ecg.filtered_values[ecg.num_values - 1]);
				HAL_UART_Transmit_DMA(&huart2, (uint8_t*) msg, strlen(msg));

			} else if (ppg.count_bad_sensor != 0
					&& ppg.disconnected_flag != 0) {
				sprintf(msg,
						"%2d/%2d/%2d %2d:%2d:%2d \t nan \t nan \t %10.1f \t %10.1f\t PPG sensor disconnected\n\r ",
						d.Date, d.Month, d.Year, d.Hours, d.Minutes, d.Seconds,
						ecg.values[ppg.num_values - 1],
						ecg.filtered_values[ecg.num_values - 1]);
				HAL_UART_Transmit_DMA(&huart2, (uint8_t*) msg, strlen(msg));

			} else if (ecg.count_bad_sensor != 0
					&& ecg.disconnected_flag != 0) {
				sprintf(msg,
						"%2d/%2d/%4d %2d:%2d:%2d \t %10.1f \t %10.1f \t nan \t nan\t ECG sensor disconnected\n\r",
						d.Date, d.Month, d.Year, d.Hours, d.Minutes, d.Seconds,
						ppg.values[ppg.num_values - 1],
						ppg.filtered_values[ppg.num_values - 1]);
				HAL_UART_Transmit_DMA(&huart2, (uint8_t*) msg, strlen(msg));
			} else if (ppg.disconnected_flag == 0 && ecg.disconnected_flag == 0)
				sprintf(msg,
						"%2d/%2d/%4d %2d:%2d:%2d \t nan \t nan \t nan \t nan \t PPG and ECG sensors disconnected\n\r",
						d.Date, d.Month, d.Year, d.Hours, d.Minutes, d.Seconds);
			HAL_UART_Transmit_DMA(&huart2, (uint8_t*) msg, strlen(msg));
		}
		process_flag = 0;
	}
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {
	if (htim->Instance == TIM3) {
		timer3_counter++;
		if (current_mode == MODE_HOME) {
			if (timer3_counter == 30) {
				Get_Date(&first_measure, &hi2c3);
				HAL_TIM_Base_Start(&htim2);
				HAL_ADC_Start_DMA(&hadc2, (uint32_t*) data_out,
				ADC_NUM_CHANNEL);

				ssd1306_DrawBitmap(42, 42, image, 16, 16, White);
				ssd1306_UpdateScreen(&hi2c3);
			}

			if (timer3_counter >= 30 && timer3_counter < 40) {
				ppg.window_sampling++;
			}

			if (timer3_counter >= 40) {
				__HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, 0);
				HAL_TIM_Base_Stop(&htim2);
				HAL_ADC_Stop_DMA(&hadc2);
				timer3_counter = 0;

				ssd1306_DrawBitmap(42, 42, image, 16, 16, Black);
				ssd1306_UpdateScreen(&hi2c3);

				heart_rate.heart_rate[heart_rate.num_metric] = detect_peaks(
						&ppg);
				heart_rate.hrv[heart_rate.num_metric] = calculate_hrv(ppg.peaks,
						ppg.num_peaks);
				heart_rate.num_metric++;
				ssd1306_FillRectangle(10, 15, 128, 64, Black);
				char hr_msg[20];
				sprintf(hr_msg, "HR: %d BPM",
						heart_rate.heart_rate[heart_rate.num_metric - 1]);
				ssd1306_SetCursor(10, 15);
				ssd1306_WriteString(hr_msg, Font_7x10, White);

				sprintf(hr_msg, "HRV: %.2f",
						heart_rate.hrv[heart_rate.num_metric - 1]);
				ssd1306_SetCursor(10, 30);
				ssd1306_WriteString(hr_msg, Font_7x10, White);
				ssd1306_UpdateScreen(&hi2c3);

				if (heart_rate.heart_rate[heart_rate.num_metric - 1] >= 86) {
					ssd1306_DrawBitmap(24, 42, image_alert, 16, 16, White);
					ssd1306_UpdateScreen(&hi2c3);
					sprintf(msg, "ALERT - excessively high HR.\n\r");
					HAL_UART_Transmit_DMA(&huart2, (uint8_t*) msg, strlen(msg));
				} else {
					ssd1306_DrawBitmap(24, 42, image, 16, 16, Black);
					ssd1306_UpdateScreen(&hi2c3);
				}
				Date_Time d = ppg.measurement_time[ppg.num_values - 1];
				sprintf(msg,
						"%02d/%02d/%04d %02d:%02d:%02d\t%4d\t%8.2f\t%5d\t%5d\t%s \n\r",
						d.Date, d.Month, d.Year, d.Hours, d.Minutes, d.Seconds,
						heart_rate.heart_rate[heart_rate.num_metric - 1],
						heart_rate.hrv[heart_rate.num_metric - 1],
						ppg.num_values, ppg.window_sampling, ppg.signal_name);

				HAL_UART_Transmit_DMA(&huart2, (uint8_t*) msg, strlen(msg));

				ppg.sampling = 0;
				ppg.window_sampling = 0;
				if (ppg.num_values != 0) {
					realloc_values(&ppg);
				}
			}
		} else if (current_mode == MODE_WAVEFORM) {
			ecg.window_sampling++;
			ppg.window_sampling++;
			if (timer3_counter > 10 || ecg.window_sampling > 10) {
				timer3_counter = 0;
				Date_Time d = ppg.measurement_time[ppg.num_values - 1];
				if (ecg.disconnected_flag == 0) {
					add_heart_metrics(&heart_rate, &ecg);
				} else {
					add_heart_metrics(&heart_rate, &ppg);
				}
				sprintf(msg,
						"%02d/%02d/%04d %02d:%02d:%02d\t%4d\t%8.2f\t%5d\t%5d\t%s\n\r",
						d.Date, d.Month, d.Year, d.Hours, d.Minutes, d.Seconds,
						heart_rate.heart_rate[heart_rate.num_metric - 1],
						heart_rate.hrv[heart_rate.num_metric - 1],
						ecg.num_values, ecg.window_sampling, ecg.signal_name);

				HAL_UART_Transmit_DMA(&huart2, (uint8_t*) msg, strlen(msg));
				ppg.sampling = 0;
				ppg.window_sampling = 0;
				ecg.sampling = 0;
				ecg.window_sampling = 0;
				if (ppg.num_values != 0)
					realloc_values(&ppg);
				if (ecg.num_values != 0)
					realloc_values(&ecg);
			}
		} else if (current_mode == MODE_ADVANCED) {
			ecg.window_sampling++;
			ppg.window_sampling++;
			if (timer3_counter > 5
					|| (ppg.window_sampling > 5 && ecg.disconnected_flag == 1)
					|| ecg.window_sampling > 5) {
				if (ecg.disconnected_flag == 0) {
					add_heart_metrics(&heart_rate, &ecg);
				} else {
					add_heart_metrics(&heart_rate, &ppg);
				}
				update_hr_hrv_graphs(&hr_graph, &hrv_graph,
						heart_rate.heart_rate[heart_rate.num_metric - 1],
						heart_rate.hrv[heart_rate.num_metric - 1]);

				display_systolic_diastolic(&ppg);

				display_pulse_arrival_time(&ecg, &ppg);

				timer3_counter = 0;
				ppg.sampling = 0;
				ppg.window_sampling = 0;
				ecg.sampling = 0;
				ecg.window_sampling = 0;
				if (ppg.num_values != 0)
					realloc_values(&ppg);
				if (ecg.num_values != 0)
					realloc_values(&ecg);
			}
		}

		if (ppg_sample_count > 0) {
			ppg.sampling += ppg_sample_count;
			ppg_sample_count = 0;
		}
		if (ecg_sample_count > 0) {
			ecg.sampling += ecg_sample_count;
			ecg_sample_count = 0;
		}
	}
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin) {
	if (GPIO_Pin == GPIO_PIN_13 && debounce_in_progress == 0) {
		debounce_in_progress = 1;

		// Gestione del cambio di modalità
		current_mode = (current_mode + 1) % 3;
		switchMode(current_mode);

		if (current_mode != MODE_HOME) {
			sprintf(msg,
					"\n\rData e ora \t PPG values \t PPG filtered values \t ECG values \t ECG filtered values \t Disconnected sensors\n\r");
			HAL_UART_Transmit(&huart2, (uint8_t*) msg, strlen(msg),100);
			HAL_TIM_Base_Start(&htim2);
			HAL_ADC_Start_DMA(&hadc2, (uint32_t*) data_out, ADC_NUM_CHANNEL);
			HAL_GPIO_WritePin(SDN_GPIO_Port, SDN_Pin, GPIO_PIN_SET);
		} else if (current_mode == MODE_HOME) {
			sprintf(msg,
						"\n\rData e ora \t Heart Rate \t Heart Rate Variability \t Num. samples \t Sampling window\n\r");
				HAL_UART_Transmit_DMA(&huart2, (uint8_t*) msg, strlen(msg));
			timer3_counter = 0;
			HAL_TIM_Base_Stop(&htim2);
			HAL_ADC_Stop_DMA(&hadc2);
			HAL_GPIO_WritePin(SDN_GPIO_Port, SDN_Pin, GPIO_PIN_RESET);
			__HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, 0);
		}

		// Disabilita l'EXTI per il debounce
		HAL_NVIC_DisableIRQ(EXTI15_10_IRQn);

		// Esegui un semplice ritardo software (busy-wait)
		for (uint32_t i = 0; i < debounce_delay; i++) {
			__asm("nop");
			// No Operation (NOP) per ritardo passivo
		}

		// Riabilita l'EXTI dopo il ritardo
		HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);

		debounce_in_progress = 0; // Reset del flag di debounce
	}
}

void set_PWM_LED(Signal *signal) {
	float signal_range = (float) (signal->max_value - signal->min_value);

	float scaled_value = (float) (signal->values[signal->num_values]
			- signal->min_value) / signal_range;

	float duty_cycle = scaled_value * 100.0f;
	if (duty_cycle > 100.0f)
		duty_cycle = 100.0f;
	else if (duty_cycle < 20)
		duty_cycle = 0;
	uint32_t pwm_value = (uint32_t) ((duty_cycle
			* (__HAL_TIM_GET_AUTORELOAD(&htim2) + 1)) / 100.0f);
	__HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, pwm_value);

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
	while (1) {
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
