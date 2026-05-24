#!/bin/bash
# Quick Start Script for CYD Server Dashboard
# Run this to get the server up and running

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

echo "=== CYD Server Dashboard Quick Start ==="
echo ""

# Check Docker
if command -v docker &> /dev/null; then
    echo "✓ Docker found: $(docker --version)"
else
    echo "✗ Docker not found. Please install Docker first."
    exit 1
fi

# Check Python
if command -v python3 &> /dev/null; then
    echo "✓ Python found: $(python3 --version)"
else
    echo "✗ Python3 not found. Please install Python 3.8+"
    exit 1
fi

# Create directories
echo ""
echo "Creating directories..."
mkdir -p config status server/scripts

# Install Python dependencies
echo ""
echo "Installing Python dependencies..."
cd server
pip3 install -r requirements.txt

# Create default config if not exists
cd ..
if [ ! -f config/config.json ]; then
    echo ""
    echo "Creating default configuration..."
    cat > config/config.json << 'EOF'
{
  "refresh_interval": 5000,
  "buttons": [
    {"id": 1, "text": "Restart Docker", "script": "restart-docker.sh", "color": "#FF5722"},
    {"id": 2, "text": "Clear Cache", "script": "clear-cache.sh", "color": "#4CAF50"},
    {"id": 3, "text": "Run Backup", "script": "backup.sh", "color": "#2196F3"},
    {"id": 4, "text": "Show Logs", "script": "show-logs.sh", "color": "#9C27B0"}
  ]
}
EOF
fi

# Test Docker access
echo ""
echo "Testing Docker access..."
if docker ps > /dev/null 2>&1; then
    echo "✓ Docker access OK"
    docker ps -a --format "table {{.Names}}\t{{.Status}}" | head -10
else
    echo "✗ Cannot access Docker. Make sure:"
    echo "  - Docker daemon is running"
    echo "  - Your user is in the 'docker' group"
    echo "  - Or run with: sudo ./quickstart.sh"
    exit 1
fi

echo ""
echo "=== Setup Complete! ==="
echo ""
echo "To start the server:"
echo "  cd server && python3 app.py"
echo ""
echo "Or with Docker Compose:"
echo "  docker-compose up -d"
echo ""
echo "Server will be available at: http://localhost:5000"
echo "API test: curl http://localhost:5000/api/health"
echo ""
echo "Next steps for ESP32:"
echo "  1. Open esp32/cyd_dashboard.ino in Arduino IDE"
echo "  2. Update WiFi credentials and server URL"
echo "  3. Install TFT_eSPI and ArduinoJson libraries"
echo "  4. Upload to ESP32-2432S028R"
echo ""
echo "See README.md for detailed instructions."
