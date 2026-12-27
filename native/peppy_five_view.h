// Section for the PS4 client. Intentionally isolated from the PS4 package queue.
#pragma once
static void drawFive(uint32_t* p) {
    const PeppyFive& entry = peppyFive[fiveIndex];
    rect(p, 0, 0, W, H, BG);
    artwork(p, 72, 48, 60, 60, 14);
    text(p, 150, 45, "PEPPY", FONT_TITLE, WHITE);
    text(p, 152, 84, "S T O R E", FONT_SMALL, MUTED);
    text(p, 456, 62, "PS4", FONT_BODY, MUTED);
    text(p, 578, 62, "PS5", FONT_BODY, WHITE);
    roundRect(p, 578, 118, 59, 4, 2, BLUE);
    pill(p, 1580, 55, "SOMENTE CONSULTA", PANEL, BLUE);
    rect(p, 72, 130, W-144, 1, LINE);
    text(p, 72, 189, "Catálogo de PS5", FONT_HEADING, WHITE);
    char label[160];
    snprintf(label, sizeof(label), "%02d  /  %02d", fiveIndex+1, fiveCount);
    text(p, 573, 209, label, FONT_SMALL, MUTED);
    const int start = fiveIndex < 6 ? 0 : fiveIndex-5;
    for (int i=start;i<fiveCount && i<start+6;++i) {
        int y=288+(i-start)*107;
        bool focus = i==fiveIndex;
        roundRect(p, 72, y, 610, 96, 16, focus?0x801F3A60:PANEL);
        if (focus) roundRect(p,72,y+16,6,64,3,BLUE);
        textElided(p,102,y+11,peppyFive[i].name,FONT_CARD,WHITE,555);
        snprintf(label,sizeof(label),"%s   /   %s",peppyFive[i].category,peppyFive[i].version);
        textElided(p,102,y+54,label,FONT_SMALL,focus?BLUE:MUTED,555);
    }
    gradient(p,730,188,1118,722,28,0x80172338,0x80131925);
    pill(p,793,248,"PS5",0x80213B5C,BLUE);
    text(p,900,253,entry.category,FONT_SMALL,BLUE);
    textElided(p,790,315,entry.name,FONT_HEADING,WHITE,982);
    snprintf(label,sizeof(label),"%s   /   %s",entry.author,entry.version);
    textElided(p,793,404,label,FONT_BODY,0x807BDECC,537);
    textWrapped(p,793,480,entry.description,FONT_BODY,WHITE,527,5);
    snprintf(label,sizeof(label),"ZIP   /   %s",entry.mb);
    text(p,793,705,label,FONT_BODY,BLUE);
    textWrapped(p,793,779,"Leia o QR no celular para abrir a página da versão no GitHub.",FONT_SMALL,MUTED,509,3);
    const int side=fiveZoom ? 752 : 388, x=fiveZoom ? (W-side)/2 : 1396, y=fiveZoom ? 131 : 397;
    const int cell=side/(entry.width+8), border=(side-cell*entry.width)/2;
    if (fiveZoom) {
        rect(p,0,0,W,H,BG);
        int w=textWidth(entry.name,FONT_TITLE);
        text(p,(W-w)/2,54,entry.name,FONT_TITLE,WHITE);
    }
    roundRect(p,x,y,side,side,18,0x80FFFFFF);
    for(int j=0;j<entry.width;++j)
        for(int i=0;i<entry.width;++i)
            if (entry.bits[j*entry.width+i]=='1')
                rect(p,x+border+i*cell,y+border+j*cell,cell,cell,0x80000000);
    if (!fiveZoom) text(p,1472,814,"Página da versão",FONT_BODY,MUTED);
    rect(p,72,959,W-144,1,LINE);
    text(p,72,989,fiveZoom?"X  /  Círculo    Voltar":"Cima / Baixo    Navegar         X    Ampliar QR         L2 / Círculo    Voltar ao PS4",FONT_BODY,WHITE);
}
