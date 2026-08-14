#include "DataStructure.h"
#include "ssd1306.h"
#include "i2c.h"
#include "stdio.h"
#include "math.h"
#include "stdlib.h"
#include "string.h"
#include "graph.h"
#include "ModeManager.h"

extern UART_HandleTypeDef huart2;
extern const unsigned char image[32];
extern uint8_t current_mode;

void init_signal(Signal *signal, float min_value, float max_value,
		const char *signal_name) {
	signal->num_values = 0;
	signal->min_value = max_value;
	signal->max_value = min_value;
	signal->count_bad_sensor = 0;
	signal->average_value = 0.0;
	signal->values = (float*) malloc(MAX_VALUES * sizeof(float));
	signal->filtered_values = (float*) malloc(MAX_VALUES * sizeof(float));
	signal->peaks = (int*) malloc(MAX_VALUES / 5 * sizeof(int));
	signal->num_peaks = 0;
	signal->sampling = 0;
	signal->window_sampling = 0;
	signal->disconnected_flag = 0;
	strncpy(signal->signal_name, signal_name, SIGNAL_NAME_MAX_LENGTH - 1);
	signal->signal_name[SIGNAL_NAME_MAX_LENGTH - 1] = '\0';

}

void init_HeartMetrics(HeartMetrics *metric) {
	metric->heart_rate = (int*) malloc(MAX_VALUES / 5 * sizeof(int));
	metric->hrv = (float*) malloc(MAX_VALUES / 5 * sizeof(float));
	metric->measurement_time = (Date_Time*) malloc(
	MAX_VALUES / 5 * sizeof(Date_Time));
	metric->num_metric = 0;
}

void realloc_values(Signal *signal) {
	char msg[50];

	float *new_values = (float*) malloc(MAX_VALUES * sizeof(float));
	float *new_filtered = (float*) malloc(MAX_VALUES * sizeof(float));
	if (new_values == NULL || new_filtered == NULL) {
		return;
	}

	free(signal->values);
	free(signal->filtered_values);

	signal->values = new_values;
	signal->filtered_values = new_filtered;
	signal->num_values = 0;
	signal->sampling = 0;
	signal->window_sampling = 0;
}
void add_signal_values(Signal *signal, float value) {
	if (signal->num_values >= MAX_VALUES - 1) {
		realloc_values(signal);
	}

	Get_Date(&signal->measurement_time[signal->num_values], &hi2c3);

	signal->values[signal->num_values] = value;
	signal->average_value = calculate_mean(signal);

	if (value > signal->max_value && value < 2500)
		signal->max_value = value;
	else if (value < signal->min_value && value > 1900)
		signal->min_value = value;

}

void add_heart_metrics(HeartMetrics *metric, Signal *s) {
	char msg[50];
	Get_Date(&metric->measurement_time[metric->num_metric], &hi2c3);
	metric->heart_rate[metric->num_metric] = detect_peaks(s);
	metric->hrv[metric->num_metric] = calculate_hrv(s->peaks, s->num_peaks);
	metric->num_metric++;
	if (current_mode == MODE_WAVEFORM) {
		ssd1306_FillRectangle(0, 0, 128, 15, Black);
		char hr_msg[20];
		sprintf(hr_msg, "PPG: HR: %d BPM",
				metric->heart_rate[metric->num_metric - 1]);
		ssd1306_SetCursor(0, 0);
		ssd1306_WriteString(hr_msg, Font_7x10, White);
		ssd1306_UpdateScreen(&hi2c3);
	}

	if (metric->heart_rate[metric->num_metric] >= 86) {
		sprintf(msg, "ALERT - excessively high HR.\n\r");
		HAL_UART_Transmit_DMA(&huart2, (uint8_t*) msg, strlen(msg));
	}
}

void high_pass_filter(Signal *signal, float alpha) {
	signal->filtered_values[0] = signal->values[0];
	if (signal->num_values > 3) {
		signal->filtered_values[signal->num_values] = alpha
				* (signal->filtered_values[signal->num_values - 1]
						+ signal->values[signal->num_values]
						- signal->values[signal->num_values - 1]);
	}
}

void low_pass_filter(Signal *signal, float alpha) {
	signal->filtered_values[0] = signal->values[0];
	if (signal->num_values > 3) {
		signal->filtered_values[signal->num_values] = alpha
				* signal->values[signal->num_values]
				+ (1 - alpha) * signal->filtered_values[signal->num_values - 1];
	}
}

void moving_average_filter(Signal *ppg, int window_size) {
	float sum = 0.0;
	if (ppg->num_values < window_size) {
		ppg->filtered_values[ppg->num_values] = ppg->values[ppg->num_values];
		return;
	}
	for (int i = ppg->num_values - window_size; i <= ppg->num_values; i++) {
		sum += ppg->values[i];
	}
	ppg->filtered_values[ppg->num_values] = (sum) / window_size;
}

void filter_ppg_signal(Signal *ppg) {
	if (ppg->num_values > 0) {
		moving_average_filter(ppg, 5);
		high_pass_filter(ppg, 0.2);
		low_pass_filter(ppg, 0.95);
	} else {
		ppg->filtered_values[ppg->num_values] = ppg->values[ppg->num_values];

	}

}

void filter_ecg_signal(Signal *ecg) {
	ecg->filtered_values[ecg->num_values] = ecg->values[ecg->num_values];

}

float calculate_mean(Signal *signal) {
	if (signal->num_values < 2)
		return 0;
	float sum = 0;
	for (int i = 0; i <= signal->num_values; i++) {
		sum += signal->values[i];
	}
	return sum / signal->num_values;
}

float calculate_filtered_mean(Signal *signal) {
	if (signal->num_values < 30)
		return 0;
	float sum = 0;
	int count = 0;
	for (int i = signal->num_values - 30; i <= signal->num_values; i++) {
		sum += signal->filtered_values[i];
		count++;
	}
	return sum / count;
}

float calculate_variance(Signal *signal) {
	if (signal->num_values < 2)
		return 0.0;

	float sum = 0.0;
	for (int i = 0; i <= signal->num_values; i++) {
		sum += (signal->values[i] - signal->average_value)
				* (signal->values[i] - signal->average_value);
	}
	return sum / signal->num_values;
}

float calculate_std_dev(Signal *signal) {
    float variance = calculate_variance(signal);
    return sqrt(variance);
}

int check_signal(Signal *signal) {

	if (signal->values[signal->num_values] < 1000)
		return 0;
	if (signal->values[signal->num_values] > 3300)
		return 0;


	return 1;
}

int detect_peaks(Signal *signal) {
	free(signal->peaks);
	signal->peaks = (int*) malloc(MAX_VALUES / 5 * sizeof(int));
	if (signal->num_values <= 2)
		return 0;

	int count = 0;

	for (int i = 1; i < signal->num_values - 1; i++) {
		if (signal->filtered_values[i] > signal->filtered_values[i - 1]
				&& signal->filtered_values[i] > signal->filtered_values[i + 1]
				&& signal->filtered_values[i] > 1.25 * signal->average_value) {
			if (count == 0 || (i - 1 != signal->peaks[count - 1])) {
				signal->peaks[count] = i;
				count++;
				i += 20;
			}
		}

	}
	if (count > 0)
		signal->num_peaks = count;
	return signal->num_peaks * 60 / signal->window_sampling;
}

float calculate_hrv(int *peaks, int num_peaks) {
	if (num_peaks <= 5)
		return 0.1;

	float intervals[num_peaks - 1];
	for (int i = 1; i < num_peaks; i++) {
		intervals[i - 1] = peaks[i] - peaks[i - 1];
	}

	float sum = 0;
	for (int i = 0; i < num_peaks - 1; i++) {
		sum += intervals[i];
	}
	float mean = sum / (num_peaks - 1);

	float variance = 0;
	for (int i = 0; i < num_peaks - 1; i++) {
		variance += (intervals[i] - mean) * (intervals[i] - mean);
	}
	variance /= (num_peaks - 1);

	float hrv = sqrt(variance);

	return hrv;
}

void process_data(float *buffer, Graph *graph, uint8_t currentMode,
		Signal *signal) {
	// Esegui il processamento del buffer
	for (int i = 0; i < PLOT_INTERVAL; i++) {
		add_value(graph, buffer[i]);

	}

	if (currentMode == MODE_WAVEFORM) {
		if (strcmp(signal->signal_name, "PPG") == 0) {
			draw_graph(graph, &hi2c3, 0, 10, 128, 26, signal->max_value,
					signal->min_value); // Grafico PPG in alto
		} else if (strcmp(signal->signal_name, "ECG") == 0) {
			draw_graph(graph, &hi2c3, 0, 45, 128, 18, signal->max_value,
					signal->min_value); // Grafico ECG in basso
		}

		ssd1306_UpdateScreen(&hi2c3);
	}
}

void display_systolic_diastolic(Signal *ppg) {
	int start = -1, end = -1, last = -1;

	for (int i = 1; i < ppg->num_values - 1; i++) {
		if (ppg->filtered_values[i] <= ppg->filtered_values[i - 1]
				&& ppg->filtered_values[i] <= ppg->filtered_values[i + 1]
				&& ppg->filtered_values[i] < calculate_filtered_mean(ppg)) {
			start = i;
			break;
		}
	}

	for (int i = start + 1; i < ppg->num_values - 1; i++) {
		if (ppg->filtered_values[i] >= ppg->filtered_values[i - 1]
				&& ppg->filtered_values[i] >= ppg->filtered_values[i + 1]
				&& ppg->filtered_values[i] > calculate_filtered_mean(ppg)) {
			end = i;
			break;
		}
	}

	for (int i = end + 10; i < ppg->num_values - 1; i++) {
		if (ppg->filtered_values[i] <= ppg->filtered_values[i - 1]
				&& ppg->filtered_values[i] <= ppg->filtered_values[i + 1]
				&& ppg->filtered_values[i] < calculate_filtered_mean(ppg)) {
			last = i;
			break;
		}
	}

	if (start != -1 && end != -1 && last != -1) {
		int sampling;
		if (ppg->window_sampling != 0)
			sampling = ppg->sampling / ppg->window_sampling;
		else
			sampling = ppg->sampling;
		float systolic_time = (end - start) * (1.0 / sampling); // Durata sistolica
		float diastolic_time = (last - end) * (1.0 / sampling); // Durata diastolica

		char systolic_msg[30], diastolic_msg[30];
		ssd1306_FillRectangle(0, 0, 128, 29, Black);
		sprintf(systolic_msg, "SysT: %.4f s", systolic_time);
		sprintf(diastolic_msg, "DiaT: %.4f s", diastolic_time);

		ssd1306_SetCursor(0, 0);
		ssd1306_WriteString(systolic_msg, Font_7x10, White);
		ssd1306_SetCursor(0, 10);
		ssd1306_WriteString(diastolic_msg, Font_7x10, White);
		ssd1306_UpdateScreen(&hi2c3);
	}
}

void display_pulse_arrival_time(Signal *ecg, Signal *ppg) {
	int ecg_peak = -1, ppg_peak = -1;

	for (int i = 1; i < ecg->num_values - 1; i++) {
		if (ecg->filtered_values[i] >= ecg->filtered_values[i - 1]
				&& ecg->filtered_values[i] >= ecg->filtered_values[i + 1]) {
			ecg_peak = i;
			break;
		}
	}
	for (int i = 1; i < ppg->num_values - 1; i++) {
		if (ppg->filtered_values[i] >= ppg->filtered_values[i - 1]
				&& ppg->filtered_values[i] >= ppg->filtered_values[i + 1]
				&& i > ecg_peak) {
			ppg_peak = i;
			break;
		}
	}
	if (ecg_peak != -1 && ppg_peak != -1) {
		int sampling = ppg->sampling / ppg->window_sampling;

		float pat = abs(ppg_peak - ecg_peak) * (1.0 / sampling);

		char pat_msg[30];
		sprintf(pat_msg, "PAT: %.2fms", pat * 1000);

		ssd1306_SetCursor(0, 20);
		ssd1306_WriteString(pat_msg, Font_7x10, White);
		ssd1306_UpdateScreen(&hi2c3);
	}
}

void update_hr_hrv_graphs(Graph *hr_graph, Graph *hrv_graph, int new_hr,
		float new_hrv) {
	char msg[50];
	add_value(hr_graph, new_hr);
	add_value(hrv_graph, new_hrv);
	ssd1306_FillRectangle(0, 30, 128, 40, Black);
	sprintf(msg, "HR");
	ssd1306_SetCursor(0, 30);
	ssd1306_WriteString(msg, Font_7x10, White);
	draw_graph(hr_graph, &hi2c3, 0, 40, 128, 24, 0, 150);

	/*
	ssd1306_SetCursor(0, 30);
	sprintf(msg, "HRV");
	ssd1306_WriteString(msg, Font_7x10, White);
	draw_graph(hrv_graph, &hi2c3, 0, 40, 128, 10, 0, 150);
	*/

	ssd1306_UpdateScreen(&hi2c3);
}
