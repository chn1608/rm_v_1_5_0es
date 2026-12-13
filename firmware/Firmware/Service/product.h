#ifndef CHEN_SERVICE_PRODUCT_H
#define CHEN_SERVICE_PRODUCT_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Machine readable product identity, V1.5.0ES.
 *
 * The numeric firmware version is 1.5.0, identical to the vehicle build, so the
 * version bytes alone cannot tell the two images apart. The PRODUCT command
 * (0x0F -> 0x8F) answers a fixed 16 byte record that names the product, the
 * hardware revision it was built for and the build profile. Hosts must show the
 * ES name only when this record says ES; a numeric match is not enough.
 *
 *   0..7   ASCII "V150ES\0\0"
 *   8      product kind: 1 = ES bench, 2 = vehicle (reserved)
 *   9      hardware plan revision: 32 = V3.2
 *   10     build profile: 1 SIM, 2 ES, 3 RUN
 *   11     build flags: bit0 = simulated devices
 *   12..15 build date code, e.g. 0x20261213
 */
#define PRODUCT_RECORD_BYTES 16u
#define PRODUCT_KIND_ES 1u
#define PRODUCT_HW_V32 32u
#define PRODUCT_NAME "V1.5.0ES"

const uint8_t *product_record(void);
size_t product_encode(uint8_t out[PRODUCT_RECORD_BYTES]);
/* Human readable, e.g. "V1.5.0ES hw V3.2 ES". */
const char *product_name(void);
uint8_t product_profile(void);
bool product_is_es(void);

#endif
