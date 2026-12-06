#ifndef PH_TOOL_SYNC_TRANSACTION_H
#define PH_TOOL_SYNC_TRANSACTION_H
/* Included after ts_item_state and ts_missing; uses only validated paths and rename. */
static BOOL ts_swap_item(const wchar_t *dst,const wchar_t *incoming,const wchar_t *backup,BOOL dir,int had){
 int a,b;return ts_item_state(dst,dir,&a)&&a==had&&ts_item_state(incoming,dir,&b)&&b&&ts_missing(backup)&&(!had||MoveFileExW(dst,backup,MOVEFILE_WRITE_THROUGH))&&MoveFileExW(incoming,dst,MOVEFILE_WRITE_THROUGH);
}
static BOOL ts_restore_item(const wchar_t *dst,const wchar_t *incoming,const wchar_t *backup,BOOL dir,int had){
 int a,b,c;if(!ts_item_state(dst,dir,&a)||!ts_item_state(backup,dir,&b)||!ts_item_state(incoming,dir,&c))return FALSE;
 int plan=tool_restore_item(had,a,b,c);if(plan<0)return FALSE;
 if((plan==2||plan==3)&&!MoveFileExW(dst,incoming,MOVEFILE_WRITE_THROUGH))return FALSE;
 if((plan==1||plan==2)&&!MoveFileExW(backup,dst,MOVEFILE_WRITE_THROUGH))return FALSE;
 return TRUE;
}
#endif
