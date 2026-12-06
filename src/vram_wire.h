#ifndef PH_VRAM_WIRE_H
#define PH_VRAM_WIRE_H
#include <stdint.h>
#include <string.h>
/* Existing marker slot, no further reduction of challenge entropy. T51
   negotiates an additional signed frame; older peers use their old layouts. */
#define MAGIC_VRAM_RESOURCE 0x50484c51u
#define MAGIC_VRAM_TOOL 0x50484c52u
#define MAGIC_HUNG_RESOURCE 0x50484c56u
#define MAGIC_HUNG_TOOL 0x50484c57u
static inline int wd_magic(uint32_t m){return m==MAGIC_HUNG_RESOURCE||m==MAGIC_HUNG_TOOL;}
static inline void wd_mark(unsigned char *n){memcpy(n+16,"T56!",4);}
static inline int wd_challenge(const unsigned char *n){return !memcmp(n+16,"T56!",4);}
static inline void vram_mark(unsigned char *n){memcpy(n+16,"T51!",4);}
static inline int vram_challenge(const unsigned char *n){return !memcmp(n+16,"T51!",4)||wd_challenge(n);}
static inline int vram_report_magic(uint32_t magic){return magic==MAGIC_VRAM_RESOURCE||magic==MAGIC_VRAM_TOOL||wd_magic(magic);}
#pragma pack(push,1)
typedef struct {unsigned char report_tag[32];uint64_t closed;unsigned char tag[32];} VramReport;
typedef struct {unsigned char report_tag[32];uint64_t closed;unsigned char tag[32];} HungReport;
#pragma pack(pop)
#endif
