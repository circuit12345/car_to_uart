#include <stdint.h>

/*
 * Unique firmware identity.
 * This MUST exist in every valid build.
 * Bootloader will verify this value.
 */

__attribute__((section(".fw_identity"), used))
const uint64_t FW_IDENTITY = 0x4E4553484C495645ULL;
/*
   Hex = "NESHLIVE"
   You can choose any unique value.
*/
