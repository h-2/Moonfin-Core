#!/usr/bin/env bash
# Launches the Anylinux AppImage on Enterprise Linux 9 and fails unless it is
# still running after 30 seconds. Runs inside a rockylinux:9 container, which
# has none of GTK, WebKitGTK or libmpv. Only what a desktop would provide is
# installed: X, the Mesa drivers, a session bus and the XDG user directories.
#
# The AppImage is extracted rather than mounted, the way it runs where FUSE is
# missing. With a second argument, the screen is saved there as an xwd image
# just before the app is stopped. Xvfb keeps its framebuffer in that format
# under -fbdir, so no screenshot tool is needed.
set -euo pipefail

APPIMAGE="${1:?usage: $0 APPIMAGE [SCREENSHOT]}"
SCREENSHOT="${2:-}"

# Installed by path, since EL9 splits these across differently named packages.
dnf install -y -q \
  /usr/bin/Xvfb /usr/bin/dbus-run-session \
  /usr/bin/xdg-user-dirs-update \
  mesa-dri-drivers mesa-libEGL mesa-libGL > /dev/null

mkdir -p /tmp/xvfb
Xvfb :99 -screen 0 1280x720x24 -fbdir /tmp/xvfb -nolisten tcp &
export DISPLAY=:99
xdg-user-dirs-update

cd /tmp
"$APPIMAGE" --appimage-extract > /dev/null
apprun="$(ls -d */AppRun | head -n1)"

dbus-run-session -- "./$apprun" > launch.log 2>&1 &
app=$!
sleep 30

if ! kill -0 "$app" 2>/dev/null; then
  status=0
  wait "$app" || status=$?
  cat launch.log
  echo "The Anylinux AppImage quit with status $status before 30 seconds were up."
  exit 1
fi

if [ -n "$SCREENSHOT" ]; then
  cp /tmp/xvfb/Xvfb_screen0 "$SCREENSHOT"
fi
kill "$app"
cat launch.log
