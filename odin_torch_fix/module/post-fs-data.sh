#!/system/bin/sh
for p in /sys/class/leds/led:torch_0/brightness \
         /sys/class/leds/led:torch_1/brightness \
         /sys/class/leds/led:switch_0/brightness \
         /sys/class/leds/led:switch_2/brightness; do
    [ -e "$p" ] && chown system:camera "$p" && chmod 0664 "$p"
done
