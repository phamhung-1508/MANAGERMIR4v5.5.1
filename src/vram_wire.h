#ifndef PH_VRAM_WIRE_H
#define PH_VRAM_WIRE_H
#include <stdint.h>
#include <string.h>
/* Existing marker slot, no further reduction of challenge entropy. T51
   negotiates an additional signed frame; older peers use their old layouts. */
#define MAGIC_VRAM_RESOURCE 0x50484c51u
#define MAGIC_VRAM_TOOL 0x50484c52u
static inline void vram_mark(unsigned char *n){memcpy(n+16,"T51!",4);}
static inline int vram_challenge(const unsigned char *n){return !memcmp(n+16,"T51!",4);}
static inline int vram_report_magic(uint32_t magic){return magic==MAGIC_VRAM_RESOURCE||magic==MAGIC_VRAM_TOOL;}
#pragma pack(push,1)
typedef struct {unsigned char report_tag[32];uint64_t closed;unsigned char tag[32];} VramReport;
#pragma pack(pop)
#endif
