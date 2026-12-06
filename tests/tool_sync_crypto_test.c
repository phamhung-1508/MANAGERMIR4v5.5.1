#include "common.h"
#include "tool_sync_wire.h"
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);return 1;}}while(0)
int main(void){
 CHECK(sizeof(ToolHeader)==16);CHECK(sizeof(ToolEntry)==12+TOOL_REL*2);
 BYTE key[32]={1};Reply r={0};r.magic=MAGIC;r.id=42;r.command=CMD_TOOL_SYNC;CHECK(random_bytes(r.server,32));CHECK(random_bytes(r.client,32));CHECK(sign_data(key,&r,(ULONG)offsetof(Reply,tag),r.tag));
 HANDLE stop=CreateEventW(NULL,TRUE,FALSE,NULL);CHECK(stop);ToolWire m,a;
 CHECK(tool_wire_open(&m,INVALID_SOCKET,stop,key,&r,TRUE));CHECK(tool_wire_open(&a,INVALID_SOCKET,stop,key,&r,FALSE));
 BYTE plain[8]={1,2,3,4,5,6,7,8},cipher[8],output[8],tag[16],saved[16];ToolHeader h={TF_DATA,8,12};
 CHECK(tool_crypt(&m,&h,plain,cipher,tag,TRUE));memcpy(saved,tag,16);CHECK(tool_crypt(&a,&h,cipher,output,tag,FALSE)&&!memcmp(plain,output,8));
 memcpy(tag,saved,16);cipher[0]^=1;CHECK(!tool_crypt(&a,&h,cipher,output,tag,FALSE));cipher[0]^=1;
 memcpy(tag,saved,16);h.seq++;CHECK(!tool_crypt(&a,&h,cipher,output,tag,FALSE));h.seq--;
 memcpy(tag,saved,16);h.type=TF_DIR;CHECK(!tool_crypt(&a,&h,cipher,output,tag,FALSE));h.type=TF_DATA;
 memcpy(tag,saved,16);CHECK(!tool_crypt(&m,&h,cipher,output,tag,FALSE));
 h.seq++;CHECK(tool_crypt(&a,&h,plain,cipher,tag,TRUE));CHECK(tool_crypt(&m,&h,cipher,output,tag,FALSE)&&!memcmp(plain,output,8));
 tool_wire_close(&a);tool_wire_close(&m);
 /* Real TCP loopback transport: ready, folder, file, data, end, result.
    Both peers use the production framing, direction, sequence and CNG code. */
 WSADATA ws;CHECK(WSAStartup(MAKEWORD(2,2),&ws)==0);
 SOCKET server=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);CHECK(server!=INVALID_SOCKET);
 struct sockaddr_in addr={0};addr.sin_family=AF_INET;addr.sin_addr.s_addr=htonl(INADDR_LOOPBACK);addr.sin_port=0;
 CHECK(bind(server,(struct sockaddr*)&addr,sizeof(addr))==0&&listen(server,1)==0);int alen=sizeof(addr);CHECK(getsockname(server,(struct sockaddr*)&addr,&alen)==0);
 SOCKET client=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);CHECK(client!=INVALID_SOCKET&&connect(client,(struct sockaddr*)&addr,sizeof(addr))==0);
 SOCKET peer=accept(server,NULL,NULL);CHECK(peer!=INVALID_SOCKET);closesocket(server);u_long nonblocking=1;CHECK(ioctlsocket(client,FIONBIO,&nonblocking)==0&&ioctlsocket(peer,FIONBIO,&nonblocking)==0);
 CHECK(random_bytes(r.server,32)&&random_bytes(r.client,32)&&sign_data(key,&r,(ULONG)offsetof(Reply,tag),r.tag));
 CHECK(tool_wire_open(&m,client,stop,key,&r,TRUE)&&tool_wire_open(&a,peer,stop,key,&r,FALSE));
 DWORD code=0,t=0,n=0;CHECK(tool_code(&a,TF_READY,TOOL_OK)&&tool_read_code(&m,TF_READY,&code,1000)&&code==TOOL_OK);
 ToolEntry e={0},got={0};CHECK(!wcscpy_s(e.path,TOOL_REL,L"任意 folder")&&tool_send(&m,TF_DIR,&e,sizeof(e))&&tool_recv(&a,&t,&got,sizeof(got),&n,1000)&&t==TF_DIR&&n==sizeof(got)&&!memcmp(&e,&got,sizeof(e)));
 e.bytes=sizeof(plain);CHECK(!wcscpy_s(e.path,TOOL_REL,L"任意 folder\\file.txt")&&tool_send(&m,TF_FILE,&e,sizeof(e))&&tool_recv(&a,&t,&got,sizeof(got),&n,1000)&&t==TF_FILE&&!memcmp(&e,&got,sizeof(e)));
 CHECK(tool_send(&m,TF_DATA,plain,sizeof(plain))&&tool_recv(&a,&t,output,sizeof(output),&n,1000)&&t==TF_DATA&&n==sizeof(plain)&&!memcmp(plain,output,n));
 CHECK(tool_code(&m,TF_END,TOOL_OK)&&tool_read_code(&a,TF_END,&code,1000)&&code==TOOL_OK);
 CHECK(tool_code(&a,TF_RESULT,TOOL_ERR_STALE)&&tool_read_code(&m,TF_RESULT,&code,1000)&&code==TOOL_ERR_STALE);
 tool_wire_close(&a);tool_wire_close(&m);closesocket(peer);closesocket(client);WSACleanup();CloseHandle(stop);puts("PASS CNG authentication, tamper and real TCP loopback frames");return 0;
}
