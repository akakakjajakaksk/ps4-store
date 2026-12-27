// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <fcntl.h>
#include <initializer_list>
#include <unistd.h>
#include <sys/stat.h>
#include <pthread.h>
#include <strings.h>
extern "C" {
#include "sha256.h"
int sceSysmoduleLoadModuleInternal(unsigned);
int sceNetPoolCreate(const char*,int,int);
int sceNetPoolDestroy(int);
int sceSslInit(size_t);
int sceSslTerm(int);
int sceHttpInit(int,int,size_t);
int sceHttpTerm(int);
int sceHttpCreateTemplate(int,const char*,int,int);
int sceHttpDeleteTemplate(int);
int sceHttpCreateConnectionWithURL(int,const char*,int);
int sceHttpDeleteConnection(int);
int sceHttpCreateRequestWithURL(int,int,const char*,uint64_t);
int sceHttpDeleteRequest(int);
int sceHttpSetAutoRedirect(int,int);
int sceHttpSetRecvTimeOut(int,unsigned);
int sceHttpSetConnectTimeOut(int,unsigned);
int sceHttpSendRequest(int,const void*,size_t);
int sceHttpGetStatusCode(int,int*);
int sceHttpGetAllResponseHeaders(int,unsigned char**,size_t*);
int sceHttpReadData(int,void*,size_t);
}
static bool writeFull(int fd,const void *data,size_t n) {
    auto* p=static_cast<const uint8_t*>(data);
    while(n) {
        auto w=write(fd,p,n);
        if(w<=0) return false;
        p+=w; n-=w;
    }
    return true;
}
static const char marksPath[]="/download0/peppy-fav1";
static bool saveMarks(const bool *v,int n) {
    const char tmp[]="/download0/peppy-fav1.tmp";
    int fd=open(tmp,O_WRONLY|O_CREAT|O_TRUNC|O_NOFOLLOW,0600);
    if(fd<0) return false;
    bool ok=writeFull(fd,v,n) && fsync(fd)==0;
    return close(fd)==0 && ok && rename(tmp,marksPath)==0;
}
static void loadMarks(bool *v,int n) {
    int fd=open(marksPath,O_RDONLY|O_NOFOLLOW);
    if(fd<0) return;
    for(int i=0;i<n;i++) {
        uint8_t b=0;
        if(read(fd,&b,1)!=1) break;
        v[i]=b==1;
    }
    close(fd);
}
struct Web {
    int pool=-1,ssl=-1,http=-1,agent=-1;
    bool start(){
        for(unsigned id: {0x80000009u,0x80000018u,0x8000001Bu}) sceSysmoduleLoadModuleInternal(id);
        pool=sceNetPoolCreate("Peppy",128*1024,0);
        if(pool<0) return false;
        ssl=sceSslInit(1024*1024);
        if(ssl<0) return false;
        http=sceHttpInit(pool,ssl,256*1024);
        if(http<0) return false;
        agent=sceHttpCreateTemplate(http,"PeppyStore/1.0",2,0);
        if(agent<0) return false;
        sceHttpSetRecvTimeOut(agent,20000000);
        sceHttpSetConnectTimeOut(agent,15000000);
        return sceHttpSetAutoRedirect(agent,0)>=0;
    }
    ~Web() {
        if(agent>=0) sceHttpDeleteTemplate(agent);
        if(http>=0) sceHttpTerm(http);
        if(ssl>=0) sceSslTerm(ssl);
        if(pool>=0) sceNetPoolDestroy(pool);
    }
};
struct Request {
    int connection=-1,id=-1;
    ~Request(){ if(id>=0)sceHttpDeleteRequest(id); if(connection>=0)sceHttpDeleteConnection(connection); }
    int get(int agent,const char *url){
        connection=sceHttpCreateConnectionWithURL(agent,url,0);
        if(connection<0)return -1;
        id=sceHttpCreateRequestWithURL(connection,0,url,0);
        int code=0;
        if(id<0 || sceHttpSendRequest(id,nullptr,0)<0 || sceHttpGetStatusCode(id,&code)<0) return -1;
        return code;
    }
    bool destination(char *out,size_t cap){
        unsigned char *headers=nullptr;size_t size=0;
        if(sceHttpGetAllResponseHeaders(id,&headers,&size)<0 || !headers || size>65536) return false;
        const char *p=reinterpret_cast<const char*>(headers);
        for(size_t i=0;i+9<size;++i) {
            if((i && p[i-1]!='\n') || strncasecmp(p+i,"Location:",9)) continue;
            size_t a=i+9;
            while(a<size && (p[a]==' '||p[a]=='\t')) ++a;
            size_t z=a;
            while(z<size && p[z]!='\r' && p[z]!='\n' && p[z]) {
                if((unsigned char)p[z]<=32 || (unsigned char)p[z]>=127 || p[z]=='\\') return false;
                ++z;
            }
            if(z==a || z-a>=cap) return false;
            memcpy(out,p+a,z-a); out[z-a]=0;
            for(auto host:{"https://release-assets.githubusercontent.com/","https://objects.githubusercontent.com/"})
                if(strncmp(out,host,strlen(host))==0) return true;
            return false;
        }
        return false;
    }
};
static int fetchPercent=0,done=0;
static const char* resultText="";
static uint8_t block[65536];
static char address[8192];
static const char* runDownload(const Entry& item) {
    if(!item.ps5 || !item.file[0] || strchr(item.file,'/') || item.size<1 ||
       item.size>80*1024*1024 || strlen(item.digest)!=64 ||
       strncmp(item.url,"https://github.com/",19)) return "Entrada inválida.";
    constexpr const char path[]="/data/peppy-store-ps5";
    char dest[320],temp[340];
    if(snprintf(dest,sizeof(dest),"%s/%s",path,item.file)>=(int)sizeof(dest)) return "Nome muito longo.";
    snprintf(temp,sizeof(temp),"%s.part",dest);
    mkdir(path,0700);
    if(access(dest,F_OK)==0) return "Arquivo já existe. Mantive o original.";
    Web web;
    if(!web.start()) return "Rede indisponível. Use o QR da versão.";
    const char* url=item.url;
    for(int r=0;r<4;++r) {
        Request request;
        int code=request.get(web.agent,url);
        if(code==302 || code==301 || code==303 || code==307 || code==308) {
            if(!request.destination(address,sizeof(address))) return "Redirecionamento recusado. Use o QR.";
            url=address; continue;
        }
        if(code!=200) return "Erro de rede ou HTTPS. Use o QR da versão.";
        int fd=open(temp,O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW,0600);
        if(fd<0) return "Sem acesso à pasta ou arquivo .part existente. Use o QR.";
        SHA256_CTX ctx; sha256_init(&ctx);
        const char *fail=nullptr;
        int n=0;
        while(true) {
            int got=sceHttpReadData(request.id,block,sizeof(block));
            if(got==0) break;
            if(got<0 || got>item.size-n || got>(int)sizeof(block)) { fail="Resposta incompleta ou maior que o esperado."; break; }
            if(!writeFull(fd,block,got)) {fail="Falha ao gravar. Confira o espaço livre.";break;}
            sha256_update(&ctx,block,got);n+=got;
            __atomic_store_n(&fetchPercent,(int)(100LL*n/item.size),__ATOMIC_RELEASE);
        }
        if(!fail && n!=item.size) fail="Tamanho incorreto. Download descartado.";
        uint8_t digest[32];sha256_final(&ctx,digest);
        const char digits[]="0123456789abcdef";
        for(int i=0;i<32 && !fail;++i) {
            if(item.digest[i*2]!=digits[digest[i]>>4] || item.digest[i*2+1]!=digits[digest[i]&15])
                fail="SHA-256 incorreto. Download descartado.";
        }
        if(!fail && fsync(fd)!=0) fail="Erro ao salvar o ZIP.";
        if(close(fd)!=0 && !fail) fail="Erro ao fechar o arquivo.";
        if(!fail && (access(dest,F_OK)==0 || rename(temp,dest)!=0)) fail="Não foi possível guardar o ZIP.";
        if(fail) {unlink(temp);return fail;}
        return "ZIP verificado e salvo em /data/peppy-store-ps5";
    }
    return "Redirecionamentos em excesso.";
}
static void* downloadWorker(void *arg){
    resultText=runDownload(*static_cast<const Entry*>(arg));
    __atomic_store_n(&done,1,__ATOMIC_RELEASE);
    return nullptr;
}
static bool beginFetch(const Entry& entry) {
    __atomic_store_n(&done,0,__ATOMIC_RELEASE);
    __atomic_store_n(&fetchPercent,0,__ATOMIC_RELEASE);
    pthread_t thread;
    if(pthread_create(&thread,nullptr,downloadWorker,const_cast<Entry*>(&entry))!=0)return false;
    pthread_detach(thread); return true;
}
static bool updateFetch(bool &busy,int &progress,const char *&message) {
    if(!busy)return false;
    if(__atomic_load_n(&done,__ATOMIC_ACQUIRE)) {busy=false;message=resultText;return true;}
    int value=__atomic_load_n(&fetchPercent,__ATOMIC_ACQUIRE);
    if(value==progress)return false;
    progress=value; message="Baixando. A verificação é feita antes de salvar.";return true;
}
