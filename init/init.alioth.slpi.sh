#!/vendor/bin/sh
#
# SPDX-FileCopyrightText: The LineageOS Project
# SPDX-License-Identifier: Apache-2.0
#
# Start the SLPI remoteproc directly after tqftpserv is up so
# hexagonrpcd-sdsp attaches within SLPI's sns_registry init window.
#

# Wait for tqftpserv to finish its initial persist/sysfs scan (~1.0-1.5s)
# before booting SLPI so sns_registry never races with tqftpserv startup.
sleep 3
for r in /sys/class/remoteproc/remoteproc*; do
    [ -r "$r/name" ] || continue
    read -r n < "$r/name"
    if [ "$n" = "slpi" ]; then
        echo start > "$r/state"
        break
    fi
done
