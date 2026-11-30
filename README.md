::: {align="center"}
# AeroMist

### 🌿 Smart Environmental Monitoring & Automatic Irrigation System

**ESP32-based environmental monitoring and threshold-controlled pump
prototype**
:::

------------------------------------------------------------------------

## 📌 Project Overview

**AeroMist** is an ESP32-based prototype that monitors temperature,
relative humidity, and optical dust-sensor output. It uses configurable
thresholds to control a relay-driven motor/pump automatically.

The current firmware uses a DHT11 sensor and a Sharp GP2Y1010AU0F
optical dust sensor. The dust value displayed by the firmware is a raw
ADC average, not a calibrated PM2.5 concentration.

> **Current scope:** The documented hardware and firmware do not include
> a soil-moisture sensor. The present automatic control is based on
> temperature and dust readings, not soil moisture.

------------------------------------------------------------------------

## ✨ Key Features

-   **Temperature monitoring:** DHT11 temperature readings.
-   **Humidity monitoring:** DHT11 relative-humidity readings.
-   **Optical dust sensing:** Analogue output sampling from the Sharp
    GP2Y1010AU0F.
-   **Automatic relay control:** Relay 2 is controlled by temperature
    and dust thresholds.
-   **Hysteresis:** Separate ON and OFF thresholds help prevent rapid
    relay switching.
-   **Serial commands:** Manual pump ON/OFF and return to automatic
    mode.
-   **Simple serial output:** Temperature, humidity, dust raw ADC
    average, and threshold band.

------------------------------------------------------------------------

## 🏛️ System Architecture

``` mermaid
flowchart TD
    A[DHT11] -->|Temperature and humidity| B[ESP32]
    C[Sharp GP2Y1010AU0F] -->|Analogue output through divider| B
    B -->|GPIO25| D[BC547B transistor]
    D -->|LED switching| C
    B -->|GPIO27| E[2-channel relay module]
    E -->|Relay 2 contacts| F[5V motor / pump]
```

The ESP32 reads the sensors and evaluates the automatic thresholds.
GPIO27 controls Relay 2. The BC547B transistor switches the dust
sensor's internal LED; it does not control the motor.

------------------------------------------------------------------------

## 🔌 Hardware Requirements

  Component                               Purpose
  --------------------------------------- --------------------------------------
  ESP32 DevKit V1 (ESP32-WROOM-32)        Main controller
  DHT11 module                            Temperature and humidity
  Sharp GP2Y1010AU0F                      Optical dust sensing
  BC547B transistor                       Dust sensor LED switching
  HL-52S V1.0 2-channel 5V relay module   Motor/pump switching
  5V DC motor/pump                        Prototype output load
  150Ω resistor                           Sharp sensor LED supply circuit
  1kΩ resistors                           Transistor base and analogue divider
  220µF capacitor                         Sharp sensor supply decoupling
  Jumper wires and USB cable              Connections and programming

------------------------------------------------------------------------

## 🧷 Pin Connections

### ESP32 pin map

  -----------------------------------------------------------------------
  ESP32 pin               Connected component     Function
  ----------------------- ----------------------- -----------------------
  GPIO4 (D4)              DHT11 DATA              Temperature/humidity
                                                  data

  GPIO25 (D25)            1kΩ resistor → BC547B   Sharp sensor LED
                          base                    control

  GPIO34 (D34)            Sharp sensor Vo through Analogue dust reading
                          1kΩ/1kΩ divider         

  GPIO27 (D27)            Relay module IN2        Relay 2 control

  VIN                     Relay module VCC (5V)   Relay module supply
                                                  when USB-powered

  GND                     Common circuit ground   Ground reference
  -----------------------------------------------------------------------

Relay channel 1 (IN1) is currently unused.

### DHT11 wiring used in this build

  Lead as identified during this build   ESP32 connection
  -------------------------------------- ------------------
  DATA (black wire)                      GPIO4
  Supply lead (purple wire)              3V3
  Ground lead (red wire)                 GND

Wire colours are specific to the module and wiring used in this build;
they are not a universal DHT11 standard. Confirm the module's pin labels
before rewiring.

### Sharp GP2Y1010AU0F wiring used in this build

  -----------------------------------------------------------------------
  Sensor pin              Harness colour          Connection/function
  ----------------------- ----------------------- -----------------------
  Pin 1                   Blue                    V-LED through 150Ω
                                                  resistor to 5V

  Pin 2                   Green                   LED-GND

  Pin 3                   White                   LED control, switched
                                                  by BC547B collector

  Pin 4                   Yellow                  Sensor ground (S-GND)

  Pin 5                   Black                   Analogue output (Vo),
                                                  through 1kΩ/1kΩ divider
                                                  to GPIO34

  Pin 6                   Red                     Sensor VCC to 5V
  -----------------------------------------------------------------------

BC547B emitter connects to GND. Its base connects to GPIO25 through a
1kΩ resistor. Verify the transistor's physical pinout against its
manufacturer datasheet; TO-92 pin order can vary by manufacturer.

A 220µF capacitor is used across the sensor supply rails. Observe
polarity: capacitor positive to 5V and negative to GND.

> **Wiring caution:** Verify connector orientation and pin numbering
> against the Sharp datasheet before applying power. Do not rely on wire
> colours alone.

### 2-channel relay module

  -----------------------------------------------------------------------
  Relay terminal                      Connection
  ----------------------------------- -----------------------------------
  VCC                                 ESP32 VIN / 5V

  JD-VCC                              Keep the VCC--JD-VCC jumper
                                      installed for the current
                                      shared-supply arrangement

  GND                                 ESP32 GND

  IN2                                 ESP32 GPIO27

  IN1                                 Not connected
  -----------------------------------------------------------------------

With the JD-VCC jumper installed, VCC and JD-VCC share the module's
supply. Do not connect JD-VCC to an ESP32 GPIO. The firmware assumes an
active-low relay input based on the earlier relay test; verify the
module's behaviour before connecting a motor.

### Motor/pump relay contacts

For a load that should be OFF while the relay is inactive, the intended
contact path is:

-   Suitable 5V supply positive → Relay 2 COM
-   Relay 2 NO → Motor positive (red)
-   Motor negative (black) → Supply ground

Use the labels printed on the relay board to identify COM and NO; do not
assume terminal order from physical position.

**Power warning:** Do not assume ESP32 VIN/USB 5V can power the motor.
Motor startup/stall current may exceed the USB port, cable, or board
capability. Check the motor's rated and stall current and use a suitably
rated 5V supply. Keep the motor disconnected until the supply and relay
contact ratings have been checked.

------------------------------------------------------------------------

## 🧠 Automatic Control Logic

The current firmware uses these threshold bands:

  Measurement              Relay turns ON when   Relay turns OFF only when
  ---------------------- --------------------- ---------------------------
  Temperature                     Above 30.0°C             28.0°C or below
  Dust raw ADC average               Above 300                290 or below

-   Relay 2 turns ON if temperature is above 30.0°C **OR** dust raw ADC
    average is above 300.
-   Relay 2 turns OFF only when temperature is 28.0°C or below **AND**
    dust raw ADC average is 290 or below.
-   Between the ON and OFF thresholds, the previous relay state is
    maintained. This is hysteresis.

The displayed dust value is the average raw ADC count from GPIO34. It is
not PM2.5 in µg/m³; calibration and a validated conversion method would
be needed for that.

------------------------------------------------------------------------

## 🚀 Getting Started

### Prerequisites

-   Arduino IDE
-   ESP32 board support installed in Arduino IDE
-   ESP32 DevKit V1 and USB cable
-   Adafruit DHT sensor library
-   Adafruit Unified Sensor library

### 1. Install libraries

In Arduino IDE Library Manager, install: - **DHT sensor library by
Adafruit** - **Adafruit Unified Sensor**

### 2. Select board and port

1.  Connect the ESP32 to the computer using USB.
2.  Select **ESP32 Dev Module** (or the matching entry for your ESP32
    DevKit V1).
3.  Select the serial port assigned to the ESP32.

### 3. Open the firmware

Open `AeroMist_ESP32_Firmware_V4_2_Thresholds.ino` in Arduino IDE.

### 4. Upload and monitor

1.  Confirm sensor and relay wiring.
2.  Keep the motor/pump disconnected during initial firmware and relay
    testing.
3.  Set Serial Monitor to **115200 baud**.
4.  Upload the sketch.
5.  Open Serial Monitor to view readings.

------------------------------------------------------------------------

## 📟 Serial Monitor Output

Example format:

``` text
AeroMist V4.2 started - automatic mode
Output: Temp, Humidity, Dust, TH

Temp: 29.4 C
Humidity: 45.0 %
Dust: 295.2
TH: Temp 28-30 C OR Dust 290-300 (raw ADC)
```

The firmware prints temperature, humidity, dust raw ADC average, and the
configured threshold bands. It does not print JSON or calibrated PM2.5
values.

------------------------------------------------------------------------

## ⌨️ Serial Commands

Enter a command in Arduino IDE Serial Monitor and send it with a
newline:

  Command      Action
  ------------ ---------------------------------------------
  `PUMP_ON`    Turns Relay 2 ON and selects manual mode
  `PUMP_OFF`   Turns Relay 2 OFF and selects manual mode
  `AUTO`       Returns control to automatic threshold mode

The relay is commanded OFF during startup. The relay input is configured
using an active-low assumption.

------------------------------------------------------------------------

## 🛠️ Tech Stack

  -----------------------------------------------------------------------
  Area                    Technology              Purpose
  ----------------------- ----------------------- -----------------------
  Microcontroller         ESP32-WROOM-32 / ESP32  Sensor reading and
                          DevKit V1               control

  Firmware                Arduino C++             Embedded application

  Temperature/humidity    DHT11                   Environmental
                                                  measurements

  Dust sensing            Sharp GP2Y1010AU0F      Optical dust sensor
                                                  output

  LED switching           BC547B transistor       Controls sensor LED
                                                  timing

  Actuator switching      2-channel 5V relay      Switches motor/pump
                          module                  load

  Development             Arduino IDE             Compile and upload
                                                  firmware
  -----------------------------------------------------------------------

------------------------------------------------------------------------

## ⚠️ Safety and Limitations

-   Disconnect USB power before changing wiring.
-   Check sensor pin numbering and transistor pinout before powering the
    circuit.
-   Never apply 5V directly to ESP32 GPIO34. Verify the divider output
    remains within the ESP32 ADC input range.
-   Confirm relay input polarity and contact terminal labels before
    connecting a load.
-   A relay is a switch; it does not provide regulated power to the
    motor.
-   Check motor startup/stall current, relay contact rating, wiring, and
    power-supply capacity before operating the motor.
-   Do not power a motor from ESP32 VIN merely because the board is
    connected to USB.
-   Dust readings are raw ADC counts, not calibrated PM2.5 measurements.
-   The currently documented hardware does not include a soil-moisture
    sensor.

------------------------------------------------------------------------

## 🔍 Troubleshooting

  -----------------------------------------------------------------------
  Issue                               Checks
  ----------------------------------- -----------------------------------
  DHT11 shows sensor error            Check DATA on GPIO4, 3V3/GND
                                      wiring, and library installation

  Dust reading is missing or stuck    Check Sharp sensor supply, common
                                      ground, Vo divider, GPIO34, and
                                      transistor circuit

  Relay does not switch               Check IN2-to-GPIO27 wiring,
                                      VCC/GND, JD-VCC jumper, and
                                      active-low behaviour

  Motor starts immediately            Disconnect motor power; check
                                      COM/NO terminal selection, relay
                                      state at boot, and control wiring

  Serial output is unreadable         Set Serial Monitor to 115200 baud

  Motor causes ESP32 resets           Stop testing; verify motor startup
                                      current and use an appropriately
                                      rated separate supply
  -----------------------------------------------------------------------

------------------------------------------------------------------------

## 📁 Suggested Project Structure

``` text
AeroMist/
├── README.md
└── AeroMist_ESP32_Firmware_V4_2_Thresholds.ino
```

Add wiring diagrams, photographs, calibration records, and future
firmware versions as the project develops.

------------------------------------------------------------------------

## 📄 License

No license has been specified for this project yet. Add a `LICENSE` file
and update this section when a license is selected.
