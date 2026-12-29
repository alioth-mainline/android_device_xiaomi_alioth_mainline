#!/vendor/bin/sh
#
# SPDX-FileCopyrightText: The LineageOS Project
# SPDX-License-Identifier: Apache-2.0
#
# Start the SLPI remoteproc directly after tqftpserv is up so
# hexagonrpcd-sdsp attaches within SLPI's sns_registry init window.
#

sleep 1
for r in /sys/class/remoteproc/remoteproc*; do
    [ -r "$r/name" ] || continue
    read -r n < "$r/name"
    if [ "$n" = "slpi" ]; then
        echo start > "$r/state"
        break
    fi
done
