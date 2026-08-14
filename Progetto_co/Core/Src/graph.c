#include "graph.h"
// Dichiarazione esterna per il buffer SSD1306
extern uint8_t SSD1306_Buffer[];

void init_graph(Graph *graph) {
    graph->num_points = 0;
    graph->values=(float*) malloc(MAX_POINTS * sizeof(float));
}

void add_value(Graph *graph, float value) {
    if (graph->num_points < MAX_POINTS) {
        graph->values[graph->num_points] = value;
        graph->num_points++;
    } else {
        for (int i = 1; i < MAX_POINTS; i++) {
            graph->values[i - 1] = graph->values[i];
        }
        graph->values[MAX_POINTS - 1] = value;
    }
}

void draw_graph(Graph *graph, I2C_HandleTypeDef *hi2c,  uint8_t x, uint8_t y, uint8_t width, uint8_t height, float min, float max) {
    float max_value = 0; // Impostiamo un valore iniziale molto basso
    float min_value = 4095;  // Impostiamo un valore iniziale molto alto

    // Trova il valore massimo e minimo per scalare l'onda
    for (int i = 0; i < graph->num_points; i++) {
        if (graph->values[i] > max_value) {
            max_value = graph->values[i];
        }
        if (graph->values[i] < min_value) {
            min_value = graph->values[i];
        }
    }


    // Aggiustiamo i valori per migliorare la visualizzazione dei picchi
    float range = max_value - min_value;
    max_value += range * 0.1; // Aggiungiamo il 10% al massimo
    min_value -= range * 0.1; // Sottraiamo il 10% al minimo

    // Pulisce l'area del grafico e disegna il grafico in un unico ciclo
    for (int i = 0; i < width * height; i++) {
        int row = i / width;
        int col = i % width;
        ssd1306_DrawPixel(x + col, y + row, Black);
    }

    // Calcola e plotta i punti
    for (int i = 0; i < graph->num_points - 1; i++) {
        int x1 = x + (i * width) / (graph->num_points - 1);
        int y1 = y + height - ((graph->values[i] - min_value) * height) / (max_value - min_value);
        int x2 = x + ((i + 1) * width) / (graph->num_points - 1);
        int y2 = y + height - ((graph->values[i + 1] - min_value) * height) / (max_value - min_value);
        ssd1306_DrawLine(x1, y1, x2, y2, White);
    }

    // Aggiorna solo l'area specifica del grafico
    for (int i = 0; i < height / 8; i++) {
        ssd1306_WriteCommand(hi2c, 0xB0 + (y / 8) + i);  // Set page address
        ssd1306_WriteCommand(hi2c, 0x00 + (x & 0x0F));   // Set lower column address
        ssd1306_WriteCommand(hi2c, 0x10 + (x >> 4));     // Set higher column address

        HAL_I2C_Mem_Write(hi2c, SSD1306_I2C_ADDR, 0x40, 1, &SSD1306_Buffer[(y / 8 + i) * SSD1306_WIDTH + x], width, 100);
    }
}

