#!/system/bin/sh

TARGET="/vendor/framework/qcos/system-compat.so"
ORIG_SHA256="a27e91a49356228e12da0d0dfbc4238dbf9c55f5333a3e0fc082f8f2affaba2c"
V100_SHA256="1a213253adfbf15bfbf3f211b3aec7a07bc5ed5f4142b92ef8658c44060d3079"
V110_SHA256="7c2ccfac141a489e276c70300c163144d07ebc663e2704a6b8af7ef1b6a28aa1"
V120_SHA256="2e26f2c77a6c3f2f3edbe95fb8df0afb83110816bd6c9b5de5b7afcdcfea112d"
V140_SHA256="37f78c3af23f56ca3292fc461d4a4fb3296594937700aabbb6ca93bb421afdd3"
V150_SHA256="e63060e8ed7b603ee5b0e2a8e4e0c2abd185977a729fb1effd30ccbd984ba378"
V160_SHA256="2cbcfa5b2e4613aef62e587f9272bd64e66df862b35696ae63dc1666f15ae47e"
V170_SHA256="a3c2aeb8d2c322fc3d26c88ca155c6262a4c2ed0bdfffe172d8cd3ff9d1dacc4"
V180_SHA256="832d90328550fb85bd4225e1458827889af2c665b0703310e7cceaa6757b9b7e"
V190_PREV_SHA256="eebd71d5f10906f7c094b0b942f1f0cf8ae218365b922b1c3b25a4968e13ca54"
V190_PREV2_SHA256="d2b5fb60f4b3cfc744b34f9f2a684c78b45448959432ef10b4742cc944b2f364"
V190_PREV3_SHA256="4a50bd4286f4d94719f4e166120024586e1f4addcc28998702d45c0ddd99fc40"
V190_PREV4_SHA256="99549b6ac277381a1c835526e232463317e7a868dcbaa6dc6efda3901d93b99c"
V190_SHA256="3862e2351bec7f64b260159a0b3263225bff6c7225ea7316efc195b121b87140"
V191_PREV_SHA256="dcb6e983b3997ab0b9a44d9624a83dd80ceeee20b470fa340972ec55756b858d"
V191_PREV2_SHA256="769f669dbf93a587e70e9b83c320f15ee3a5ccb6cab2f35d845a832d7d064c53"
V191_PREV3_SHA256="cdd705db94d41584c1166b0d575a739756778d8278e8381060b453d44d4a3568"
V191_PREV4_SHA256="07aa4a709059b9aeee64e79d4aaf483270337ec23fe476514955b4df508d43ad"
V191_PREV5_SHA256="6357764748664ac3b394389ea38125cfd46389c36365e84f3aea1ebf1dfb80d9"
PATCHED_SHA256="af372f0651bb2fe0c730f1fd5bc676940313f875927150b590784d2433eed203"

PATCH_108M_OFFSET=3432208
PATCH_NIGHT_OFFSET=2879924
PATCH_ORIENT_CMP_OFFSET=3254416
PATCH_ORIENT_CSET_OFFSET=3254424
PATCH_CTX_INIT_OFFSET=2780824
PATCH_HOOK_A_OFFSET=3161100
PATCH_HOOK_B_CALL_OFFSET=2783912
PATCH_CAVE_1_OFFSET=2323364
PATCH_CAVE_2_OFFSET=5559556
PATCH_CAVE_3_OFFSET=3125724
PATCH_CAVE_4_OFFSET=4445364
PATCH_CAVE_5_OFFSET=3125896
PATCH_F35_1_OFFSET=2586572
PATCH_F35_2_OFFSET=2386076
PATCH_F35_3_OFFSET=2890212
PATCH_F35_STR_OFFSET=3754044
PATCH_PORTRAIT_STORE_OFFSET=3090464
PATCH_PORTRAIT_NOP_OFFSET=3092312
PATCH_FILTER_UV_OFFSET=3060644
PATCH_BSS_MEMSZ_OFFSET=328
PATCH_PHDR_LOAD_OFFSET=568

find_busybox() {
    for bb in /data/adb/ap/bin/busybox /data/adb/ksu/bin/busybox /data/adb/magisk/busybox; do
        [ -x "$bb" ] && { echo "$bb"; return 0; }
    done
    return 1
}

find_bin() {
    name="$1"
    if command -v "$name" >/dev/null 2>&1; then
        command -v "$name"
        return 0
    fi
    for p in /system/bin/"$name" /vendor/bin/"$name"; do
        [ -x "$p" ] && { echo "$p"; return 0; }
    done
    return 1
}

calc_sha256() {
    $SHA256SUM "$1" 2>/dev/null | while read -r h _; do
        echo "$h"
        break
    done
}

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

ui_print "************************************************"
ui_print "  Odin Camera 108MP & Auto Night Fix (v1.9.1)   "
ui_print "  适用机型: Xiaomi MIX 4 (odin)                 "
ui_print "************************************************"

if [ ! -f "$TARGET" ]; then
    abort "! 未找到 $TARGET（若在 Recovery 刷入请先挂载 /vendor，或改在 Root 管理器内刷入）"
fi

BUSYBOX=$(find_busybox)
SHA256SUM=$(find_bin sha256sum) || { [ -n "$BUSYBOX" ] && SHA256SUM="$BUSYBOX sha256sum"; }
DD=$(find_bin dd) || { [ -n "$BUSYBOX" ] && DD="$BUSYBOX dd"; }

if [ -z "$SHA256SUM" ] || [ -z "$DD" ]; then
    abort "! 缺少 sha256sum 或 dd 工具，无法完成安装。"
fi

CUR_SHA256=$(calc_sha256 "$TARGET")
OUT_DIR="$MODPATH/system/vendor/framework/qcos"
OUT_FILE="$OUT_DIR/system-compat.so"
TMP_FILE="$OUT_FILE.tmp"

mkdir -p "$OUT_DIR" || abort "! 无法创建目录: $OUT_DIR"

case "$CUR_SHA256" in
    "$ORIG_SHA256"|"$V100_SHA256"|"$V110_SHA256"|"$V120_SHA256"|"$V140_SHA256"|"$V150_SHA256")
        [ -f "$MODPATH/common/f35.bin" ] || abort "! 缺少内嵌代码段 common/f35.bin。"
        ui_print "- SHA-256 校验匹配，正在生成修补后的 system-compat.so..."
        cp -f "$TARGET" "$TMP_FILE" || { rm -f "$TMP_FILE"; abort "! 复制 $TARGET 失败。"; }
        printf '\240\003\027\270' | $DD of="$TMP_FILE" bs=1 seek="$PATCH_108M_OFFSET" conv=notrunc 2>/dev/null || { rm -f "$TMP_FILE"; abort "! 写入 108MP 补丁失败。"; }
        printf '\350\003\011\052' | $DD of="$TMP_FILE" bs=1 seek="$PATCH_NIGHT_OFFSET" conv=notrunc 2>/dev/null || { rm -f "$TMP_FILE"; abort "! 写入自动夜景偏色补丁失败。"; }
        printf '\037\001\000\361' | $DD of="$TMP_FILE" bs=1 seek="$PATCH_ORIENT_CMP_OFFSET" conv=notrunc 2>/dev/null || { rm -f "$TMP_FILE"; abort "! 写入自动夜景方向补丁 (cmp) 失败。"; }
        printf '\350\327\237\032' | $DD of="$TMP_FILE" bs=1 seek="$PATCH_ORIENT_CSET_OFFSET" conv=notrunc 2>/dev/null || { rm -f "$TMP_FILE"; abort "! 写入自动夜景方向补丁 (cset) 失败。"; }
        printf '\240\003\235\074' | $DD of="$TMP_FILE" bs=1 seek="$PATCH_CTX_INIT_OFFSET" conv=notrunc 2>/dev/null || { rm -f "$TMP_FILE"; abort "! 写入方向同步补丁 (ctx init) 失败。"; }
        printf '\241\203\125\370\001\001\000\264\346\257\100\271\306\000\000\065\242\003\126\270\244\103\121\270\345\347\100\271\042\054\000\271\044\024\007\051' | $DD of="$TMP_FILE" bs=1 seek="$PATCH_HOOK_A_OFFSET" conv=notrunc 2>/dev/null || { rm -f "$TMP_FILE"; abort "! 写入方向同步补丁 (Hook A) 失败。"; }
        printf '\100\076\376\227' | $DD of="$TMP_FILE" bs=1 seek="$PATCH_HOOK_B_CALL_OFFSET" conv=notrunc 2>/dev/null || { rm -f "$TMP_FILE"; abort "! 写入方向同步补丁 (Hook B 入口) 失败。"; }
        printf '\300\003\137\326\025\054\100\271\125\000\000\065\062\161\003\024\363\003\036\252\364\003\000\252\366\063\100\371\341\037\100\371\340\003\026\252\132\356\377\320\117\130\014\024' | $DD of="$TMP_FILE" bs=1 seek="$PATCH_CAVE_1_OFFSET" conv=notrunc 2>/dev/null || { rm -f "$TMP_FILE"; abort "! 写入方向同步补丁 (Cave 1) 失败。"; }
        printf '\300\003\137\326\102\143\003\221\224\151\365\227\367\003\000\252\227\000\000\265\340\003\024\252\376\003\023\252\326\030\367\027\333\002\100\371\340\003\026\252\343\277\373\027' | $DD of="$TMP_FILE" bs=1 seek="$PATCH_CAVE_2_OFFSET" conv=notrunc 2>/dev/null || { rm -f "$TMP_FILE"; abort "! 写入方向同步补丁 (Cave 2) 失败。"; }
        printf '\037\015\000\024\374\003\036\252\340\003\026\252\341\003\030\252\103\213\001\221\150\173\101\371\000\001\077\326\342\003\000\252\340\003\026\252\376\003\034\252\142\000\000\265\150\107\100\371\000\001\037\326\341\003\027\252\343\003\031\052\150\267\101\371\000\001\037\326' | $DD of="$TMP_FILE" bs=1 seek="$PATCH_CAVE_3_OFFSET" conv=notrunc 2>/dev/null || { rm -f "$TMP_FILE"; abort "! 写入方向同步补丁 (Cave 3) 失败。"; }
        printf '\003\007\000\024\341\003\027\252\150\177\100\371\000\001\077\326\370\003\000\252\070\001\000\264\102\023\064\221\371\003\025\052\103\367\372\227\225\146\107\051\225\000\000\064\171\000\000\064\102\353\020\221\151\367\372\027\013\100\004\024' | $DD of="$TMP_FILE" bs=1 seek="$PATCH_CAVE_4_OFFSET" conv=notrunc 2>/dev/null || { rm -f "$TMP_FILE"; abort "! 写入方向同步补丁 (Cave 4) 失败。"; }
        printf '\016\015\000\024\325\377\377\227\371\003\025\052\102\143\003\221\322\377\377\227\237\110\011\024' | $DD of="$TMP_FILE" bs=1 seek="$PATCH_CAVE_5_OFFSET" conv=notrunc 2>/dev/null || { rm -f "$TMP_FILE"; abort "! 写入方向同步补丁 (Cave 5) 失败。"; }
        printf '\002\000\000\224\133\003\000\024\340\003\024\252\037\040\003\325\001\377\337\020\302\030\000\220\102\224\104\371\006\342\014\024\037\040\003\325' | $DD of="$TMP_FILE" bs=1 seek="$PATCH_F35_1_OFFSET" conv=notrunc 2>/dev/null || { rm -f "$TMP_FILE"; abort "! 写入等效焦距跳转补丁 (Part 1) 失败。"; }
        printf '\344\007\131\051\242\303\124\270\340\353\100\375\240\032\000\260\000\300\031\221\343\003\002\052\345\003\004\052\273\302\377\227\073\010\000\024' | $DD of="$TMP_FILE" bs=1 seek="$PATCH_F35_2_OFFSET" conv=notrunc 2>/dev/null || { rm -f "$TMP_FILE"; abort "! 恢复等效焦距旧补丁 (Part 2) 失败。"; }
        printf '\141\106\102\271\142\066\102\271\340\026\000\320\000\000\033\221\143\226\104\271\144\106\104\271\145\102\104\271\151\326\375\227\350\004\000\024' | $DD of="$TMP_FILE" bs=1 seek="$PATCH_F35_3_OFFSET" conv=notrunc 2>/dev/null || { rm -f "$TMP_FILE"; abort "! 恢复等效焦距旧补丁 (Part 3) 失败。"; }
        printf '\250\063\001\321\242\203\136\270\340\003\032\252\003\001\120\270\250\363\000\321\141\020\000\320\041\060\016\221\004\001\120\270\322\212\372\227\310\000' | $DD of="$TMP_FILE" bs=1 seek="$PATCH_F35_STR_OFFSET" conv=notrunc 2>/dev/null || { rm -f "$TMP_FILE"; abort "! 恢复等效焦距旧补丁 (Strings) 失败。"; }
        printf '\264\003\030\370' | $DD of="$TMP_FILE" bs=1 seek="$PATCH_PORTRAIT_STORE_OFFSET" conv=notrunc 2>/dev/null || { rm -f "$TMP_FILE"; abort "! 写入人像崩溃补丁 (store) 失败。"; }
        printf '\037\040\003\325' | $DD of="$TMP_FILE" bs=1 seek="$PATCH_PORTRAIT_NOP_OFFSET" conv=notrunc 2>/dev/null || { rm -f "$TMP_FILE"; abort "! 写入人像崩溃补丁 (nop) 失败。"; }
        printf '\363\003\024\052' | $DD of="$TMP_FILE" bs=1 seek="$PATCH_FILTER_UV_OFFSET" conv=notrunc 2>/dev/null || { rm -f "$TMP_FILE"; abort "! 写入滤镜调色盘色偏补丁失败。"; }
        printf '\000\342\001\000\000\000\000\000' | $DD of="$TMP_FILE" bs=1 seek="$PATCH_BSS_MEMSZ_OFFSET" conv=notrunc 2>/dev/null || { rm -f "$TMP_FILE"; abort "! 写入 ELF .bss 扩展补丁失败。"; }
        printf '\001\000\000\000\005\000\000\000\000\200\130\000\000\000\000\000\000\100\133\000\000\000\000\000\000\100\133\000\000\000\000\000\330\161\000\000\000\000\000\000\330\161\000\000\000\000\000\000\000\100\000\000\000\000\000\000' | $DD of="$TMP_FILE" bs=1 seek="$PATCH_PHDR_LOAD_OFFSET" conv=notrunc 2>/dev/null || { rm -f "$TMP_FILE"; abort "! 写入 ELF LOAD 段补丁失败。"; }
        $DD if=/dev/zero bs=432 count=1 >> "$TMP_FILE" 2>/dev/null || { rm -f "$TMP_FILE"; abort "! 追加页对齐填充失败。"; }
        cat "$MODPATH/common/f35.bin" >> "$TMP_FILE" || { rm -f "$TMP_FILE"; abort "! 追加内嵌等效焦距代码失败。"; }
        ;;
    "$V160_SHA256")
        [ -f "$MODPATH/common/f35.bin" ] || abort "! 缺少内嵌代码段 common/f35.bin。"
        ui_print "- 检测到当前 $TARGET 为 v1.6.0，正在增量写入人像崩溃与画幅修复补丁..."
        $DD if="$TARGET" of="$TMP_FILE" bs=4096 count=1416 2>/dev/null || { rm -f "$TMP_FILE"; abort "! 读取 $TARGET 失败。"; }
        printf '\264\003\030\370' | $DD of="$TMP_FILE" bs=1 seek="$PATCH_PORTRAIT_STORE_OFFSET" conv=notrunc 2>/dev/null || { rm -f "$TMP_FILE"; abort "! 写入人像崩溃补丁 (store) 失败。"; }
        printf '\037\040\003\325' | $DD of="$TMP_FILE" bs=1 seek="$PATCH_PORTRAIT_NOP_OFFSET" conv=notrunc 2>/dev/null || { rm -f "$TMP_FILE"; abort "! 写入人像崩溃补丁 (nop) 失败。"; }
        printf '\363\003\024\052' | $DD of="$TMP_FILE" bs=1 seek="$PATCH_FILTER_UV_OFFSET" conv=notrunc 2>/dev/null || { rm -f "$TMP_FILE"; abort "! 写入滤镜调色盘色偏补丁失败。"; }
        printf '\001\000\000\000\005\000\000\000\000\200\130\000\000\000\000\000\000\100\133\000\000\000\000\000\000\100\133\000\000\000\000\000\330\161\000\000\000\000\000\000\330\161\000\000\000\000\000\000\000\100\000\000\000\000\000\000' | $DD of="$TMP_FILE" bs=1 seek="$PATCH_PHDR_LOAD_OFFSET" conv=notrunc 2>/dev/null || { rm -f "$TMP_FILE"; abort "! 写入 ELF LOAD 段补丁失败。"; }
        cat "$MODPATH/common/f35.bin" >> "$TMP_FILE" || { rm -f "$TMP_FILE"; abort "! 追加内嵌代码段失败。"; }
        ;;
    "$V170_SHA256")
        [ -f "$MODPATH/common/f35.bin" ] || abort "! 缺少内嵌代码段 common/f35.bin。"
        ui_print "- 检测到当前 $TARGET 为 v1.7.0，正在增量更新内嵌画幅修复代码段..."
        $DD if="$TARGET" of="$TMP_FILE" bs=4096 count=1416 2>/dev/null || { rm -f "$TMP_FILE"; abort "! 读取 $TARGET 失败。"; }
        printf '\363\003\024\052' | $DD of="$TMP_FILE" bs=1 seek="$PATCH_FILTER_UV_OFFSET" conv=notrunc 2>/dev/null || { rm -f "$TMP_FILE"; abort "! 写入滤镜调色盘色偏补丁失败。"; }
        printf '\001\000\000\000\005\000\000\000\000\200\130\000\000\000\000\000\000\100\133\000\000\000\000\000\000\100\133\000\000\000\000\000\330\161\000\000\000\000\000\000\330\161\000\000\000\000\000\000\000\100\000\000\000\000\000\000' | $DD of="$TMP_FILE" bs=1 seek="$PATCH_PHDR_LOAD_OFFSET" conv=notrunc 2>/dev/null || { rm -f "$TMP_FILE"; abort "! 写入 ELF LOAD 段补丁失败。"; }
        cat "$MODPATH/common/f35.bin" >> "$TMP_FILE" || { rm -f "$TMP_FILE"; abort "! 追加内嵌代码段失败。"; }
        ;;
    "$V180_SHA256"|"$V190_PREV_SHA256"|"$V190_PREV2_SHA256"|"$V190_PREV3_SHA256"|"$V190_PREV4_SHA256"|"$V190_SHA256"|"$V191_PREV_SHA256"|"$V191_PREV2_SHA256"|"$V191_PREV3_SHA256"|"$V191_PREV4_SHA256"|"$V191_PREV5_SHA256")
        [ -f "$MODPATH/common/f35.bin" ] || abort "! 缺少内嵌代码段 common/f35.bin。"
        ui_print "- 检测到当前 $TARGET 为旧版 v1.8.0/v1.9.0，正在增量更新内嵌代码段至 v1.9.1..."
        $DD if="$TARGET" of="$TMP_FILE" bs=4096 count=1416 2>/dev/null || { rm -f "$TMP_FILE"; abort "! 读取 $TARGET 失败。"; }
        printf '\363\003\024\052' | $DD of="$TMP_FILE" bs=1 seek="$PATCH_FILTER_UV_OFFSET" conv=notrunc 2>/dev/null || { rm -f "$TMP_FILE"; abort "! 写入滤镜调色盘色偏补丁失败。"; }
        printf '\001\000\000\000\005\000\000\000\000\200\130\000\000\000\000\000\000\100\133\000\000\000\000\000\000\100\133\000\000\000\000\000\330\161\000\000\000\000\000\000\330\161\000\000\000\000\000\000\000\100\000\000\000\000\000\000' | $DD of="$TMP_FILE" bs=1 seek="$PATCH_PHDR_LOAD_OFFSET" conv=notrunc 2>/dev/null || { rm -f "$TMP_FILE"; abort "! 写入 ELF LOAD 段补丁失败。"; }
        cat "$MODPATH/common/f35.bin" >> "$TMP_FILE" || { rm -f "$TMP_FILE"; abort "! 追加内嵌代码段失败。"; }
        ;;
    "$PATCHED_SHA256")
        ui_print "- 检测到当前 $TARGET 已是 v1.9.1 修补状态，正在复制..."
        cp -f "$TARGET" "$TMP_FILE" || { rm -f "$TMP_FILE"; abort "! 复制 $TARGET 失败。"; }
        ;;
    *)
        abort "! $TARGET 的 SHA-256 ($CUR_SHA256) 与目标版本不匹配，已中止安装。"
        ;;
esac

NEW_SHA256=$(calc_sha256 "$TMP_FILE")
if [ "$NEW_SHA256" != "$PATCHED_SHA256" ]; then
    rm -f "$TMP_FILE"
    abort "! 修补后 SHA-256 校验失败: $NEW_SHA256 (期望 $PATCHED_SHA256)"
fi

mv -f "$TMP_FILE" "$OUT_FILE" || { rm -f "$TMP_FILE"; abort "! 写入目标文件失败: $OUT_FILE"; }

VENDOR_CTX=$(get_selinux_ctx "/vendor" "u:object_r:vendor_file:s0")
VENDOR_FW_CTX=$(get_selinux_ctx "/vendor/framework" "u:object_r:vendor_framework_file:s0")
QCOS_CTX=$(get_selinux_ctx "/vendor/framework/qcos" "u:object_r:same_process_hal_file:s0")
TARGET_CTX=$(get_selinux_ctx "$TARGET" "u:object_r:same_process_hal_file:s0")

set_perm "$MODPATH/system" 0 0 0755 "u:object_r:system_file:s0"
set_perm "$MODPATH/system/vendor" 0 0 0755 "$VENDOR_CTX"
set_perm "$MODPATH/system/vendor/framework" 0 0 0755 "$VENDOR_FW_CTX"
set_perm "$MODPATH/system/vendor/framework/qcos" 0 0 0755 "$QCOS_CTX"
set_perm "$OUT_FILE" 0 0 0644 "$TARGET_CTX"

rm -rf "$MODPATH/common"

ui_print "- 修补完成并校验通过: $NEW_SHA256"
ui_print "- 已写入标准 system/vendor 结构，交由当前元模块/Magisk 挂载。"
ui_print "- 权限 0644，SELinux 上下文: $TARGET_CTX"
