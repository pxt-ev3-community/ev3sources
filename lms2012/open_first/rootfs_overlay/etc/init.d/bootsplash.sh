#!/bin/sh

if [ -x /home/root/lms2012/sys/bootsplash ]; then
  /home/root/lms2012/sys/bootsplash > /dev/null 2>&1 || true
fi
