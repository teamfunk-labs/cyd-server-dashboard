#!/bin/bash
# Show recent Docker logs
echo "Collecting recent logs..."

LOG_FILE="/opt/data/cyd-server-dashboard/status/logs.txt"

# Get last 20 lines from all container logs
docker logs --tail 20 $(docker ps -q) 2>&1 | tail -50 > "$LOG_FILE"

echo "Logs collected at $(date)"
cat "$LOG_FILE"
