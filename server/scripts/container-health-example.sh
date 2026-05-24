#!/bin/bash
# Example: Container health check script
# Add this to your Docker containers to report status

STATUS_DIR="${STATUS_DIR:-/status}"  # Mount from host

# Function to write status
write_status() {
    local message="$1"
    echo "$message" > "$STATUS_DIR/$(hostname).txt"
    echo "[$(date)] $message"
}

# Example: Check if your service is running
check_service() {
    local service_name="$1"
    local check_command="$2"
    
    if eval "$check_command" > /dev/null 2>&1; then
        write_status "$service_name: OK - Running"
        return 0
    else
        write_status "$service_name: ERROR - Not running"
        return 1
    fi
}

# Example usage in your container:
# write_status "Starting up..."
# 
# # Your main service loop
# while true; do
#     if check_service "myapp" "pgrep -x myapp"; then
#         write_status "Processing: $(date)"
#     fi
#     sleep 60
# done

# For one-time status:
write_status "Container started at $(date)"
