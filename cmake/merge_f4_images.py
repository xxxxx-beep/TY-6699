import argparse
import hashlib
import os
import struct
from pathlib import Path


def parse_integer(value: str) -> int:
    return int(value, 0)


def read_vector(image: bytes, offset: int) -> tuple[int, int]:
    if len(image) < offset + 8:
        raise ValueError("image is too small to contain a vector table")
    return struct.unpack_from("<II", image, offset)


def validate_vector(name: str, image: bytes, flash_start: int, flash_end: int) -> None:
    stack_pointer, reset_handler = read_vector(image, 0)
    reset_address = reset_handler & ~1

    stack_in_sram = 0x20000000 <= stack_pointer <= 0x20020000
    stack_in_ccm = 0x10000000 <= stack_pointer <= 0x10010000
    if not (stack_in_sram or stack_in_ccm):
        raise ValueError(f"{name} stack pointer is invalid: 0x{stack_pointer:08X}")
    if (reset_handler & 1) == 0:
        raise ValueError(f"{name} reset handler is not Thumb code: 0x{reset_handler:08X}")
    if not flash_start <= reset_address < flash_end:
        raise ValueError(f"{name} reset handler is outside its flash region: 0x{reset_handler:08X}")


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--bootloader", required=True, type=Path)
    parser.add_argument("--firmware", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument("--firmware-offset", required=True, type=parse_integer)
    parser.add_argument("--flash-base", required=True, type=parse_integer)
    parser.add_argument("--flash-size", required=True, type=parse_integer)
    args = parser.parse_args()

    bootloader = args.bootloader.read_bytes()
    firmware = args.firmware.read_bytes()
    combined_size = args.firmware_offset + len(firmware)

    if len(bootloader) > args.firmware_offset:
        raise ValueError(
            f"bootloader size {len(bootloader)} exceeds firmware offset {args.firmware_offset}"
        )
    if combined_size > args.flash_size:
        raise ValueError(
            f"combined image size {combined_size} exceeds flash size {args.flash_size}"
        )

    validate_vector(
        "bootloader",
        bootloader,
        args.flash_base,
        args.flash_base + args.firmware_offset,
    )
    validate_vector(
        "firmware",
        firmware,
        args.flash_base + args.firmware_offset,
        args.flash_base + args.flash_size,
    )

    combined = bootloader + bytes([0xFF]) * (args.firmware_offset - len(bootloader)) + firmware
    if combined[: len(bootloader)] != bootloader:
        raise ValueError("bootloader prefix validation failed")
    if any(value != 0xFF for value in combined[len(bootloader) : args.firmware_offset]):
        raise ValueError("reserved flash gap is not filled with 0xFF")
    if combined[args.firmware_offset :] != firmware:
        raise ValueError("firmware offset validation failed")

    args.output.parent.mkdir(parents=True, exist_ok=True)
    temporary_output = args.output.with_suffix(args.output.suffix + ".tmp")
    temporary_output.write_bytes(combined)
    os.replace(temporary_output, args.output)

    digest = hashlib.sha256(combined).hexdigest()
    print(
        f"Combined image: BL={len(bootloader)} bytes, FW={len(firmware)} bytes, "
        f"offset=0x{args.firmware_offset:X}, total={len(combined)} bytes"
    )
    print(f"SHA-256: {digest}")


if __name__ == "__main__":
    main()
