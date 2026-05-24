# CYD Server Dashboard

A Docker container monitoring dashboard for the ESP32-2432S028R (Cheap Yellow Display).

## Features

- 📊 **Real-time Metrics**: CPU, Memory, Disk usage
- 🐳 **Docker Container Status**: Shows all containers with health indicators
- 📝 **Status Messages**: Containers can write status updates to display
- 🎛️ **Configurable Buttons**: Trigger scripts from the display
- ⚙️ **JSON Configuration**: Easy to customize buttons and settings

## Architecture

```
┌─────────────────┐         HTTP          ┌─────────────────┐
│   ESP32 CYD     │ ◄───────────────────► │   Flask API     │
│  (2432S028R)    │    WiFi/Tailscale     │   (Port 5000)   │
│                 │                       │                 │
│ - Touch UI      │                       │ - System metrics│
│ - Dashboard     │                       │ - Docker status │
│ - Buttons       │                       │ - Script runner │
└─────────────────┘                       └─────────────────┘
                                                   │
                                                   ▼
                                          ┌─────────────────┐
                                          │   Docker Host   │
                                          │                 │
                                          │ - Containers    │
                                          │ - Scripts       │
                                          │ - Status files  │
                                          └─────────────────┘
```

## Quick Start

### 1. Server Setup

```bash
cd /opt/data/cyd-server-dashboard/server

# Install dependencies
pip install flask psutil

# Start the API server
python3 app.py
```

The server will:
- Listen on port 5000
- Create default config if not exists
- Serve metrics, container status, and handle button triggers

### 2. ESP32 Setup

**Required Arduino Libraries:**
- `TFT_eSPI` (by Bodmer)
- `ArduinoJson` (by Benoit Blanchon)

**Configuration:**
1. Open `esp32/cyd_dashboard.ino` in Arduino IDE
2. Update WiFi credentials:
   ```cpp
   const char* WIFI_SSID = "your_wifi";
   const char* WIFI_PASSWORD = "your_password";
   ```
3. Update server URL:
   ```cpp
   const char* SERVER_URL = "http://192.168.1.100:5000";
   ```
4. Upload to ESP32-2432S028R

**TFT_eSPI Setup:**
Create `libraries/TFT_eSPI/User_Setup.h` or edit existing:
```cpp
#define ESP32
#define ILI9341_DRIVER
#define TFT_WIDTH  240
#define TFT_HEIGHT 320
#define TFT_MOSI 13
#define TFT_SCLK 14
#define TFT_CS   15
#define TFT_DC   2
#define TFT_RST  -1
#define TOUCH_CS 33
#define SPI_FREQUENCY  40000000
#define SPI_TOUCH_FREQUENCY  2500000
```

### 3. Configure Buttons

Edit `config/config.json`:

```json
{
  "buttons": [
    {
      "id": 1,
      "text": "Restart Docker",
      "script": "restart-docker.sh",
      "color": "#FF5722"
    },
    {
      "id": 2,
      "text": "Clear Cache",
      "script": "clear-cache.sh",
      "color": "#4CAF50"
    }
  ]
}
```

### 4. Add Custom Scripts

Create scripts in `server/scripts/`:

```bash
#!/bin/bash
# server/scripts/my-action.sh
echo "Doing something..."
# Your commands here
echo "Done at $(date)" > /opt/data/cyd-server-dashboard/status/my-action.txt
```

Make executable:
```bash
chmod +x server/scripts/*.sh
```

## API Endpoints

| Endpoint | Method | Description |
|----------|--------|-------------|
| `/api/dashboard` | GET | All dashboard data (metrics, containers, buttons) |
| `/api/metrics` | GET | CPU, memory, disk usage |
| `/api/containers` | GET | Docker container list with status |
| `/api/status` | GET | Status messages from containers |
| `/api/config` | GET | Button configuration |
| `/api/trigger/<script>` | POST | Execute a script |
| `/api/health` | GET | Health check |

## Container Integration

Containers can write status messages that appear on the display:

```bash
# From any container (mount the status directory)
echo "Processing complete: 1000 items" > /status/my-container.txt
```

Or via API:
```bash
curl -X POST -H "Content-Type: text/plain" \
  -d "Backup completed successfully" \
  http://server:5000/api/status/my-container
```

## Hardware Connections (CYD ESP32-2432S028R)

The CYD has built-in connections:

| Function | GPIO |
|----------|------|
| TFT MOSI | 13   |
| TFT SCLK | 14   |
| TFT CS   | 15   |
| TFT DC   | 2    |
| TFT RST  | -1   |
| Touch CS | 33   |
| Backlight| 21   |

## Troubleshooting

**Display not working:**
- Check TFT_eSPI User_Setup.h configuration
- Verify GPIO pins match CYD schematic
- Try different rotation values (0-3)

**Touch not calibrated:**
- Adjust `touchMinX`, `touchMaxX`, `touchMinY`, `touchMaxY` in code
- Use touch calibration sketch to find values

**Can't connect to server:**
- Verify server IP is correct
- Check firewall allows port 5000
- For Tailscale: use Tailscale IP (e.g., `100.x.x.x`)

**Containers not showing:**
- Ensure Docker is running
- Check user has Docker permissions
- Verify API can run `docker ps`

## Tailscale Setup

For remote access via Tailscale:

1. Install Tailscale on server:
   ```bash
   curl -fsSL https://tailscale.com/install.sh | sh
   sudo tailscale up
   ```

2. Get Tailscale IP:
   ```bash
   tailscale ip
   ```

3. Update ESP32 config:
   ```cpp
   const char* SERVER_URL = "http://100.x.x.x:5000";
   ```

## File Structure

```
cyd-server-dashboard/
├── config/
│   └── config.json          # Button and display config
├── esp32/
│   └── cyd_dashboard.ino    # Arduino firmware
├── server/
│   ├── app.py               # Flask API server
│   └── scripts/
│       ├── restart-docker.sh
│       ├── clear-cache.sh
│       ├── backup.sh
│       └── show-logs.sh
├── status/
│   └── *.txt                # Container status messages
└── README.md
```

## Security Notes

- API has no authentication - use behind firewall or VPN
- Scripts run as the user who started the server
- Consider adding API key authentication for production use
- Tailscale provides encrypted tunnel for remote access

## License

MIT License - Feel free to modify and share!
