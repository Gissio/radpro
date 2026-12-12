/*
 * CMSIS compatibility header for the Fudan FM33LC0xx
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 *
 * fm33lc0xx.h and system_fm33lc0xx.h are FMSH's device headers, unmodified
 * (FM33LC0XX Keil examples V0.45). core_cm0plus.h, cmsis_compiler.h,
 * cmsis_gcc.h and cmsis_version.h are ARM's CMSIS 5.5.1 core headers,
 * unmodified (Apache-2.0).
 */

#ifndef _FM33_H_
#define _FM33_H_

// Get bits
#define get_bits(reg, bits) ((reg) & (bits))

// Modify bitfield
#define modify_bits(reg, msk, val) (reg) = (((reg) & ~(msk)) | (val))

// Set bitfield
#define set_bits(reg, bits) (reg) = ((reg) | (bits))

// Clear bitfield
#define clear_bits(reg, bits) (reg) = ((reg) & ~(bits))

// Wait until bitfield set
#define wait_until_bits_set(reg, bits) while (get_bits(reg, bits) == 0)

// Wait until bitfield clear
#define wait_until_bits_clear(reg, bits) while (get_bits(reg, bits) != 0)

// Wait until bitfield achieves a value
#define wait_until_bits_value(reg, bits, val) while (get_bits(reg, bits) != (val))

// Get bit value
#define get_bitvalue(pos) (1 << (pos))

// The device header names the core revision __CM0_REV, but the CPU is a
// Cortex-M0+ (VTOR present) and uses CMSIS core_cm0plus.h
#define __CM0PLUS_REV 0x0100U

#include "fm33lc0xx.h"

#endif
