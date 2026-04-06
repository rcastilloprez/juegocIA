#!/bin/bash
echo "Testing OpenGL display..."
if [ -z "$DISPLAY" ]; then
    echo "ERROR: No DISPLAY variable set"
    exit 1
fi

echo "DISPLAY=$DISPLAY"
xdpyinfo | grep -E "dimensions|depths" | head -5
