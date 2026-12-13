#ifndef CHEN_SERVICE_PARAM_STORE_H
#define CHEN_SERVICE_PARAM_STORE_H
#include <stdbool.h>
#include <stdint.h>
#include "params.h"

/* Parameter persistence, V1.5.0ES.
 *
 * The record is exactly 128 bytes (four 256-bit flash words on the H723):
 *
 *   0   4   magic 'CHEN' as 0x434E564D
 *   4   4   record version: **2** for ES (1 was the V1.5.0 vehicle layout)
 *   8   4   slot sequence (1 based; the highest valid slot wins)
 *   12  4   parameter revision at save time
 *   16  104 the parameter value array
 *   120 4   FNV-1a over bytes 0..119
 *   124 4   0xFFFFFFFF
 *
 * The version bump is deliberate: ES has a different parameter table (21 entries,
 * no pack voltage), so a record written by the vehicle firmware must not be
 * loaded into this image. It fails the version check and the defaults are used.
 *
 * Sector 7 (0x080E0000) is reserved for these records and sits outside the code
 * load region. A save *appends* a record instead of erasing the sector: a write
 * takes about a millisecond, while a 128 KB erase blocks the flash for one to two
 * seconds and would trip the 500 ms watchdog. The sector is erased at boot only,
 * before the scheduler and the watchdog start, and only when it is full - the
 * last valid parameter set is then rewritten as the first record.
 */
#define PARAM_STORE_BYTES 128u
#define PARAM_STORE_MAGIC 0x434E564Du
#define PARAM_STORE_VERSION 2u
#define PARAM_STORE_BASE 0x080E0000u
#define PARAM_STORE_SECTOR 7u
#define PARAM_STORE_SLOTS (0x20000u / PARAM_STORE_BYTES)   /* 1024 records */

unsigned param_store_build(const Params *params, uint8_t out[PARAM_STORE_BYTES]);
bool param_store_parse(const uint8_t in[PARAM_STORE_BYTES], Params *params);

bool param_store_load(Params *params);
bool param_store_save(const Params *params);
bool param_store_ok(void);
uint32_t param_store_saves(void);
/* True when the sector was full at boot and had to be compacted. */
bool param_store_compacted(void);

#endif
