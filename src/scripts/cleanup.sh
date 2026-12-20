#!/bin/bash
# cleanup.sh - deletes old log files and old temporary files created by SentinelOS

PROJECT_DIR="$(cd "$(dirname "$0")/.." && pwd)"   # project folder
LOG_DIR="$PROJECT_DIR/logs"                       # folder that holds log files
mkdir -p "$LOG_DIR"                               # create it if it does not exist

# find .log files older than 7 days inside the logs folder
OLD_LOGS=$(find "$LOG_DIR" -type f -name "*.log" -mtime +7)
if [ -n "$OLD_LOGS" ]; then                       # the list is not empty
    echo "Deleting old logs:"
    echo "$OLD_LOGS"                              # show what will be deleted
    find "$LOG_DIR" -type f -name "*.log" -mtime +7 -delete   # delete them
else
    echo "No old logs to delete"
fi

# find temporary files created by SentinelOS in /tmp that are older than 1 day
OLD_TMP=$(find /tmp -maxdepth 1 -name "sentinelos_*" -mtime +1)
if [ -n "$OLD_TMP" ]; then
    echo "Deleting old temp files:"
    echo "$OLD_TMP"
    find /tmp -maxdepth 1 -name "sentinelos_*" -mtime +1 -exec rm -rf {} +   # delete them
else
    echo "No old temp files to delete"
fi
