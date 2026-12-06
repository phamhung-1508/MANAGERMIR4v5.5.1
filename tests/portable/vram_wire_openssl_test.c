#include <stdio.h>
#include <stddef.h>
#include <openssl/hmac.h>
#include "vram_wire.h"
#include "resource_policy.h"
#include "tool_sync_policy.h"
#include "game_update_protocol.h"
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);return 1;}}while(0)
static int sign_vram(const unsigned char key[32],const VramReport *v,unsigned char out[32]){unsigned len=0;return HMAC(EVP_sha256(),key,32,(const unsigned char*)v,offsetof(VramReport,tag),out,&len)!=NULL&&len==32;}
int main(void){
 unsigned char n[32];memset(n,0x3a,sizeof(n));resource_mark_challenge(n);tool_mark(n);gu_mark(n);
 CHECK(tool_challenge(n)&&!vram_challenge(n)&&gu_v2_challenge(n));vram_mark(n);CHECK(tool_challenge(n)&&vram_challenge(n)&&gu_v2_challenge(n)&&resource_challenge(n));for(int i=24;i<32;i++)CHECK(n[i]==0x3a);
 CHECK(sizeof(VramReport)==72&&offsetof(VramReport,tag)==40);
 VramReport v={0};unsigned char key[32]={1},tag[32];memset(v.report_tag,0x55,32);v.closed=123;
 CHECK(sign_vram(key,&v,v.tag)&&sign_vram(key,&v,tag)&&!memcmp(v.tag,tag,32));v.closed++;CHECK(sign_vram(key,&v,tag)&&memcmp(v.tag,tag,32));v.closed--;v.report_tag[0]^=1;CHECK(sign_vram(key,&v,tag)&&memcmp(v.tag,tag,32));v.report_tag[0]^=1;key[0]^=1;CHECK(sign_vram(key,&v,tag)&&memcmp(v.tag,tag,32));
 wd_mark(n);CHECK(wd_challenge(n)&&vram_challenge(n)&&tool_challenge(n)&&gu_v2_challenge(n)&&resource_challenge(n));for(int i=24;i<32;i++)CHECK(n[i]==0x3a);
 CHECK(sizeof(HungReport)==72&&offsetof(HungReport,tag)==40);
 HungReport h={0};memset(h.report_tag,0x42,32);h.closed=7;unsigned len=0;
 CHECK(HMAC(EVP_sha256(),key,32,(const unsigned char*)&h,offsetof(HungReport,tag),h.tag,&len)&&len==32);
 h.closed++;CHECK(HMAC(EVP_sha256(),key,32,(const unsigned char*)&h,offsetof(HungReport,tag),tag,&len)&&memcmp(h.tag,tag,32));
 puts("PASS VRAM report wire layout, legacy/new capability markers, SHA-256 HMAC count/tag/key tamper rejection");return 0;
}
