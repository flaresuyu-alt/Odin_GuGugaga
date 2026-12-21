# Odin_GuGugaga

适用于 Xiaomi MIX 4（`odin`）HyperOS 4 移植版的 APatch / Magisk / 元模块修复合集。

## 目录结构

```text
Odin_GuGugaga/
├── odin_camera_108m_fix/   # 相机修复模块源码与安装脚本 (v1.6.0)
├── odin_torch_fix/         # 手电筒双灯修复模块与补丁脚本 (v1.0.0)
└── zip/                    # 可直接刷入的模块包
    ├── odin_camera_108m_fix-v1.6.0.zip
    └── odin_torch_fix-v1.0.0.zip
```

## 模块说明

### `odin_camera_108m_fix`（v1.6.0）

- **安装包**：`zip/odin_camera_108m_fix-v1.6.0.zip`（SHA-256：`6bb42d827b3df98d7a71fc763d141c9ee8fc17012af52efb3dfe0c94cbaf071a`）
- **目标文件**：`/vendor/framework/qcos/system-compat.so`
- **修复内容**：
  1. 1 亿像素模式随机失效
  2. 自动夜景 UV 反转偏色
  3. 自动夜景逆时针旋转 90° 与 EXIF 缺失
  4. 第三方 `ACTION_IMAGE_CAPTURE` 确认预览翻转 90°
  5. 水印与 EXIF 缺少 35mm 等效焦距参数（`src/odin_focal35.c` 编译为 `common/f35.bin` 后内嵌至新增 RX 段，不新增任何外部文件）
- **校验哈希**：
  - `ORIG_SHA256`：`a27e91a49356228e12da0d0dfbc4238dbf9c55f5333a3e0fc082f8f2affaba2c`
  - `PATCHED_SHA256`：`2cbcfa5b2e4613aef62e587f9272bd64e66df862b35696ae63dc1666f15ae47e`
- **升级兼容性**：支持从原厂、`v1.0`–`v1.4` 及 `v1.5.0` 直接刷入升级为同一份 `v1.6.0`。安装脚本输出标准 `system/vendor` 结构，兼容 NoMount、Mountify、meta-overlayfs、meta-hybrid_mount、meta-magic_mount-rs 与 Magisk。

### `odin_torch_fix`（v1.0.0）

- **安装包**：`zip/odin_torch_fix-v1.0.0.zip`（SHA-256：`ce4560ac81ebc964825ba643b9e02a7e5a01b74e490f5721bc69510b6a2a859d`）
- **目标文件**：`/vendor/bin/hw/vendor.odin.kc`
- **修复内容**：
  - 修复移植版单灯 500 mA 驱动导致的 1~2 秒过热骤暗问题
  - 恢复原厂双灯对称驱动（`led:torch_0` + `led:torch_1` + `led:switch_2`，默认每路 100 mA，共 200 mA，65°C 平缓安全保护）
  - 保留 1~100 级无级亮度调节与 `persist.vendor.qlp.torch_max_ma`（12~250 mA/路）覆盖
- **校验哈希**：
  - 原始 `vendor.odin.kc`：`6b3ae3f65cc865b36137f7289d3bf6f569f47db72b5721e10e038d19c38f078a`
  - 修补 `vendor.odin.kc`：`7a76868d635c070ea4495a26f0a9d5f0730d69de271402f6342fb58b7164b08e`
- **补丁脚本**：`odin_torch_fix/patch_kc.py`
