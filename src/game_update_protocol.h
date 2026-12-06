#ifndef PH_GAME_UPDATE_PROTOCOL_H
#define PH_GAME_UPDATE_PROTOCOL_H
#include <stdint.h>
#include <string.h>
#define CMD_GAME_UPDATE 18u
#define CMD_GAME_STOP 19u
#define GU_UNAVAILABLE 0u
#define GU_READY 1u
#define GU_CLOSING 2u
#define GU_RUNNING 3u
#define GU_DONE 4u
#define GU_FAILED 5u
#define GU_HELD 6u
#define GU_NO_OCR 7u
#define GU_CLEANUP_FAILED 8u
#define GU_LAUNCHER 9u
#define GU_LAUNCHER_DOWNLOAD 10u
#define GU_GAME_START 11u
#define GU_GAME_DOWNLOAD 12u
#define GU_STOPPING 13u
#define GU_STOPPED 14u
#define GU_INTERRUPTED 15u
#define GU_V2_BIT 0x1000u
static inline int gu_busy(uint32_t s){return s==GU_CLOSING||s==GU_RUNNING||(s>=GU_LAUNCHER&&s<=GU_STOPPING);}
static inline int gu_terminal(uint32_t s){return (s>=GU_DONE&&s<=GU_CLEANUP_FAILED)||s==GU_STOPPED||s==GU_INTERRUPTED;}
static inline int gu_auto_allowed(int hold,uint32_t s){return !hold&&!gu_busy(s)&&!gu_terminal(s);}
static inline uint32_t gu_exit_state(uint32_t code){return code==0?GU_DONE:code==4?GU_NO_OCR:code==19?GU_CLEANUP_FAILED:(code==10||code==12||code==25||code==26)?GU_INTERRUPTED:GU_FAILED;}
/* Same signed packet layout. New marker replaces (not extends) the old marker. */
static inline void gu_mark(unsigned char *n){memcpy(n+20,"G46!",4);}
static inline int gu_v2_challenge(const unsigned char *n){return !memcmp(n+20,"G46!",4);}
static inline int gu_challenge(const unsigned char *n){return gu_v2_challenge(n)||!memcmp(n+20,"G45!",4);}
static inline uint32_t gu_pack(uint32_t mode,uint32_t state){return (mode&1u)|(state<<8)|GU_V2_BIT;}
static inline uint32_t gu_state(uint32_t mode){return (mode>>8)&15u;}
static inline uint32_t gu_legacy(uint32_t mode){uint32_t s=gu_state(mode);if(s>GU_CLEANUP_FAILED)s=gu_busy(s)?GU_RUNNING:s==GU_STOPPED?GU_HELD:GU_FAILED;return (mode&1u)|(s<<8);}
static inline int gu_mode_valid(uint32_t mode){return !(mode&~0x1f01u)&&((mode&GU_V2_BIT)||gu_state(mode)<=GU_CLEANUP_FAILED);}
static inline int gu_can_stop(int cap,uint32_t state,uint32_t pending){return cap&&state!=GU_STOPPING&&pending!=CMD_GAME_STOP&&(pending==CMD_GAME_UPDATE||(!pending&&(gu_busy(state)||gu_terminal(state))));}
/* Unsigned ticks handle GetTickCount wrap. No wall-clock dependency. */
static inline int gu_elapsed(uint32_t now,uint32_t last,uint32_t limit){return (uint32_t)(now-last)>=limit;}
static inline int gu_window_lost(uint32_t now,uint32_t last,int seen,int slot_requested){return gu_elapsed(now,last,slot_requested?90000u:seen?15000u:90000u);}
static inline uint32_t gu_confirm_exit(uint32_t code,uint32_t stage,int cleanup){return code==0&&stage!=(cleanup?GU_STOPPED:GU_DONE)?26u:code;}
#define GU_STALL_MS 120000u
#define GU_STOP_GRACE_MS 20000u
#define GU_CLEANUP_MS 90000u
/* UI-thread lifecycle decisions; a stop takes precedence over starting update. */
enum { GU_SPAWN_NONE, GU_SPAWN_UPDATE, GU_SPAWN_CLEANUP };
static inline int gu_next_spawn(uint32_t state,int stop,int helper,int closing){if(helper||closing)return GU_SPAWN_NONE;if(stop)return GU_SPAWN_CLEANUP;return state==GU_CLOSING?GU_SPAWN_UPDATE:GU_SPAWN_NONE;}
enum { GU_WATCH_NONE, GU_WATCH_STOP, GU_WATCH_CLEANUP, GU_WATCH_STALL };
static inline int gu_watch(int stop,int cleanup,uint32_t stop_age,uint32_t start_age,uint32_t heartbeat_age){if(cleanup)return start_age>=GU_CLEANUP_MS?GU_WATCH_CLEANUP:GU_WATCH_NONE;if(stop)return stop_age>=GU_STOP_GRACE_MS?GU_WATCH_STOP:GU_WATCH_NONE;return heartbeat_age>=GU_STALL_MS?GU_WATCH_STALL:GU_WATCH_NONE;}
#endif
