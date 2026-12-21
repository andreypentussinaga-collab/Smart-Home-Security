# Hardware Pin Configuration

## Microcontroller
ESP32 Development Board

## Sensor
| Component | ESP32 GPIO |
|---|---|
| MQ-2 Analog Output | GPIO 34 |
| Flame Sensor Analog Output | GPIO 35 |

## Actuators
| Component | ESP32 GPIO |
|---|---|
| Servo Sensor Api | GPIO 19 |
| Servo Selang | GPIO 18 |
| Relay Water Pump | GPIO 33 |

## Indicators
| Component | ESP32 GPIO |
|---|---|
| Smoke Buzzer | GPIO 25 |
| Fire Buzzer | GPIO 26 |
| Red LED | GPIO 14 |
| Green LED | GPIO 27 |

## Display
| Component | ESP32 GPIO |
|---|---|
| LCD SDA | GPIO 21 |
| LCD SCL | GPIO 22 |

## Notes
- The water pump is controlled through a relay module.
- The relay configuration in the firmware is active-low.
- The LCD uses I2C communication.
- Sensor thresholds must be calibrated according to actual hardware readings.
