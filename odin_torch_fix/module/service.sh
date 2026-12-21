#!/system/bin/sh
until [ "$(getprop sys.boot_completed)" = "1" ]; do
    sleep 2
done
for p in /sys/class/leds/led:torch_1/brightness \
         /sys/class/leds/led:switch_2/brightness; do
    [ -e "$p" ] && chown system:camera "$p" && chmod 0664 "$p"
done
