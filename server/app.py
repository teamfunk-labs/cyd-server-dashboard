#!/usr/bin/env python3
"""
CYD Server Dashboard API
Serves system metrics, Docker container status, and handles button triggers
for the ESP32-2432S028R (Cheap Yellow Display)
"""

import json
import os
import subprocess
import psutil
from flask import Flask, jsonify, request
from pathlib import Path
from datetime import datetime

app = Flask(__name__)

# Configuration
CONFIG_DIR = Path("/opt/data/cyd-server-dashboard/config")
STATUS_DIR = Path("/opt/data/cyd-server-dashboard/status")
SCRIPTS_DIR = Path("/opt/data/cyd-server-dashboard/server/scripts")
CONFIG_FILE = CONFIG_DIR / "config.json"

def load_config():
    """Load configuration from JSON file"""
    if CONFIG_FILE.exists():
        with open(CONFIG_FILE, 'r') as f:
            return json.load(f)
    return {"buttons": [], "refresh_interval": 5000}

def get_system_metrics():
    """Get CPU, memory, and disk usage"""
    cpu_percent = psutil.cpu_percent(interval=0.5)
    memory = psutil.virtual_memory()
    disk = psutil.disk_usage('/')
    
    return {
        "cpu": {
            "percent": cpu_percent,
            "cores": psutil.cpu_count(),
            "freq": psutil.cpu_freq().current if psutil.cpu_freq() else 0
        },
        "memory": {
            "percent": memory.percent,
            "used_gb": round(memory.used / (1024**3), 2),
            "total_gb": round(memory.total / (1024**3), 2),
            "available_gb": round(memory.available / (1024**3), 2)
        },
        "disk": {
            "percent": disk.percent,
            "used_gb": round(disk.used / (1024**3), 2),
            "total_gb": round(disk.total / (1024**3), 2),
            "free_gb": round(disk.free / (1024**3), 2)
        },
        "uptime": datetime.fromtimestamp(psutil.boot_time()).isoformat()
    }

def get_docker_containers():
    """Get Docker container status"""
    try:
        result = subprocess.run(
            ["docker", "ps", "-a", "--format", "{{.Names}}\t{{.Status}}\t{{.Image}}"],
            capture_output=True, text=True, timeout=10
        )
        containers = []
        for line in result.stdout.strip().split('\n'):
            if line:
                parts = line.split('\t')
                name = parts[0] if len(parts) > 0 else "unknown"
                status = parts[1] if len(parts) > 1 else "unknown"
                image = parts[2] if len(parts) > 2 else "unknown"
                
                # Determine health status
                is_running = "Up" in status
                is_healthy = "healthy" in status.lower() if is_running else False
                
                containers.append({
                    "name": name,
                    "status": status,
                    "image": image,
                    "running": is_running,
                    "healthy": is_healthy
                })
        return containers
    except Exception as e:
        return [{"name": "error", "status": str(e), "image": "", "running": False, "healthy": False}]

def get_status_messages():
    """Read status messages from container status files"""
    messages = []
    if STATUS_DIR.exists():
        for status_file in STATUS_DIR.glob("*.txt"):
            try:
                with open(status_file, 'r') as f:
                    content = f.read().strip()
                messages.append({
                    "source": status_file.stem,
                    "message": content,
                    "updated": datetime.fromtimestamp(status_file.stat().st_mtime).isoformat()
                })
            except Exception:
                pass
    return messages

def trigger_script(script_name):
    """Execute a configured script"""
    config = load_config()
    
    # Find script in config
    script_config = None
    for btn in config.get("buttons", []):
        if btn.get("script") == script_name:
            script_config = btn
            break
    
    if not script_config:
        return {"success": False, "error": f"Script '{script_name}' not found in config"}
    
    script_path = SCRIPTS_DIR / script_name
    if not script_path.exists():
        # Try with .sh extension
        script_path = SCRIPTS_DIR / f"{script_name}.sh"
    
    if not script_path.exists():
        return {"success": False, "error": f"Script file not found: {script_name}"}
    
    try:
        result = subprocess.run(
            ["bash", str(script_path)],
            capture_output=True, text=True, timeout=30,
            env={**os.environ, "TRIGGERED_BY": "cyd-display"}
        )
        return {
            "success": result.returncode == 0,
            "stdout": result.stdout,
            "stderr": result.stderr,
            "returncode": result.returncode
        }
    except subprocess.TimeoutExpired:
        return {"success": False, "error": "Script execution timed out (30s)"}
    except Exception as e:
        return {"success": False, "error": str(e)}

@app.route('/api/metrics')
def api_metrics():
    """System metrics endpoint"""
    return jsonify(get_system_metrics())

@app.route('/api/containers')
def api_containers():
    """Docker containers status endpoint"""
    return jsonify({"containers": get_docker_containers()})

@app.route('/api/status')
def api_status():
    """Status messages from containers"""
    return jsonify({"messages": get_status_messages()})

@app.route('/api/dashboard')
def api_dashboard():
    """Combined dashboard data"""
    return jsonify({
        "metrics": get_system_metrics(),
        "containers": get_docker_containers(),
        "messages": get_status_messages(),
        "config": load_config(),
        "timestamp": datetime.now().isoformat()
    })

@app.route('/api/config')
def api_config():
    """Get button configuration"""
    return jsonify(load_config())

@app.route('/api/trigger/<script_name>', methods=['POST'])
def api_trigger(script_name):
    """Trigger a script by name"""
    result = trigger_script(script_name)
    return jsonify(result)

@app.route('/api/health')
def api_health():
    """Health check endpoint"""
    return jsonify({"status": "healthy", "timestamp": datetime.now().isoformat()})

if __name__ == '__main__':
    # Ensure directories exist
    CONFIG_DIR.mkdir(parents=True, exist_ok=True)
    STATUS_DIR.mkdir(parents=True, exist_ok=True)
    SCRIPTS_DIR.mkdir(parents=True, exist_ok=True)
    
    # Create default config if not exists
    if not CONFIG_FILE.exists():
        default_config = {
            "refresh_interval": 5000,
            "buttons": [
                {"id": 1, "text": "Restart Docker", "script": "restart-docker.sh", "color": "#FF5722"},
                {"id": 2, "text": "Clear Cache", "script": "clear-cache.sh", "color": "#4CAF50"},
                {"id": 3, "text": "Backup", "script": "backup.sh", "color": "#2196F3"},
                {"id": 4, "text": "Logs", "script": "show-logs.sh", "color": "#9C27B0"}
            ]
        }
        with open(CONFIG_FILE, 'w') as f:
            json.dump(default_config, f, indent=2)
        print(f"Created default config at {CONFIG_FILE}")
    
    print("CYD Server Dashboard API starting...")
    print(f"Config: {CONFIG_FILE}")
    print(f"Status dir: {STATUS_DIR}")
    print(f"Scripts dir: {SCRIPTS_DIR}")
    
    # Run on 0.0.0.0 to be accessible from ESP32
    app.run(host='0.0.0.0', port=5000, debug=False)
