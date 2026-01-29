# Monte Display

WiFi-connected notification display for LILYGO T-Display ESP32. Receives text messages via HTTP API and displays them on the built-in LCD.

## Hardware

- **LILYGO T-Display ESP32** (CH9102F version)
- 135x240 pixel LCD (1.14")
- USB-C for power and programming

## Quick Start

### 1. Install PlatformIO

Install the [PlatformIO extension](https://platformio.org/install/ide?install=vscode) for VS Code.

### 2. Configure WiFi

```bash
cp src/credentials.h.example src/credentials.h
```

Edit `src/credentials.h` with your WiFi details:

```c
#define WIFI_SSID "your-wifi-name"
#define WIFI_PASSWORD "your-wifi-password"
```

### 3. Flash the Firmware

1. Connect T-Display via USB-C
2. Open this folder in VS Code
3. Click the PlatformIO upload button (→) or run:

```bash
pio run -t upload
```

### 4. Find the IP Address

After flashing, the display will show its IP address. You can also check the serial monitor (115200 baud).

## HTTP API

### POST /text

Display a text message.

```bash
curl -X POST http://<display-ip>/text \
  -H "Content-Type: application/json" \
  -d '{"text": "Hello from Monte!", "duration": 10}'
```

**Parameters:**
- `text` (required): Message to display
- `duration` (optional): Seconds to show message, 0 = forever (default: 10)

### POST /clear

Clear the display and show ready screen.

```bash
curl -X POST http://<display-ip>/clear
```

### GET /status

Get device status.

```bash
curl http://<display-ip>/status
```

**Response:**
```json
{
  "ip": "192.168.1.100",
  "rssi": -45,
  "uptime": 3600,
  "hasMessage": true,
  "currentText": "Hello!"
}
```

### Web Interface

Open `http://<display-ip>/` in a browser for a simple web form to send messages.

## Integration with Clawdbot

Monte (the agent) can send notifications to this display. Add the display IP to your setup and Monte will POST messages when completing tasks, receiving alerts, etc.

Example from Clawdbot:

```bash
curl -X POST http://192.168.1.100/text \
  -H "Content-Type: application/json" \
  -d '{"text": "Task created:\nEmail Chris", "duration": 15}'
```

## Hardware Buttons

- **Button 1 (GPIO 0)**: Clear display / return to ready screen
- **Button 2 (GPIO 35)**: (available for future use)

## Troubleshooting

### Display won't connect to WiFi
- Check your credentials in `src/credentials.h`
- Make sure your WiFi is 2.4GHz (ESP32 doesn't support 5GHz)
- Check serial monitor for error messages

### Can't upload firmware
- Make sure you have the CH9102F driver installed
- Try pressing the reset button while uploading
- Check that the correct port is selected in PlatformIO

### Display shows but API doesn't respond
- Verify the IP address on the display
- Check that your computer is on the same network
- Try accessing `http://<ip>/` in a browser

## License

MIT
