# MQTT Configuration

## MQTT Broker
- Broker: broker.emqx.io
- Port: 1883
- Protocol: MQTT

## Topic
- Topic: smartsecurity/data

## Data Format
The ESP32 publishes sensor and actuator information in JSON format.

Example payload:

```json
{
  "asap": 120,
  "api": 3000,
  "status": "AMAN",
  "pompa": 0,
  "servo_sensor": 90,
  "servo_selang": 90
}
```

## Monitoring Data
- Smoke sensor reading
- Flame sensor reading
- Security status
- Water pump status
- Servo sensor position
- Servo hose position
