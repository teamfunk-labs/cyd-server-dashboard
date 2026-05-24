#!/bin/bash
# Create backup of important data
echo "Starting backup..."

BACKUP_DIR="/opt/backups"
TIMESTAMP=$(date +%Y%m%d_%H%M%S)

# Create backup directory if not exists
mkdir -p "$BACKUP_DIR"

# Backup Docker volumes (example - adjust for your setup)
if [ -d "/var/lib/docker/volumes" ]; then
    tar -czf "$BACKUP_DIR/docker-volumes-$TIMESTAMP.tar.gz" /var/lib/docker/volumes 2>/dev/null
    echo "Docker volumes backed up"
fi

# Backup config files (example)
if [ -d "/opt/data/cyd-server-dashboard/config" ]; then
    tar -czf "$BACKUP_DIR/config-$TIMESTAMP.tar.gz" /opt/data/cyd-server-dashboard/config
    echo "Config backed up"
fi

# Keep only last 7 backups
find "$BACKUP_DIR" -name "*.tar.gz" -mtime +7 -delete

echo "Backup completed: $TIMESTAMP"

# Write status to display
echo "Backup done: $TIMESTAMP" > /opt/data/cyd-server-dashboard/status/backup.txt
