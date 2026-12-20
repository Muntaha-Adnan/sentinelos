#!/bin/bash
# backup.sh - makes a compressed backup of the project source and scripts

PROJECT_DIR="$(cd "$(dirname "$0")/.." && pwd)"   # project folder (one level above scripts/)
BACKUP_DIR="$HOME/sentinelos_backups"             # folder where backups are stored
STAMP=$(date +%Y%m%d_%H%M%S)                      # current date and time, used in the file name

mkdir -p "$BACKUP_DIR"                            # create the backup folder if it does not exist

# create a .tar.gz archive of the src and scripts folders
if tar -czf "$BACKUP_DIR/backup_$STAMP.tar.gz" -C "$PROJECT_DIR" src scripts; then
    echo "Backup created: $BACKUP_DIR/backup_$STAMP.tar.gz"   # success message
else
    echo "Backup FAILED"                                      # error message
    exit 1                                                    # stop with an error code
fi

# keep only the newest 5 backups, delete the older ones
ls -1t "$BACKUP_DIR"/backup_*.tar.gz | tail -n +6 | xargs -r rm --
echo "Old backups cleaned (keeping the latest 5)"
