/* Execute the exact Agent rename/rollback functions with deterministic failures.
   Mock filesystem: each item has destination, incoming and backup slots. */
#include <stdio.h>
#include <stdint.h>
#include <wchar.h>
#include <string.h>
#include "tool_sync_policy.h"
typedef int BOOL;
#define TRUE 1
#define FALSE 0
#define MOVEFILE_WRITE_THROUGH 8
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);return 1;}}while(0)
static int data[9],kind[9],moves,fail_at;
static int index_of(const wchar_t *path){return path[0]>=L'0'&&path[0]<=L'8'&&!path[1]?(int)(path[0]-L'0'):-1;}
static BOOL ts_missing(const wchar_t *p){int i=index_of(p);return i>=0&&!data[i];}
static BOOL ts_item_state(const wchar_t *p,BOOL dir,int *exists){int i=index_of(p);if(i<0||(data[i]&&kind[i]!=dir))return FALSE;*exists=!!data[i];return TRUE;}
static BOOL MoveFileExW(const wchar_t *from,const wchar_t *to,int flags){int a=index_of(from),b=index_of(to);if(flags!=MOVEFILE_WRITE_THROUGH||a<0||b<0||!data[a]||data[b])return FALSE;if(moves++==fail_at)return FALSE;data[b]=data[a];kind[b]=kind[a];data[a]=0;return TRUE;}
#include "tool_sync_transaction.h"
static const wchar_t *names[3][3]={{L"0",L"1",L"2"},{L"3",L"4",L"5"},{L"6",L"7",L"8"}};
static const int had[3]={1,0,1},isdir[3]={1,0,0};
static const int original[9]={11,21,0,0,22,0,13,23,0};
static void reset(void){memcpy(data,original,sizeof(data));for(int j=0;j<3;j++)for(int k=0;k<3;k++)kind[3*j+k]=isdir[j];moves=0;fail_at=-1;}
static int swap_all(void){for(int j=0;j<3;j++)if(!ts_swap_item(names[j][0],names[j][1],names[j][2],isdir[j],had[j]))return 0;return 1;}
static int restore_all(void){for(int j=2;j>=0;j--)if(!ts_restore_item(names[j][0],names[j][1],names[j][2],isdir[j],had[j]))return 0;return 1;}
int main(void){
 for(int cut=0;cut<=5;cut++)for(int rollback_cut=0;rollback_cut<=5;rollback_cut++){
  reset();fail_at=cut;int committed=swap_all();CHECK(committed==(cut==5));
  moves=0;fail_at=rollback_cut;(void)restore_all();
  /* Recovery is retried after a second failure or restart. */
  moves=0;fail_at=-1;CHECK(restore_all());CHECK(!memcmp(data,original,sizeof(data)));CHECK(restore_all());CHECK(!memcmp(data,original,sizeof(data)));
 }
 reset();CHECK(swap_all());CHECK(data[0]==21&&data[2]==11&&data[3]==22&&data[6]==23&&data[8]==13);CHECK(restore_all());
 reset();kind[1]=0;CHECK(!ts_swap_item(names[0][0],names[0][1],names[0][2],1,1));CHECK(!memcmp(data,original,sizeof(data)));
 puts("PASS actual transaction helpers: 36 swap/rollback interruption pairs, repeated recovery, type mismatch");return 0;
}
