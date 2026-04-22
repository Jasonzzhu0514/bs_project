# bs_project

This project is a LoRa-based farmland and environmental data acquisition system built on the STM32F103C8T6. It contains two Keil projects: one transmitter node and one receiver node.

- `bs_project_send`: reads soil sensor data and DHT11 temperature/humidity data, then sends them through a LoRa module
- `bs_project_receive`: receives LoRa data, parses it, and displays the result on an OLED
- `eda_project`: hardware design project files

## Features

The transmitter periodically reads:

- Soil humidity `SRH`
- Soil temperature `ST`
- Soil electrical conductivity `EC`
- Soil pH `PH`
- Ambient temperature `ET`
- Ambient humidity `EH`

The collected values are packed into a text frame and sent through LoRa transparent transmission. The receiver parses the frame with `sscanf` and alternates the data display on the OLED.

Example payload:

```text
SRH:12.3,ST:25.6,EC:45,PH:6.8,ET:26,EH:70
```

## Directory Layout

```text
bs_project
├── bs_project_send       # STM32 transmitter project
├── bs_project_receive    # STM32 receiver project
└── eda_project           # EDA hardware design project
```

### `bs_project_send`

Transmitter-side project. Entry file:

```text
bs_project_send/User/main.c
```

Main flow:

1. Initialize USART1, OLED, LED, USART2, TIM4, DHT11, and LoRa
2. Use TIM4 to periodically send Modbus query commands to the soil sensor through USART2
3. Receive the soil sensor response frame in the USART2 interrupt
4. Read soil humidity, temperature, conductivity, and pH in the main loop
5. Read ambient temperature and humidity from the DHT11
6. Build the LoRa payload string and send it
7. Switch the OLED view between soil data and environment data pages

Common files:

| Path | Description |
| --- | --- |
| `User/main.c` | Main transmitter program |
| `Hardware/usart2.c` | Soil sensor UART communication, baud rate 4800 |
| `Hardware/timer4.c` | Periodic soil sensor query trigger |
| `Hardware/dht11.c` | DHT11 driver |
| `Hardware/lora_app.c` | LoRa initialization, AT configuration, send/receive wrapper |
| `Hardware/usart3.c` | USART3 driver for the LoRa module |
| `Hardware/OLED.c` | Software I2C OLED driver |
| `Hardware/Serial.c` | USART1 debug serial port with `printf` support |
| `Hardware/LED.c` | On-board LED control |
| `Hardware/lowpower.c` | Low-power related code, not used in the current main flow |
| `System/Delay.c` | Delay utilities |
| `Library/` | STM32F10x Standard Peripheral Library |
| `Start/` | Startup and system initialization files |
| `Project.uvprojx` | Keil uVision project file |

### `bs_project_receive`

Receiver-side project. Entry file:

```text
bs_project_receive/User/main.c
```

Main flow:

1. Initialize USART1, OLED, LED, and LoRa
2. Wait for LoRa data on USART3
3. Toggle the LED after a complete frame is received
4. Parse the payload using the format `SRH:%f,ST:%f,EC:%d,PH:%f,ET:%d,EH:%d`
5. Alternate the OLED display between soil data and environment data
6. Output debug logs over USART1

Common files:

| Path | Description |
| --- | --- |
| `User/main.c` | Main receiver program |
| `Hardware/lora_app.c` | LoRa initialization and receive configuration |
| `Hardware/usart3.c` | USART3 driver for the LoRa module |
| `Hardware/timer.c` | USART3 receive timeout detection for frame completion |
| `Hardware/OLED.c` | Software I2C OLED driver |
| `Hardware/Serial.c` | USART1 debug serial port with `printf` support |
| `Hardware/LED.c` | LED toggle on successful reception |
| `System/Delay.c` | Delay utilities |
| `Library/` | STM32F10x Standard Peripheral Library |
| `Start/` | Startup and system initialization files |
| `Project.uvprojx` | Keil uVision project file |

### `eda_project`

Hardware design related files:

- `bs_project.eprj2`: EDA project file

This directory is used for schematic, PCB, and board-level hardware design data.

## Hardware Connections

The following major pin assignments can be identified from the source code:

| Module | Pin / Interface | Description |
| --- | --- | --- |
| USART1 debug port | PA9 TX, PA10 RX | `printf` debug output, 115200 baud |
| Soil sensor | USART2: PA2 TX, PA3 RX | Used by transmitter, 4800 baud |
| LoRa module | USART3: PB10 TX, PB11 RX | LoRa data communication |
| LoRa AUX | PB1 | LoRa status input / interrupt |
| LoRa MD0 | PB0 | LoRa mode control |
| OLED | PB8 SCL, PB9 SDA | Software I2C |
| DHT11 | PA1 | Ambient temperature/humidity input on transmitter |
| LED | PC13 | On-board LED |

## LoRa Parameters

Default LoRa parameters are defined in `Hardware/lora_app.h`. The transmitter and receiver must use the same configuration:

| Parameter | Value |
| --- | --- |
| Address | `LORA_ADDR = 10` |
| Channel | `LORA_CHN = 20` |
| TX power | `20 dBm` |
| Air data rate | `19.2 Kbps` |
| Working mode | Normal mode |
| Transmission mode | Transparent transmission |
| UART baud rate | `9600` |
| UART format | `8N1` |

## Build and Flash

This project uses Keil MDK/uVision.

1. Install Keil MDK and make sure STM32F1 device support is available
2. Open the transmitter project:

```text
bs_project_send/Project.uvprojx
```

3. Open the receiver project:

```text
bs_project_receive/Project.uvprojx
```

4. Build the projects
5. Flash the transmitter and receiver firmware to two STM32F103C8T6 boards
6. Open a serial monitor on USART1 with `115200 8N1`

If you need a HEX output file, enable `Create HEX File` in Keil under `Options for Target`.

## Debug Notes

- The transmitter prints `LoRa Send Start` at boot and periodically outputs collected values and transmitted strings
- The receiver prints `LoRa Receiver Start` at boot and logs both the raw LoRa frame and parsed values after reception
- If the OLED shows `LoRa Error!`, check power, UART wiring, AUX/MD0 pins, and LoRa parameter settings
- If soil data stays at 0 or read failures occur, check USART2 wiring, sensor power, sensor address, and Modbus response frames
- If ambient temperature and humidity remain at 0, check the DHT11 data line on PA1 and its pull-up connection
- If Chinese comments in source files appear garbled, the issue is usually caused by mismatched file encoding in the editor

## Data Flow

```text
Soil sensor --USART2--> Transmitter STM32
DHT11 ------GPIO-----> Transmitter STM32
Transmitter STM32 --USART3--> LoRa module )) wireless (( LoRa module --USART3--> Receiver STM32
Receiver STM32 --I2C-----> OLED
```

## Use Cases

This project is suitable for learning or demonstration of:

- STM32F103 Standard Peripheral Library project structure
- UART interrupt reception
- Modbus sensor data reading
- DHT11 single-wire communication
- LoRa module AT configuration and transparent transmission
- OLED menu or paged display
- Split transmitter/receiver wireless data acquisition systems
