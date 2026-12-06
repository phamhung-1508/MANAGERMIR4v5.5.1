#ifndef PH_RESOURCE_POLICY_H
#define PH_RESOURCE_POLICY_H
#include <stdint.h>
#include <string.h>
#define PH_UNKNOWN_PERCENT UINT32_MAX
#define PH_COLUMN_COUNT 15
/* Legacy command numbers 12/13 belong to the retired V4.0 updater. */
#define CMD_CPU_OPTIMIZE 14
#define CMD_RAM_CPU 15
#define CMD_CPU_RESTORE 16
static inline int resource_command(uint32_t cmd){return cmd>=CMD_CPU_OPTIMIZE&&cmd<=CMD_CPU_RESTORE;}
static inline uint32_t resource_cpu_percent(uint64_t old_idle,uint64_t old_kernel,uint64_t old_user,uint64_t idle,uint64_t kernel,uint64_t user){
 if(idle<old_idle||kernel<old_kernel||user<old_user)return PH_UNKNOWN_PERCENT;
 uint64_t k=kernel-old_kernel,u=user-old_user,i=idle-old_idle;if(UINT64_MAX-k<u)return PH_UNKNOWN_PERCENT;
 uint64_t t=k+u;if(!t||i>t)return PH_UNKNOWN_PERCENT;
 return (uint32_t)((100.0*(double)(t-i)/(double)t)+0.5);
}
static inline int resource_percent_valid(uint32_t n){return n<=100||n==PH_UNKNOWN_PERCENT;}
static inline int resource_color(uint32_t n){return n>100?0:n>=85?3:n>=65?2:1;}
static inline int resource_column_order_valid(const int *order,int n){
 if(n!=PH_COLUMN_COUNT&&n!=14&&n!=13)return 0;
 unsigned seen=0;
 for(int i=0;i<n;i++){if(order[i]<0||order[i]>=n)return 0;unsigned bit=1u<<order[i];if(seen&bit)return 0;seen|=bit;}
 return 1;
}
/* The challenge remains 32 bytes. A marked challenge still contains 128 bits
   of independent random nonce. Old peers echo the full challenge unchanged. */
static inline int resource_challenge(const unsigned char *nonce){static const unsigned char marker[16]={'P','H','L','-','R','E','S','4','1','-','N','O','N','C','E','!'};return memcmp(nonce,marker,sizeof(marker))==0;}
static inline void resource_mark_challenge(unsigned char *nonce){static const unsigned char marker[16]={'P','H','L','-','R','E','S','4','1','-','N','O','N','C','E','!'};memcpy(nonce,marker,sizeof(marker));}
static inline int resource_data_valid(uint32_t cpu,uint32_t ram,uint64_t used,uint64_t total,uint32_t mode){return resource_percent_valid(cpu)&&resource_percent_valid(ram)&&used<=total&&mode<=1&&((total!=0&&ram<=100)||(total==0&&ram==PH_UNKNOWN_PERCENT&&used==0));}
#endif
