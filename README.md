# MQTT IoT Device Monitor

Command-line program that uses a Mosquitto MQTT broker, receives telemetry data from simulated IoT devices, tracks each device's latest readings, and publishes alerts when sensor values cross thresholds.

## Dependencies

```bash
sudo apt update
sudo apt install build-essential mosquitto mosquitto-clients libmosquitto-dev libcjson-dev python3-full python3-venv
```

## Starting Mosquitto & Simulator

Enable and check the Mosquitto broker:

```bash
sudo systemctl enable --now mosquitto
sudo systemctl status mosquitto
```

Run the Python simulator:

```bash
python3 -m venv venv
source venv/bin/activate
pip install "paho-mqtt>=2.0"
python mqtt_simulator.py
```

## Build

```bash
make
```

To clean object files and binary:

```bash
make clean
```

## Usage

```bash
# Default settings (localhost:1883)
./iot_monitor

# Custom host, port, and log file
./iot_monitor -H 127.0.0.1 -P 1883 -o monitor.log

# Help
./iot_monitor -h
```

## MQTT Topics & Message Format

Subscribes to `iot/devices/+/telemetry`.

Expected telemetry payload:

```json
{
  "device_id": "sensor_01",
  "temperature": 24.5,
  "humidity": 56.2,
  "battery": 85,
  "timestamp": 1794301200
}
```

Publishes alerts to `iot/devices/<device_id>/alert` when thresholds are exceeded:
- `HIGH_TEMPERATURE` (temperature > 30 °C)
- `HIGH_HUMIDITY` (humidity > 80 %)
- `LOW_BATTERY` (battery < 20 %)

Expected alert payload:

```json
{
  "device_id": "sensor_01",
  "alert": "LOW_BATTERY",
  "value": 15,
  "timestamp": 1794301200
}
```

## Testing

Watch published alerts in another terminal:

```bash
mosquitto_sub -h localhost -t 'iot/devices/+/alert' -v
```

Test alerts manually:

```bash
mosquitto_pub -h localhost -t 'iot/devices/test_01/telemetry' -m '{"device_id":"test_01","temperature":35.5,"humidity":88.0,"battery":12,"timestamp":1794301200}'
```

Test malformed and incomplete JSON:

```bash
mosquitto_pub -h localhost -t 'iot/devices/test_01/telemetry' -m '{bad json'
mosquitto_pub -h localhost -t 'iot/devices/test_01/telemetry' -m '{"device_id":"test_01","temperature":25.0}'
```

Test broker disconnect and reconnect:

```bash
sudo systemctl restart mosquitto
```

### Results

- Connects to Mosquitto and subscribes to `iot/devices/+/telemetry`.
- Parses and displays telemetry from multiple devices and logs to file when `-o` is used.
- Detects high temperature, high humidity, and low battery, and publishes JSON alerts to `iot/devices/<device_id>/alert`.
- Ignores malformed/incomplete JSON without crashing.
- Reconnects and re-subscribes after Mosquitto restarts.
- Exits cleanly on `Ctrl+C` (disconnects, stops loop, frees memory, closes log file).

## Known Limitations

- Alert thresholds are fixed to defaults (30 °C, 80 %, 20 %).
- Uses QoS 0 with no TLS or broker authentication.
- Device state is kept only in memory while running.
- Does not detect devices that stop sending telemetry.
