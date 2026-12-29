#ifndef KERNEL_ASSETS_H
#define KERNEL_ASSETS_H

#include <snes.h>

#define _BMX_ASSET_CHUNK_MID(NAME, IDX, OFFSET_HEX, PATH) \
	extern const u8 NAME##_b##IDX[]; \
	__asm__(".section \".rodata_" #NAME "_b" #IDX "\" superfree\n" #NAME "_b" #IDX ":\n" \
		"    .incbin \"" PATH "\" skip " OFFSET_HEX " read $8000\n" \
		".ends\n")

#define _BMX_ASSET_CHUNK_LAST(NAME, IDX, OFFSET_HEX, PATH) \
	extern const u8 NAME##_b##IDX[]; \
	extern const u8 NAME##_end[]; \
	__asm__(".section \".rodata_" #NAME "_b" #IDX "\" superfree\n" #NAME "_b" #IDX ":\n" \
		"    .incbin \"" PATH "\" skip " OFFSET_HEX "\n" #NAME "_end:\n" \
		".ends\n")

#define bmx_asset(NAME, PATH) \
	extern const u8 NAME[]; \
	extern const u8 NAME##_end[]; \
	__asm__(".section \".rodata_" #NAME "\" superfree\n" #NAME ":\n" \
		"    .incbin \"" PATH "\"\n" #NAME "_end:\n" \
		".ends\n")

#define bmx_asset32(NAME, PATH) bmx_asset(NAME, PATH)

#define bmx_asset64(NAME, PATH) \
	extern const u8 NAME[]; \
	__asm__(".section \".rodata_" #NAME "_b0\" superfree\n" #NAME ":\n" \
		"    .incbin \"" PATH "\" read $8000\n" \
		".ends\n"); \
	_BMX_ASSET_CHUNK_LAST(NAME, 1, "$8000", PATH)

#define bmx_asset96(NAME, PATH) \
	extern const u8 NAME[]; \
	__asm__(".section \".rodata_" #NAME "_b0\" superfree\n" #NAME ":\n" \
		"    .incbin \"" PATH "\" read $8000\n" \
		".ends\n"); \
	_BMX_ASSET_CHUNK_MID(NAME, 1, "$8000", PATH); \
	_BMX_ASSET_CHUNK_LAST(NAME, 2, "$10000", PATH)

#define bmx_asset128(NAME, PATH) \
	extern const u8 NAME[]; \
	__asm__(".section \".rodata_" #NAME "_b0\" superfree\n" #NAME ":\n" \
		"    .incbin \"" PATH "\" read $8000\n" \
		".ends\n"); \
	_BMX_ASSET_CHUNK_MID(NAME, 1, "$8000", PATH); \
	_BMX_ASSET_CHUNK_MID(NAME, 2, "$10000", PATH); \
	_BMX_ASSET_CHUNK_LAST(NAME, 3, "$18000", PATH)

#define bmx_asset160(NAME, PATH) \
	extern const u8 NAME[]; \
	__asm__(".section \".rodata_" #NAME "_b0\" superfree\n" #NAME ":\n" \
		"    .incbin \"" PATH "\" read $8000\n" \
		".ends\n"); \
	_BMX_ASSET_CHUNK_MID(NAME, 1, "$8000", PATH); \
	_BMX_ASSET_CHUNK_MID(NAME, 2, "$10000", PATH); \
	_BMX_ASSET_CHUNK_MID(NAME, 3, "$18000", PATH); \
	_BMX_ASSET_CHUNK_LAST(NAME, 4, "$20000", PATH)

#define bmx_asset192(NAME, PATH) \
	extern const u8 NAME[]; \
	__asm__(".section \".rodata_" #NAME "_b0\" superfree\n" #NAME ":\n" \
		"    .incbin \"" PATH "\" read $8000\n" \
		".ends\n"); \
	_BMX_ASSET_CHUNK_MID(NAME, 1, "$8000", PATH); \
	_BMX_ASSET_CHUNK_MID(NAME, 2, "$10000", PATH); \
	_BMX_ASSET_CHUNK_MID(NAME, 3, "$18000", PATH); \
	_BMX_ASSET_CHUNK_MID(NAME, 4, "$20000", PATH); \
	_BMX_ASSET_CHUNK_LAST(NAME, 5, "$28000", PATH)

#define bmx_asset224(NAME, PATH) \
	extern const u8 NAME[]; \
	__asm__(".section \".rodata_" #NAME "_b0\" superfree\n" #NAME ":\n" \
		"    .incbin \"" PATH "\" read $8000\n" \
		".ends\n"); \
	_BMX_ASSET_CHUNK_MID(NAME, 1, "$8000", PATH); \
	_BMX_ASSET_CHUNK_MID(NAME, 2, "$10000", PATH); \
	_BMX_ASSET_CHUNK_MID(NAME, 3, "$18000", PATH); \
	_BMX_ASSET_CHUNK_MID(NAME, 4, "$20000", PATH); \
	_BMX_ASSET_CHUNK_MID(NAME, 5, "$28000", PATH); \
	_BMX_ASSET_CHUNK_LAST(NAME, 6, "$30000", PATH)

#define bmx_asset256(NAME, PATH) \
	extern const u8 NAME[]; \
	__asm__(".section \".rodata_" #NAME "_b0\" superfree\n" #NAME ":\n" \
		"    .incbin \"" PATH "\" read $8000\n" \
		".ends\n"); \
	_BMX_ASSET_CHUNK_MID(NAME, 1, "$8000", PATH); \
	_BMX_ASSET_CHUNK_MID(NAME, 2, "$10000", PATH); \
	_BMX_ASSET_CHUNK_MID(NAME, 3, "$18000", PATH); \
	_BMX_ASSET_CHUNK_MID(NAME, 4, "$20000", PATH); \
	_BMX_ASSET_CHUNK_MID(NAME, 5, "$28000", PATH); \
	_BMX_ASSET_CHUNK_MID(NAME, 6, "$30000", PATH); \
	_BMX_ASSET_CHUNK_LAST(NAME, 7, "$38000", PATH)

#define bmx_asset_size(NAME) ((u16)((u32)(NAME##_end) - (u32)(NAME)))

#endif
