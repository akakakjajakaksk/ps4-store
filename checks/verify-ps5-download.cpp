// Host-only fixture. Built against network.h in a temporary working directory.
#include <stdint.h>
#include <cstdio>
#include <cstring>
#include <cassert>
#include "catalog.h"
#include "network.h"
static int mode=0, step=0, requestNo=0;
extern "C" {
int sceSysmoduleLoadModuleInternal(unsigned){return 0;}
int sceNetPoolCreate(const char*,int,int){return 1;}
int sceNetPoolDestroy(int){return 0;}
int sceSslInit(size_t){return 2;}
int sceSslTerm(int){return 0;}
int sceHttpInit(int,int,size_t){return 3;}
int sceHttpTerm(int){return 0;}
int sceHttpCreateTemplate(int,const char*,int,int){return 4;}
int sceHttpDeleteTemplate(int){return 0;}
int sceHttpCreateConnectionWithURL(int,const char*,int){return 5;}
int sceHttpDeleteConnection(int){return 0;}
int sceHttpCreateRequestWithURL(int,int,const char*,uint64_t){return ++requestNo;}
int sceHttpDeleteRequest(int){return 0;}
int sceHttpSetAutoRedirect(int,int v){assert(!v);return 0;}
int sceHttpSetRecvTimeOut(int,unsigned){return 0;}
int sceHttpSetConnectTimeOut(int,unsigned){return 0;}
int sceHttpSendRequest(int,const void*,size_t){return 0;}
int sceHttpGetStatusCode(int id,int* status){*status=(id==1?302:200);return 0;}
int sceHttpGetAllResponseHeaders(int,unsigned char** header,size_t* n){
    static unsigned char ok[]="HTTP/1.1 302\r\nLocation: https://release-assets.githubusercontent.com/example\r\n";
    static unsigned char bad[]="Location: https://release-assets.githubusercontent.com.example.org/example\r\n";
    *header=(mode==3?bad:ok);*n=strlen((char*)*header);return 0;
}
int sceHttpReadData(int,void* dest,size_t){
    if(step++)return 0;
    memcpy(dest,mode==1?"abb":"abc",3);
    return mode==2?2:mode==4?4:3;
}
}
int main(){
    auto a=catalog[0];
    a.file="exemplo.zip";a.size=3;
    a.digest="ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";
    for(mode=1;mode<=4;mode++){
        step=requestNo=0;
        runDownload(a);
        assert(access("saidas/exemplo.zip",F_OK)!=0 && access("saidas/exemplo.zip.part",F_OK)!=0);
    }
    mode=step=requestNo=0;
    assert(beginFetch(a));bool active=true;int percent=0;const char* msg=nullptr;
    while(active){updateFetch(active,percent,msg);usleep(100);}
    FILE *f=fopen("saidas/exemplo.zip","rb");assert(f);
    char out[4]={};assert(fread(out,1,4,f)==3 && strcmp(out,"abc")==0);fclose(f);
    int old=requestNo;runDownload(a);assert(requestNo==old);
    a.ps5=false;runDownload(a);assert(requestNo==old);
    bool marks[3]={true,false,true};assert(saveMarks(marks,3));
    bool got[3]={};loadMarks(got,3);assert(got[0] && !got[1] && got[2]);
    puts("OK: SHA-256, tamanho, redirecionamento, progresso, arquivo existente, favoritos e plataforma.");
}
