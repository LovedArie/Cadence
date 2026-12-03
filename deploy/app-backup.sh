#!/bin/sh
# app-backup NAME -- one dated, verified tarball of /var/lib/NAME.
#
# One script for every app on the box. The app's name is the only input,
# so adding an app to the nightly backup is one command:
#   systemctl enable --now app-backup@NAME.timer
#
# Install once per box:
#   install -m 755 deploy/app-backup.sh /usr/local/bin/app-backup
#
# WHAT THIS PROTECTS, AND WHAT IT DOES NOT: it writes to the SAME machine.
# It covers the mistakes that actually happen (a bad edit, a wrong rm, a
# store that wrote something broken). It does nothing if the machine is
# lost. The off-box copy is a separate step (docs/rollout/03, step 9).
#
# It is also the migration: moving to a new box is "restore last night's
# tarball there". So the restore path is walked every night, long before
# it is needed in anger.

set -eu

NAME="${1:-}"
case "$NAME" in
    ''|*/*|.*)
        echo "usage: app-backup NAME   (NAME = folder under /var/lib, no slashes)" >&2
        exit 2
        ;;
esac

DATA_ROOT="${APP_BACKUP_DATA_ROOT:-/var/lib}"
DEST_ROOT="${APP_BACKUP_DEST_ROOT:-/var/backups}"
KEEP_DAYS="${APP_BACKUP_KEEP_DAYS:-30}"

DATA_DIR="$DATA_ROOT/$NAME"
DEST_DIR="$DEST_ROOT/$NAME"

if [ ! -d "$DATA_DIR" ]; then
    echo "app-backup: no data folder at $DATA_DIR" >&2
    exit 1
fi

mkdir -p "$DEST_DIR"

STAMP="$(date -u +%Y-%m-%dT%H%M%SZ)"
OUT="$DEST_DIR/$NAME-$STAMP.tar.gz"

# WRITE, THEN RENAME -- the same rule QSaveFile follows in the C++ code, for
# the same reason. A backup killed halfway must never sit there under a name
# that says it finished. Only a complete, readable tar earns the real name.
tar -czf "$OUT.partial" -C "$DATA_ROOT" "$NAME"

# Prove it can be read BEFORE it counts. tar will happily write an archive
# it cannot read back if the disk filled up mid-write.
tar -tzf "$OUT.partial" >/dev/null

mv "$OUT.partial" "$OUT"

# An empty data file is the classic sign of a non-atomic write caught
# mid-way (truncate, then write). Warn loudly in the journal; the real fix
# is QSaveFile in the app, so every file is either old or new, never empty.
EMPTY="$(find "$DATA_DIR" -type f -size 0 | head -n 5)"
if [ -n "$EMPTY" ]; then
    echo "app-backup: WARNING empty file(s) in $DATA_DIR:" >&2
    echo "$EMPTY" >&2
fi

# Keep a month. Without a limit, the backup folder eventually fills the disk
# and takes the SERVER down: a safety net turned into an outage.
find "$DEST_DIR" -name "$NAME-*.tar.gz" -type f -mtime "+$KEEP_DAYS" -delete

# Sweep aborted runs, so a crash loop can't fill the disk with .partial files.
find "$DEST_DIR" -name "$NAME-*.tar.gz.partial" -type f -mtime +1 -delete

COUNT="$(find "$DEST_DIR" -name "$NAME-*.tar.gz" -type f | wc -l)"
SIZE="$(du -h "$OUT" | cut -f1)"
echo "app-backup: wrote $OUT ($SIZE); $COUNT kept in $DEST_DIR"
