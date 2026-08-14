

#ifndef INC_GRAPH_H_
#define INC_GRAPH_H_


#include "ssd1306.h"

#define MAX_POINTS 128

typedef struct {
    float *values;
    int num_points;
} Graph;

void init_graph(Graph *graph);
void add_value(Graph *graph, float value);
void draw_graph(Graph *graph, I2C_HandleTypeDef *hi2c, uint8_t x, uint8_t y, uint8_t width, uint8_t height, float min, float max);


#endif /* INC_GRAPH_H_ */
