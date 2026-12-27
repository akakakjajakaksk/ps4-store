// SPDX-License-Identifier: GPL-3.0-or-later
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "draw.h"
#include "catalog.h"
#ifdef PEPPY_HOST
#include <cassert>
#else
#include "demo_renderer.hpp"
#include "network.h"
extern "C" {
int sceUserServiceInitialize(const void*);
int sceUserServiceGetInitialUser(int*);
int scePadInit();
int scePadOpen(int,int,int,void*);
int scePadReadState(int,void*);
int scePadClose(int);
}
#endif

static constexpr int N=sizeof(catalog)/sizeof(*catalog);
static constexpr uint32_t up=0x10,right=0x20,down=0x40,left=0x80,l1=0x400,r1=0x800,
    triangle=0x1000,circle=0x2000,cross=0x4000,square=0x8000,zoomKey=0x200;
static uint32_t pixels[W*H];
static bool five=true, zoom=false,confirm=false,markedOnly=false, marked[N]={};
static int position[2]={}, visible[N]={}, count=0;
static int transfer=-1, progress=-1;
static const char *message="";
static bool busy=false, online=false, volatileMarks=false;

static void refresh() {
    count=0;
    for(int i=0;i<N;++i)
        if(catalog[i].ps5==five && (!markedOnly || marked[i])) visible[count++]=i;
    if(position[five]>=count) position[five]=count ? count-1 : 0;
}
static int current(){return count ? visible[position[five]] : -1;}
static bool input(uint32_t b) {
    if(!b) return false;
    if(zoom) {
        if(b & (circle|cross|zoomKey)) zoom=false;
    } else if(confirm) {
        if(b & circle) confirm=false;
        else if(b & cross) {
            confirm=false;
            if(five && count && !busy) {
                transfer=current(); progress=0;
#ifdef PEPPY_HOST
                busy=true;
#else
                busy=beginFetch(catalog[transfer]);
#endif
                message=busy?"Conectando...":"Não foi possível iniciar. Use o QR.";
            }
        }
    } else if(b & (l1|r1|left|right)) {five=!five;refresh();}
    else if((b & triangle) || ((b & circle) && markedOnly)) {
        markedOnly=!markedOnly; position[five]=0; refresh();
    } else if(count) {
        if(b & (up|down)) position[five]=(position[five]+count+((b&up)?-1:1))%count;
        else if(b & square) {
            marked[current()]=!marked[current()];
#ifndef PEPPY_HOST
            volatileMarks=!saveMarks(marked,N);
#endif
            refresh();
        } else if((b & zoomKey) || (!five && (b&cross))) zoom=true;
        else if(five && !busy && (b & cross)) confirm=true;
        else return false;
    }
    return true;
}

static void qr(const Entry &e,int x,int y,int size) {
    const int cell=size/(e.width+8), border=(size-e.width*cell)/2;
    roundRect(pixels,x,y,size,size,18,0x80FFFFFF);
    for(int j=0;j<e.width;++j) for(int i=0;i<e.width;++i)
        if(e.bits[j*e.width+i]=='1')
            rect(pixels,x+border+i*cell,y+border+j*cell,cell,cell,0x80000000);
}
static void render() {
    auto *p=pixels;
    rect(p,0,0,W,H,BG);
    if(zoom && count) {
        const Entry &e=catalog[current()];
        text(p,(W-textWidth(e.name,FONT_TITLE))/2,52,e.name,FONT_TITLE,WHITE);
        qr(e,584,132,752);
        text(p,786,960,"Círculo    Voltar à lista",FONT_BODY,BLUE);
        return;
    }
    artwork(p,72,48,72,72,15);
    text(p,168,49,"PEPPY",FONT_TITLE,WHITE);
    text(p,170,89,"S T O R E",FONT_SMALL,MUTED);
    text(p,454,66,"PS5",FONT_CARD,five?WHITE:MUTED);
    text(p,583,66,"PS4",FONT_CARD,!five?WHITE:MUTED);
    roundRect(p,five?454:583,126,61,4,2,BLUE);
    text(p,726,71,"L1 / R1    Trocar plataforma",FONT_SMALL,MUTED);
    pill(p,1572,61,"PRÉVIA   /   01",PANEL,BLUE);
    rect(p,72,147,1776,1,LINE);
    text(p,72,196,markedOnly?"Favoritos":"Catálogo",FONT_HEADING,WHITE);
    char buf[190]={};
    snprintf(buf,sizeof(buf),"%02d  /  %02d",count?position[five]+1:0,count);
    text(p,560,214,buf,FONT_SMALL,MUTED);
    const int start=position[five]<6?0:position[five]-5;
    for(int j=start; j<count && j<start+6; ++j) {
        const int i=visible[j], y=285+(j-start)*108;
        bool active=i==current();
        const Entry &a=catalog[i];
        roundRect(p,72,y,610,96,16,active?0x801F3A60:PANEL);
        if(active) roundRect(p,72,y+16,6,64,3,BLUE);
        textElided(p,102,y+12,a.name,FONT_CARD,WHITE,478);
        snprintf(buf,sizeof(buf),"%s   /   %s",a.category,a.version);
        textElided(p,102,y+54,buf,FONT_SMALL,active?BLUE:MUTED,475);
        if(marked[i]) text(p,601,y+32,"FAV",FONT_SMALL,0x807BDECC);
    }
    gradient(p,726,188,1122,731,26,0x80172338,0x80131925);
    if(count) {
        const Entry& a=catalog[current()];
        pill(p,789,249,five?"PS5":"PS4",0x80213B5C,BLUE);
        text(p,902,254,a.category,FONT_SMALL,BLUE);
        textElided(p,788,313,a.name,FONT_HEADING,WHITE,960);
        snprintf(buf,sizeof(buf),"%s   /   %s",a.author,a.version);
        textElided(p,791,400,buf,FONT_BODY,0x807BDECC,531);
        textWrapped(p,791,466,a.description,FONT_BODY,WHITE,520,5);
        qr(a,1384,387,390);
        text(p,1465,800,"Página da versão",FONT_BODY,MUTED);
        if(five) {
            roundRect(p,789,673,511,67,32,confirm?0x807BDECC:BLUE);
            snprintf(buf,sizeof(buf),"X    Baixar ZIP    /    %s",a.mb);
            if(busy) snprintf(buf,sizeof(buf),"Baixando    %d%%",progress);
            text(p,825,690,confirm?"X  Confirmar     O  Voltar":buf,FONT_BODY,BG);
            if(busy) rect(p,800,754,progress*485/100,5,0x807BDECC);
            textElided(p,791,779,a.file,FONT_SMALL,MUTED,536);
            const char *label=confirm?"O ZIP será salvo sem instalar.":transfer==current()?message:"Destino   /data/peppy-store-ps5";
            textElided(p,791,851,label,FONT_SMALL,0x807BDECC,976);
        } else {
            text(p,791,679,"Somente consulta",FONT_CARD,BLUE);
            textWrapped(p,791,752,"Leia o QR no celular para abrir a versão de PS4 no GitHub.",FONT_BODY,MUTED,508,3);
        }
    } else {
        text(p,785,421,"Nenhum favorito nesta plataforma",FONT_TITLE,WHITE);
        text(p,785,492,"Triângulo volta ao catálogo. Quadrado marca um item.",FONT_BODY,BLUE);
    }
    const char *status=!online?"Conecte um controle para navegar.":busy?catalog[transfer].name:
        volatileMarks?"Favoritos só nesta sessão.":transfer>=0 && transfer!=current()?message:"";
    textElided(p,77,859,status,FONT_SMALL,BLUE,598);
    rect(p,72,959,W-144,1,LINE);
    text(p,72,987,"Cima / Baixo   Navegar        Quadrado   Marcar        Triângulo   Favoritos        R2   Ampliar QR",FONT_BODY,WHITE);
}

#ifdef PEPPY_HOST
int main(int argc,char** argv) {
    online=true; refresh();
    assert(count>=5 && current()==0);
    for(int i=0;i<N;i++) {
        if (catalog[i].ps5!=five) input(r1);
        assert(i==current());
        render();
        if(argc>1) {
            char name[256];
            snprintf(name,sizeof(name),"%s%d.ppm",argv[1],i);
            FILE *file=fopen(name,"wb");assert(file);
            fprintf(file,"P6\n1920 1080\n255\n");
            for(uint32_t c:pixels){fputc(c>>16,file); fputc(c>>8,file); fputc(c,file);}
            fclose(file);
        }
        input(zoomKey); assert(zoom); input(circle); input(down);
    }
    input(cross); assert(zoom && !busy && !confirm); input(circle);
    input(l1);input(square);input(triangle);assert(count==1);
    input(square);input(cross);assert(!count && !confirm);
    input(circle);input(cross);assert(confirm);input(circle);assert(!busy);
    input(cross);input(cross);assert(busy && transfer==0);
    puts("Peppy PS5: controle, plataformas, QR, favoritos e confirmação OK");
}
#else
static int pad=-1, retry=0, failed=0;
static uint32_t previous=0;
const uint32_t *peppy_pixels() noexcept { return pixels; }
bool peppy_tick() noexcept {
    bool dirty=updateFetch(busy,progress,message);
    if(pad<0 && --retry<=0) {
        retry=90; int user=-1;
        if(sceUserServiceGetInitialUser(&user)>=0) pad=scePadOpen(user,0,0,nullptr);
        if(pad>=0) {previous=0; failed=0; dirty=online=true;}
    }
    if(pad>=0) {
        alignas(16) uint32_t sample[256]={};
        if(scePadReadState(pad,sample)>=0) {
            failed=0;
            uint32_t now=(sample[0]&0x80000000u)?0:sample[0];
            if(input(now & ~previous)) dirty=true;
            previous=now;
        } else if(++failed>90) {
            scePadClose(pad); pad=-1; retry=1; online=false; dirty=true;
        }
    }
    if(dirty) render();
    return dirty;
}
static void initial(ps5::demo::Canvas&) noexcept {}
int main() {
    sceUserServiceInitialize(nullptr);
    scePadInit();
    loadMarks(marked,N);
    refresh(); render();
    ps5::demo::run(initial,"Peppy Store");
}
#endif
