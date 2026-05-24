#!/bin/bash
# Clear Docker and system cache
echo "Clearing caches..."

# Docker system prune (removes unused data)
docker system prune -f --volumes

# Clear apt cache
apt-get clean 2>/dev/null || true

# Clear temporary files
rm -rf /tmp/* 2>/dev/null || true

echo "Cache cleared successfully"

# Write status to display
echo "Cache cleared at $(date)" > /opt/data/cyd-server-dashboard/status/cache.txt
