#include "product.h"
#include "profile.h"
#include "version.h"
#include <string.h>

#ifndef CHEN_BUILD_DATE_CODE
/* YYYYMMDD of the build. Keil and the host build both pass this in; the
 * fallback keeps a standalone compile deterministic. */
#define CHEN_BUILD_DATE_CODE 0x20261213u
#endif

static const uint8_t record[PRODUCT_RECORD_BYTES] = {
    'V', '1', '5', '0', 'E', 'S', 0x00, 0x00,
    PRODUCT_KIND_ES,
    PRODUCT_HW_V32,
    (uint8_t)CHEN_PROFILE,
    (uint8_t)(CHEN_PROFILE == CHEN_SIM ? 0x01u : 0x00u),
    (uint8_t)(CHEN_BUILD_DATE_CODE >> 24),
    (uint8_t)(CHEN_BUILD_DATE_CODE >> 16),
    (uint8_t)(CHEN_BUILD_DATE_CODE >> 8),
    (uint8_t)CHEN_BUILD_DATE_CODE,
};

const uint8_t *product_record(void) { return record; }

size_t product_encode(uint8_t out[PRODUCT_RECORD_BYTES])
{
    if (out == NULL) return 0u;
    memcpy(out, record, PRODUCT_RECORD_BYTES);
    return PRODUCT_RECORD_BYTES;
}

const char *product_name(void) { return PRODUCT_NAME; }

uint8_t product_profile(void) { return (uint8_t)CHEN_PROFILE; }

bool product_is_es(void) { return record[8] == PRODUCT_KIND_ES; }
