#!/system/bin/sh

get_selinux_ctx() {
    for tok in $(ls -ldZ "$1" 2>/dev/null); do
        case "$tok" in
            u:object_r:*)
                echo "$tok"
                return 0
                ;;
        esac
    done
    echo "$2"
}

VENDOR_CTX=$(get_selinux_ctx "/vendor" "u:object_r:vendor_file:s0")
VENDOR_BIN_CTX=$(get_selinux_ctx "/vendor/bin" "u:object_r:vendor_file:s0")
VENDOR_HW_CTX=$(get_selinux_ctx "/vendor/bin/hw" "u:object_r:vendor_file:s0")
TARGET_CTX=$(get_selinux_ctx "/vendor/bin/hw/vendor.odin.kc" "u:object_r:hal_camera_default_exec:s0")

set_perm "$MODPATH/system" 0 0 0755 "u:object_r:system_file:s0"
set_perm "$MODPATH/system/vendor" 0 0 0755 "$VENDOR_CTX"
set_perm "$MODPATH/system/vendor/bin" 0 0 0751 "$VENDOR_BIN_CTX"
set_perm "$MODPATH/system/vendor/bin/hw" 0 0 0751 "$VENDOR_HW_CTX"
set_perm "$MODPATH/system/vendor/bin/hw/vendor.odin.kc" 0 0 0755 "$TARGET_CTX"
set_perm "$MODPATH/post-fs-data.sh" 0 0 0755
set_perm "$MODPATH/service.sh" 0 0 0755

ui_print "- 已设置标准 system/vendor 布局、0755 权限及 SELinux 上下文 ($TARGET_CTX)"
