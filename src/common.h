#ifndef PH_LINK_H
#define PH_LINK_H
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <commctrl.h>
#include <stdint.h>
#include <wchar.h>
#include <stdio.h>
#include <string.h>
#include <bcrypt.h>
#define PORT 47321
#define APP_TITLE L"PhamHung Link - XT / TINKER"
#define BANNER L"Phần mềm được thiết kế bởi PhamHung\r\nDành cho các tín đồ XT-TINKER\r\nLiên hệ : ZL : 0392771558 Để sử dụng XT- TINKER chính hãng !"
#define MAGIC 0x50484c31u
#define KEYLEN 32
#define NAME_LEN 64
#define CMD_NONE 0
#define CMD_PAUSE_X 1
#define CMD_PAUSE_T 2
#define CMD_PAUSE_ALL 3
#define CMD_START_X 4
#define CMD_START_T 5
#define CMD_START_ALL 6
#define CMD_CLOSE_ALL 7
#define CMD_TRIM 8
#define CMD_UPDATE 9
#define CMD_REBOOT 10
#define CMD_SHUTDOWN 11
#include "resource_policy.h"
#include "tool_sync_policy.h"
#include "game_update_protocol.h"
#include "vram_wire.h"
#include "render_scale.h"
#define CMD_MAX RS_CMD_MAX
#define MAGIC_RESOURCE 0x50484c32u
#define ACK_OK 1
#define ACK_FAIL 2
#pragma pack(push,1)
typedef struct { uint32_t magic; BYTE nonce[32]; } Challenge;
typedef struct { uint32_t magic; BYTE server[32], client[32], device[16]; wchar_t name[NAME_LEN]; uint64_t uptime; uint32_t windows[3], pids[3], automatic[2]; uint64_t ack; uint32_t result; BYTE tag[32]; } Report;
/* Extended report is separately signed and bound to the base report tag. */
typedef struct { BYTE report_tag[32]; uint32_t cpu,ram; uint64_t ram_used,ram_total; uint32_t cpu_mode; BYTE tag[32]; } ResourceReport;
typedef struct { uint32_t magic; BYTE server[32], client[32]; uint64_t id; uint32_t command; BYTE tag[32]; } Reply;
#pragma pack(pop)
BOOL random_bytes(void *p, ULONG n);
BOOL sign_data(const BYTE key[32],const void *p,ULONG len,BYTE out[32]);
BOOL check_tag(const BYTE key[32],const void *p,ULONG len,const BYTE tag[32]);
BOOL key_parse(const wchar_t *s,BYTE out[32]);
void key_hex(const BYTE key[32],wchar_t out[65]);
BOOL io_all(SOCKET s,void *data,int len,BOOL send_mode);
SOCKET connect_ip(const wchar_t *ip);
BOOL trusted_ip(const struct sockaddr_in *a);
HWND ctl(HWND parent,const wchar_t *cls,const wchar_t *text,DWORD style,int id);
void place(HWND h,int x,int y,int w,int ht);
void message(HWND h,const wchar_t *s);
BOOL valid_name(const wchar_t *name);
BOOL valid_ip(const wchar_t *ip);
BOOL save_secret(HKEY root,const wchar_t *sub,const wchar_t *name,const BYTE *data,DWORD n);
BOOL load_secret(HKEY root,const wchar_t *sub,const wchar_t *name,BYTE *data,DWORD n);
BOOL secret_exists(HKEY root,const wchar_t *sub,const wchar_t *name);
void save_window(HWND h,HKEY root,const wchar_t *sub);
void restore_window(HWND h,HKEY root,const wchar_t *sub);
#endif
