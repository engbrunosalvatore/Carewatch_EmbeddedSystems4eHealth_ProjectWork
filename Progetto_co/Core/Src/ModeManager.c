#include "ModeManager.h"
#include "ssd1306.h"
#include "i2c.h"
#include <stdio.h>
#include "string.h"
#include "graph.h"
#include "DataStructure.h"

extern I2C_HandleTypeDef hi2c3;
extern Graph ppg_graph;
extern Graph ecg_graph;
extern Signal ppg;
extern Signal ecg;

void initMode() {
    homeMode();
}

void switchMode(uint8_t Mode) {
    switch (Mode) {
        case MODE_HOME:
            homeMode();
            break;
        case MODE_WAVEFORM:
            waveformMode();
            break;
        case MODE_ADVANCED:
            advancedMode();
            break;
        default:
            break;
    }
}

void homeMode() {
    ssd1306_Fill(Black);
    ssd1306_SetCursor(10, 0);
    ssd1306_WriteString("Home Mode", Font_7x10, White);
    ssd1306_UpdateScreen(&hi2c3);
}

void waveformMode() {
    ssd1306_Fill(Black);

    ssd1306_SetCursor(0, 0);
    char ppg_hr_msg[30];
    float heart_rate = detect_peaks(&ppg);
    sprintf(ppg_hr_msg, "PPG: HR: %.2f BPM", heart_rate);
    ssd1306_WriteString(ppg_hr_msg, Font_7x10, White);

    draw_graph(&ppg_graph, &hi2c3, 0, 10, 128, 26, ppg.max_value, ppg.min_value);

    ssd1306_SetCursor(0, 37);
    ssd1306_WriteString("ECG:", Font_7x10, White);

    draw_graph(&ecg_graph, &hi2c3, 0, 45, 128, 18,ecg.max_value, ecg.min_value);

    ssd1306_UpdateScreen(&hi2c3);
}

void advancedMode() {
    ssd1306_Fill(Black);


    ssd1306_UpdateScreen(&hi2c3);
}
