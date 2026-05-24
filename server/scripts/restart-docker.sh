#!/bin/bash
# Restart Docker containers safely
echo "Restarting Docker containers..."

# Get all running containers
containers=$(docker ps -q)

if [ -z "$containers" ]; then
    echo "No running containers found"
    exit 0
fi

# Restart each container
for container in $containers; do
    name=$(docker inspect --format='{{.Name}}' "$container" | sed 's/\///')
    echo "Restarting: $name"
    docker restart "$container"
done

echo "All containers restarted successfully"

# Write status to display
echo "Docker restarted at $(date)" > /opt/data/cyd-server-dashboard/status/docker.txt
