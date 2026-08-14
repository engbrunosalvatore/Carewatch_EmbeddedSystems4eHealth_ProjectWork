

#ifndef INC_MODEMANAGER_H_
#define INC_MODEMANAGER_H_

#include <stdint.h>

#define MODE_HOME 0
#define MODE_WAVEFORM 1
#define MODE_ADVANCED 2

void initMode();
void switchMode(uint8_t Mode);
void homeMode();
void waveformMode();
void advancedMode();
#endif /* INC_MODEMANAGER_H_ */
