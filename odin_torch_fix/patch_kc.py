#!/usr/bin/env python3
"""Patch vendor.odin.kc to restore stock Odin dual-LED torch logic (100mA x 2)."""

from pathlib import Path
import hashlib
import struct
import subprocess

ROOT = Path(__file__).resolve().parent
ORIG = ROOT / "orig" / "vendor.odin.kc"
OUT = ROOT / "module" / "system" / "vendor" / "bin" / "hw" / "vendor.odin.kc"

EXPECTED_SHA256 = "6b3ae3f65cc865b36137f7289d3bf6f569f47db72b5721e10e038d19c38f078a"
TEXT_DELTA = 0x4000  # file_offset = vaddr - 0x4000 inside .text (0x13200..0x2bf60)


def enc_b(pc: int, target: int) -> int:
    diff = target - pc
    assert diff % 4 == 0
    imm26 = diff >> 2
    assert -(1 << 25) <= imm26 < (1 << 25)
    return 0x14000000 | (imm26 & 0x03FFFFFF)


def enc_bl(pc: int, target: int) -> int:
    diff = target - pc
    assert diff % 4 == 0
    imm26 = diff >> 2
    assert -(1 << 25) <= imm26 < (1 << 25)
    return 0x94000000 | (imm26 & 0x03FFFFFF)


def enc_b_cond(pc: int, target: int, cond: int) -> int:
    diff = target - pc
    assert diff % 4 == 0
    imm19 = diff >> 2
    assert -(1 << 18) <= imm19 < (1 << 18)
    return 0x54000000 | ((imm19 & 0x7FFFF) << 5) | (cond & 0xF)


def enc_adrp(pc: int, target_page: int, rd: int) -> int:
    assert (target_page & 0xFFF) == 0
    delta = (target_page - (pc & ~0xFFF)) >> 12
    assert -(1 << 20) <= delta < (1 << 20)
    imm = delta & 0x1FFFFF
    immlo = imm & 0x3
    immhi = (imm >> 2) & 0x7FFFF
    return 0x90000000 | (immlo << 29) | (immhi << 5) | (rd & 0x1F)


def enc_add_imm64(rd: int, rn: int, imm12: int) -> int:
    assert 0 <= imm12 <= 0xFFF
    return 0x91000000 | (imm12 << 10) | ((rn & 0x1F) << 5) | (rd & 0x1F)


def enc_add_imm32(rd: int, rn: int, imm12: int) -> int:
    assert 0 <= imm12 <= 0xFFF
    return 0x11000000 | (imm12 << 10) | ((rn & 0x1F) << 5) | (rd & 0x1F)


def enc_sub_imm32(rd: int, rn: int, imm12: int) -> int:
    assert 0 <= imm12 <= 0xFFF
    return 0x51000000 | (imm12 << 10) | ((rn & 0x1F) << 5) | (rd & 0x1F)


def enc_cmp_imm32(rn: int, imm12: int) -> int:
    assert 0 <= imm12 <= 0xFFF
    return 0x7100001F | (imm12 << 10) | ((rn & 0x1F) << 5)


def enc_movz32(rd: int, imm16: int) -> int:
    assert 0 <= imm16 <= 0xFFFF
    return 0x52800000 | (imm16 << 5) | (rd & 0x1F)


def enc_mov_reg32(rd: int, rm: int) -> int:
    return 0x2A0003E0 | ((rm & 0x1F) << 16) | (rd & 0x1F)


def enc_and_reg32(rd: int, rn: int, rm: int) -> int:
    return 0x0A000000 | ((rm & 0x1F) << 16) | ((rn & 0x1F) << 5) | (rd & 0x1F)


def enc_cmp_reg32(rn: int, rm: int) -> int:
    return 0x6B00001F | ((rm & 0x1F) << 16) | ((rn & 0x1F) << 5)


def enc_csel32(rd: int, rn: int, rm: int, cond: int) -> int:
    return 0x1A800000 | ((rm & 0x1F) << 16) | ((cond & 0xF) << 12) | ((rn & 0x1F) << 5) | (rd & 0x1F)


NOP = 0xD503201F
RET = 0xD65F03C0
COND_LO = 3   # unsigned <
COND_LT = 11  # signed <


def put_bytes(buf: bytearray, off: int, expected: bytes, replacement: bytes) -> None:
    assert len(expected) == len(replacement), f"len mismatch at {hex(off)}: {len(expected)} != {len(replacement)}"
    actual = bytes(buf[off:off + len(expected)])
    assert actual == expected, f"mismatch at {hex(off)}: {actual!r} != {expected!r}"
    buf[off:off + len(replacement)] = replacement


def put_insns(buf: bytearray, va: int, insns: list[int]) -> None:
    off = va - TEXT_DELTA
    for i, insn in enumerate(insns):
        struct.pack_into("<I", buf, off + i * 4, insn)


def expect_insn(buf: bytearray, va: int, expected: int) -> None:
    off = va - TEXT_DELTA
    actual = struct.unpack_from("<I", buf, off)[0]
    assert actual == expected, f"insn mismatch at {hex(va)}: {hex(actual)} != {hex(expected)}"


def main() -> None:
    raw = ORIG.read_bytes()
    sha = hashlib.sha256(raw).hexdigest()
    assert sha == EXPECTED_SHA256, f"unexpected orig sha256: {sha}"
    buf = bytearray(raw)

    # --- A. .rodata patches (file_offset == vaddr) ---
    put_bytes(
        buf,
        0x6070,
        b"/sys/class/leds/led:switch_0/brightness\x00",
        b"/sys/class/leds/led:switch_2/brightness\x00",
    )

    orig_82d0 = b"thermal torch ON: start=%dmA target=%d therm=%dC (fade-up)\x00"
    new_82d0 = b"torch ON:%d->%d %dC\x00" + b"/sys/class/leds/led:torch_1/brightness\x00"
    assert len(orig_82d0) == 59 and len(new_82d0) == 59
    put_bytes(buf, 0x82D0, orig_82d0, new_82d0)
    assert buf[0x82E4:0x830B] == b"/sys/class/leds/led:torch_1/brightness\x00"

    orig_6e2d = b"torch on level=%d (target %dmA, thermal-adaptive)\x00"
    new_6e2d = b"torch on level=%d (target %dmAx2, dual-led stock)\x00"
    assert len(orig_6e2d) == 50 and len(new_6e2d) == 50
    put_bytes(buf, 0x6E2D, orig_6e2d, new_6e2d)

    # --- B. Verify key original instructions before patching ---
    expect_insn(buf, 0x1EB40, enc_bl(0x1EB40, 0x1E9C4))
    expect_insn(buf, 0x1EB50, enc_bl(0x1EB50, 0x1E9C4))
    expect_insn(buf, 0x1ECE8, enc_bl(0x1ECE8, 0x1E9C4))
    expect_insn(buf, 0x1EFB4, enc_bl(0x1EFB4, 0x1E9C4))
    expect_insn(buf, 0x1EFA0, enc_bl(0x1EFA0, 0x1E9C4))
    expect_insn(buf, 0x1EDEC, enc_movz32(22, 500))
    expect_insn(buf, 0x1EDFC, enc_cmp_imm32(0, 500))
    expect_insn(buf, 0x1ECA0, enc_movz32(9, 100))
    expect_insn(buf, 0x1ECA8, enc_cmp_imm32(8, 100))
    expect_insn(buf, 0x1ECB8, enc_cmp_imm32(26, 100))
    expect_insn(buf, 0x1ED24, enc_cmp_imm32(27, 57))
    expect_insn(buf, 0x1ED3C, enc_add_imm32(8, 20, 10))
    expect_insn(buf, 0x1ED40, enc_cmp_imm32(27, 48))

    # --- B1. Skip duplicate initial thermal read to open code cave 0x1eb5c..0x1ebb0 ---
    put_insns(buf, 0x1EB54, [
        enc_mov_reg32(5, 31),     # 0x1eb54: mov w5, wzr
        enc_b(0x1EB58, 0x1EBB4),  # 0x1eb58: b <L1044>
    ])

    # --- B2. Helper 1: write_dual_torch(x0=torch0_path, w1=ma) at 0x1eb5c..0x1eb8c ---
    put_insns(buf, 0x1EB5C, [
        0xA9BE7BFD,                    # 0x1eb5c: stp x29, x30, [sp, #-0x20]!
        0xA90153F3,                    # 0x1eb60: stp x19, x20, [sp, #0x10]
        enc_mov_reg32(19, 1),          # 0x1eb64: mov w19, w1
        enc_bl(0x1EB68, 0x1E9C4),      # 0x1eb68: bl L1038 (led:torch_0)
        enc_mov_reg32(20, 0),          # 0x1eb6c: mov w20, w0
        enc_adrp(0x1EB70, 0x8000, 0),  # 0x1eb70: adrp x0, 0x8000
        enc_add_imm64(0, 0, 0x2E4),    # 0x1eb74: add x0, x0, #0x2e4 (led:torch_1)
        enc_mov_reg32(1, 19),          # 0x1eb78: mov w1, w19
        enc_bl(0x1EB7C, 0x1E9C4),      # 0x1eb7c: bl L1038 (led:torch_1)
        enc_and_reg32(0, 20, 0),       # 0x1eb80: and w0, w20, w0
        0xA94153F3,                    # 0x1eb84: ldp x19, x20, [sp, #0x10]
        0xA8C27BFD,                    # 0x1eb88: ldp x29, x30, [sp], #0x20
        RET,                           # 0x1eb8c: ret
    ])

    # --- B3. Helper 2: clamp_max_ma at 0x1eb90..0x1ebb0 ---
    put_insns(buf, 0x1EB90, [
        enc_cmp_imm32(0, 12),                # 0x1eb90: cmp w0, #0xc
        enc_b_cond(0x1EB94, 0x1EE0C, COND_LT),  # 0x1eb94: b.lt <L1056> (keep w22=100)
        enc_movz32(8, 250),                  # 0x1eb98: mov w8, #0xfa (250mA/LED max)
        enc_cmp_reg32(0, 8),                 # 0x1eb9c: cmp w0, w8
        enc_csel32(22, 0, 8, COND_LO),       # 0x1eba0: csel w22, w0, w8, lo
        enc_b(0x1EBA4, 0x1EE0C),             # 0x1eba4: b <L1056>
        NOP,                                 # 0x1eba8
        NOP,                                 # 0x1ebac
        NOP,                                 # 0x1ebb0
    ])

    # --- B4. Redirect all 3 led:torch_0 writes to write_dual_torch ---
    put_insns(buf, 0x1EB40, [enc_bl(0x1EB40, 0x1EB5C)])
    put_insns(buf, 0x1ECE8, [enc_bl(0x1ECE8, 0x1EB5C)])
    put_insns(buf, 0x1EFB4, [enc_bl(0x1EFB4, 0x1EB5C)])

    # --- B5. Default per-LED max current = 100mA & prop clamp hook in L1055 ---
    put_insns(buf, 0x1EDEC, [enc_movz32(22, 100)])
    put_insns(buf, 0x1EDFC, [enc_b(0x1EDFC, 0x1EB90), NOP, NOP, NOP])

    # --- B6. Thermal protection: 65C gentle -2mA/50ms, recover <58C +2mA/50ms, floor 50mA/LED ---
    put_insns(buf, 0x1ECA0, [enc_movz32(9, 50)])
    put_insns(buf, 0x1ECA8, [enc_cmp_imm32(8, 50)])
    put_insns(buf, 0x1ECB8, [enc_cmp_imm32(26, 50)])
    put_insns(buf, 0x1ED24, [enc_cmp_imm32(27, 65)])
    put_insns(buf, 0x1ED2C, [enc_sub_imm32(8, 20, 2), NOP, NOP])
    put_insns(buf, 0x1ED3C, [enc_add_imm32(8, 20, 2), enc_cmp_imm32(27, 58)])

    OUT.parent.mkdir(parents=True, exist_ok=True)
    OUT.write_bytes(buf)
    OUT.chmod(0o755)
    out_sha = hashlib.sha256(buf).hexdigest()
    print(f"Wrote {OUT} ({len(buf)} bytes)")
    print(f"orig sha256: {sha}")
    print(f"out  sha256: {out_sha}")

    # --- Disassembly sanity check ---
    dis = subprocess.check_output(
        ["llvm-objdump", "-d", "--start-address=0x1eb38", "--stop-address=0x1ebb8", str(OUT)],
        text=True,
    )
    print("=== DISASM 0x1eb38..0x1ebb8 ===")
    print(dis)
    assert "adrp\tx0, 0x8000" in dis, "adrp target mismatch!"
    assert "add\tx0, x0, #0x2e4" in dis, "add offset mismatch!"
    assert "bl\t0x1eb5c" in dis, "bl helper mismatch!"
    assert "b.lt\t0x1ee0c" in dis, "b.lt L1056 mismatch!"
    assert "b\t0x1ee0c" in dis, "b L1056 mismatch!"

    for rng in [("0x1eca0", "0x1ecc0"), ("0x1ece4", "0x1ecef"), ("0x1ed20", "0x1ed4c"), ("0x1ede8", "0x1ee10"), ("0x1ef94", "0x1efbc")]:
        d2 = subprocess.check_output(
            ["llvm-objdump", "-d", f"--start-address={rng[0]}", f"--stop-address={rng[1]}", str(OUT)],
            text=True,
        )
        print(f"=== DISASM {rng[0]}..{rng[1]} ===")
        print(d2)


if __name__ == "__main__":
    main()
