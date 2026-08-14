# CareWatch — Embedded Systems for E-Health Project Work

> **Wearable STM32-based embedded system for real-time ECG/PPG acquisition, cardiovascular signal processing, and on-device visualization.**

CareWatch is a wearable embedded-system prototype developed as the final project for the **Embedded Systems for E-Health** course within the **M.S. in Information Engineering for Digital Medicine** at the **University of Salerno**.

The project integrates physiological sensing, real-time embedded firmware, biosignal processing, and a compact on-device user interface into a smartwatch prototype. The firmware acquires **ECG** and **PPG** signals, processes them directly on an STM32 microcontroller, derives cardiovascular metrics such as **heart rate (HR)**, **heart-rate variability (HRV)**, and **Pulse Arrival Time (PAT)**, and visualizes both waveforms and derived measurements on an OLED display.

The project was developed by a **4-member team**, with **Salvatore Bruno serving as Team Lead**.

---

## Project Recognition

- **Best Project** — Embedded Systems for E-Health course.
- Selected for presentation at **STMicroelectronics Technology Day 2024**.
- Selected again for presentation in the upgraded thesis version CareWatch AI at **STMicroelectronics Technology Day 2025**.

These selections provided the opportunity to present the prototype and its embedded-system design in an industry-oriented setting.

---

## System Overview

CareWatch was designed as an end-to-end wearable monitoring prototype:

```mermaid
flowchart LR
    ECG[ECG Sensor] --> ADC[STM32 ADC]
    PPG[PPG Sensor] --> ADC

    ADC --> DMA[DMA Acquisition]
    DMA --> BUF[Double Buffering]

    BUF --> PROC[Embedded Signal Processing]

    PROC --> FILTER[PPG Filtering]
    PROC --> PEAK[Peak Detection]

    FILTER --> PEAK

    PEAK --> HR[Heart Rate]
    PEAK --> HRV[Heart-Rate Variability]
    PEAK --> PAT[Pulse Arrival Time]

    PROC --> OLED[SSD1306 OLED]
    HR --> OLED
    HRV --> OLED
    PAT --> OLED

    PROC --> UART[UART Logging]
    RTC[External RTC] --> PROC
```

The firmware combines **interrupt-driven acquisition**, **DMA**, **double buffering**, signal validation, filtering, peak detection, derived cardiovascular metrics, and on-device visualization.

---

## Key Features

### Real-Time ECG and PPG Acquisition

- Dual-channel ADC acquisition for ECG and PPG signals.
- DMA-based data transfer to reduce CPU involvement during acquisition.
- Alternating processing of the two biosignal channels.
- Double-buffered signal handling for acquisition and visualization.
- Timestamped measurements using an external real-time clock.

### Embedded Biosignal Processing

The firmware implements an on-device signal-processing pipeline that includes:

- moving-average filtering;
- high-pass filtering;
- low-pass filtering;
- signal-range validation;
- peak detection;
- heart-rate computation;
- HRV estimation from peak-to-peak intervals;
- Pulse Arrival Time estimation from ECG/PPG timing;
- estimation of systolic and diastolic timing from the PPG waveform.

For the PPG signal, the implemented filter chain combines a **5-sample moving average**, a **high-pass stage**, and a **low-pass stage** before downstream analysis.

### Sensor-State Monitoring

The firmware detects invalid or disconnected biosignal inputs and adapts the system state accordingly.

Examples include:

- PPG signal-range validation;
- ECG lead-off monitoring;
- visual sensor-status indication;
- UART diagnostic messages.

### On-Device Visualization

The smartwatch interface uses an **SSD1306 OLED display** to provide:

- ECG waveform visualization;
- PPG waveform visualization;
- heart-rate display;
- HRV display;
- Pulse Arrival Time display;
- systolic/diastolic timing;
- alert/status indicators.

### Multi-Mode Operation

CareWatch implements three operating modes that can be cycled using the device button.

| Mode | Purpose |
|---|---|
| **Home Mode** | Periodic PPG acquisition with HR/HRV computation and status indication |
| **Waveform Mode** | Continuous ECG/PPG acquisition with real-time waveform visualization and cardiovascular metrics |
| **Advanced Mode** | Joint ECG/PPG analysis for HR/HRV trends, systolic/diastolic timing, and Pulse Arrival Time |

---

## Embedded Architecture

The project is implemented in **Embedded C** using the **STM32 HAL** ecosystem.

The target configuration stored in the STM32Cube project uses:

- **Board:** NUCLEO-G474RE
- **MCU:** STM32G474RETx / STM32G4 family
- **System clock:** 170 MHz
- **ADC:** dual-channel biosignal acquisition
- **DMA:** ADC acquisition and UART transmission
- **I2C:** OLED and RTC communication
- **UART:** signal and metric logging
- **Timers:** acquisition/control timing and PWM
- **GPIO / EXTI:** user input and sensor-state handling

---

## Firmware Design

The application separates acquisition, signal processing, visualization, and mode management into dedicated modules.

```text
Progetto_co/
├── Core/
│   ├── Inc/
│   │   ├── DataStructure.h
│   │   ├── ModeManager.h
│   │   ├── graph.h
│   │   ├── ssd1306.h
│   │   ├── ds3231.h
│   │   └── ...
│   │
│   └── Src/
│       ├── main.c
│       ├── DataStructure.c
│       ├── ModeManager.c
│       ├── graph.c
│       ├── ssd1306.c
│       ├── ds3231.c
│       └── ...
│
├── Drivers/
│   ├── CMSIS/
│   └── STM32G4xx_HAL_Driver/
│
├── Progetto_co.ioc
├── STM32G474RETX_FLASH.ld
└── STM32G474RETX_RAM.ld
```

### Main Modules

#### `main.c`

Responsible for:

- MCU and peripheral initialization;
- ADC/DMA acquisition;
- timer callbacks;
- mode switching;
- button debouncing;
- sensor-disconnection handling;
- double-buffer management;
- UART logging;
- coordination between acquisition and signal-processing modules.

#### `DataStructure.c / DataStructure.h`

Implements the signal and cardiovascular-metric data structures together with the main processing algorithms:

- signal storage;
- dynamic buffer management;
- PPG filtering;
- ECG handling;
- signal validation;
- peak detection;
- heart-rate computation;
- HRV computation;
- Pulse Arrival Time;
- systolic/diastolic timing;
- graph-data preparation.

#### `ModeManager.c / ModeManager.h`

Implements the three user-facing operating modes:

```c
#define MODE_HOME      0
#define MODE_WAVEFORM  1
#define MODE_ADVANCED  2
```

#### `graph.c / graph.h`

Handles the preparation and rendering of real-time signal graphs.

#### `ssd1306.c / ssd1306.h`

Provides the OLED display interface used for waveforms, measurements, and status information.

---

## Acquisition and Processing Flow

The firmware follows an event-driven workflow based on STM32 HAL callbacks.

### 1. Acquisition

ECG and PPG channels are acquired through the STM32 ADC with DMA.

### 2. Validation

Incoming values are checked before being accepted into the processing pipeline. The firmware also tracks persistent invalid readings to detect disconnected sensors.

### 3. Filtering

PPG samples are processed using:

```text
Raw PPG
   |
   v
Moving Average
   |
   v
High-Pass Filter
   |
   v
Low-Pass Filter
   |
   v
Filtered PPG
```

### 4. Double Buffering

Acquisition buffers are swapped when a processing interval is complete, allowing a filled buffer to be processed while new samples continue to populate the active buffer.

### 5. Feature Extraction

Peak detection is applied to the filtered signal to derive cardiovascular metrics.

### 6. Visualization and Logging

Results are displayed on the smartwatch OLED and can also be transmitted over UART for external inspection and debugging.

---

## Cardiovascular Metrics

### Heart Rate

Heart rate is estimated from detected biosignal peaks over the active sampling window.

### Heart-Rate Variability

HRV is derived from the variability of consecutive peak intervals.

### Pulse Arrival Time

PAT is estimated by identifying an ECG peak and the subsequent PPG peak and converting the sample displacement into a temporal interval.

This provides a basis for exploring timing relationships between cardiac electrical activity and peripheral pulse propagation.

### Systolic / Diastolic Timing

The advanced processing mode identifies characteristic extrema in the PPG waveform and estimates the relative durations of systolic and diastolic phases.

---

## Hardware Prototype

The project was integrated into a wearable smartwatch prototype comprising:

- **STM32 NUCLEO-G474RE**
- ECG sensing circuitry
- PPG sensing circuitry
- **SSD1306 OLED display**
- external RTC module
- user button and status indicators
- custom **3D-printed smartwatch enclosure**

> The repository focuses primarily on the embedded firmware. Hardware-specific components may vary between prototype revisions.

---

## Technologies

### Embedded

- C
- STM32CubeIDE
- STM32CubeMX
- STM32 HAL
- CMSIS

### Microcontroller & Interfaces

- STM32G474RE
- ADC
- DMA
- I2C
- UART
- PWM
- GPIO
- External interrupts
- Hardware timers

### Signal Processing

- ECG
- PPG
- Moving-average filtering
- High-pass filtering
- Low-pass filtering
- Peak detection
- Heart-rate estimation
- HRV estimation
- Pulse Arrival Time

---

## Getting Started

### Requirements

To open and build the project, install:

- **STM32CubeIDE**
- STM32CubeG4 firmware support
- an ST-LINK-compatible connection to the target board

The STM32Cube configuration included in the repository identifies the project as targeting:

```text
NUCLEO-G474RE
STM32G474RETx
```

### Import the Project

In STM32CubeIDE:

1. Select **File → Import**.
2. Choose **Existing Projects into Workspace**.
3. Select the `Progetto_co` directory.
4. Import the project.
5. Verify the MCU and peripheral configuration through `Progetto_co.ioc`.

### Build

Use:

```text
Project → Build Project
```

Build artifacts are intentionally excluded from version control through `.gitignore`.

### Flash

Connect the NUCLEO-G474RE board through ST-LINK and use:

```text
Run → Run
```

or:

```text
Run → Debug
```

depending on the desired workflow.

---

## Repository Hygiene

Generated STM32CubeIDE build artifacts such as the following should not be committed:

```text
Debug/
Release/
*.o
*.d
*.elf
*.map
*.list
```

Operating-system-generated files such as `desktop.ini` are also excluded.

The STM32Cube project metadata, `.ioc` configuration, source code, linker scripts, CMSIS files, and HAL drivers are retained so that the project can be reopened and rebuilt.

---

## Team and Role

This project was developed by a **4-member team** as part of the Embedded Systems for E-Health course.

**Salvatore Bruno — Team Lead**

Responsibilities included coordination of the project and technical contribution to the end-to-end embedded-system development, including firmware, hardware/software integration, biosignal acquisition, signal processing, and system validation.

> Individual source files may contain their original author headers. Those attributions are intentionally preserved.

---

## Academic Context

| | |
|---|---|
| **Project** | CareWatch |
| **Course** | Embedded Systems for E-Health |
| **Degree** | M.S. in Information Engineering for Digital Medicine |
| **University** | University of Salerno |
| **Project period** | May 2024 – June 2024 |
| **Team size** | 4 |
| **Role** | Team Lead |

---

## Project Evolution

This repository documents the **first CareWatch prototype** developed for the Embedded Systems for E-Health course.

The experience gained from integrating wearable sensors, embedded signal processing, and constrained hardware later provided a foundation for subsequent work on AI-assisted wearable systems and non-invasive physiological monitoring.

---

## Medical Disclaimer

CareWatch is an **academic engineering prototype**.

It is **not a certified medical device** and must not be used for diagnosis, treatment, clinical decision-making, or patient monitoring in place of validated medical equipment.

---

## Third-Party Code and Licensing

The repository contains STM32-generated code, HAL/CMSIS components, and other source files that retain their original copyright and license notices.

No additional repository-wide license is implied unless explicitly provided in a root `LICENSE` file.

---

## Author

**Salvatore Bruno**  
Computer Engineer · Ph.D. Candidate in Computer Engineering  
University of Salerno

GitHub: [engbrunosalvatore](https://github.com/engbrunosalvatore)
