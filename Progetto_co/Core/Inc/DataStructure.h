

#ifndef INC_DATASTRUCTURE_H_
#define INC_DATASTRUCTURE_H_

#include "ds3231.h"
#include "graph.h"

#define MAX_VALUES 2000
#define SIGNAL_NAME_MAX_LENGTH 5
#define PLOT_INTERVAL 10



typedef struct{
	float *values;
	float *filtered_values;
	Date_Time measurement_time[MAX_VALUES] ;
	int num_values;
	float min_value;
	float max_value;
	float average_value;
	int *peaks;
	int num_peaks;
	int count_bad_sensor;
	char signal_name[SIGNAL_NAME_MAX_LENGTH];
	int sampling;
	int window_sampling;
	int disconnected_flag;
}Signal;

typedef struct {
    int *heart_rate;
    float *hrv;
	Date_Time *measurement_time;
	int num_metric;
} HeartMetrics;


void init_HeartMetrics(HeartMetrics *metric);
void init_signal(Signal *signal, float min_value, float max_value, const char *signal_name);
void realloc_values(Signal *signal);
void add_signal_values(Signal *signal, float value);
void add_heart_metrics(HeartMetrics *metric,  Signal *s);
int get_num_values(Signal *signal);
void process_data(float *buffer, Graph *graph, uint8_t currentMode, Signal *signal) ;

float calculate_mean(Signal *signal);
float calculate_filtered_mean(Signal *signal);
float calculate_variance(Signal *signal);
float calculate_std_dev(Signal *signal);

void filter_ppg_signal(Signal *ppg);
void filter_ecg_signal(Signal *ecg);
void moving_average_filter(Signal *ppg,int window_size);
void low_pass_filter(Signal *signal, float alpha);
void high_pass_filter(Signal *signal, float alpha);


int check_signal(Signal *signal) ;

int detect_peaks(Signal *signal);
int calculate_heart_rate(int *peaks, int num_peaks) ;
float calculate_hrv(int *peaks, int num_peaks);

void display_systolic_diastolic(Signal *ppg);
void display_pulse_arrival_time(Signal *ecg, Signal *ppg);
void display_heart_rate(float heart_rate, int x, int y);
void update_hr_hrv_graphs( Graph *hr_graph, Graph *hrv_graph, int new_hr, float new_hrv);
#endif /* INC_DATASTRUCTURE_H_ */
