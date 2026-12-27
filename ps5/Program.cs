// SPDX-License-Identifier: GPL-3.0-or-later
using System;
using SharpProspero.Application;
using SharpProspero.Graphics;
using SharpProspero.Interop.Pad;
using SharpProspero.Security;
using SharpProspero.Storage;
using SharpProspero.Threading;

internal sealed record Item(string Platform, string Name, string Category, string Description,
    string Version, string Author, string File, string Url, string Digest, int Size, int Side, string Bits);

internal static class Downloads
{
    internal const string Directory = "/data/peppy-store-ps5";
    internal static string Save(Item item)
    {
        if (item.Platform != "PS5" || item.Size <= 0 || item.Size > 80*1024*1024 ||
            item.File.Length == 0 || item.File.Contains('/') || !item.File.EndsWith(".zip", StringComparison.Ordinal) ||
            !item.Url.StartsWith("https://github.com/",StringComparison.Ordinal) || item.Digest.Length != 64)
            return "Entrada inválida.";
        string dest = Directory + "/" + item.File;
        try
        {
            FileSystem.CreateDirectoryRecursive(Directory);
            if (FileSystem.Exists(dest))
                return FileSystem.GetFileSize(dest) == item.Size && Sha256.HashFileHex(dest) == item.Digest
                    ? "Já salvo. SHA-256 conferido." : "Já existe um arquivo diferente. Mantive o original.";
        }
        catch { return "Sem acesso à pasta. Use o QR da versão."; }
        byte[] data;
        try
        {
            using var http = SharpProspero.Platform.HttpClient.Create("Peppy-Store/1.0");
            var response = http.Get(item.Url);
            for (int i=0; i<3 && response.StatusCode is 301 or 302 or 303 or 307 or 308; i++)
            {
                string url = response.Header("Location") ?? "";
                if (!url.StartsWith("https://release-assets.githubusercontent.com/",StringComparison.Ordinal)
                    && !url.StartsWith("https://objects.githubusercontent.com/",StringComparison.Ordinal))
                    return "Destino não autorizado. Use o QR.";
                response = http.Get(url);
            }
            if (response.StatusCode != 200) return "HTTP " + response.StatusCode + ". Use o QR.";
            data = response.Body;
        }
        catch { return "Falha de conexão. Use o QR da versão."; }
        if (data.Length != item.Size || Sha256.HashHex(data) != item.Digest)
            return "Tamanho ou SHA-256 incorreto. Download descartado.";
        string temp = dest + ".part";
        try
        {
            if (FileSystem.Exists(temp)) return "Arquivo .part existente. Nada foi substituído.";
            FileSystem.WriteAllBytes(temp,data);
            if (FileSystem.GetFileSize(temp) != item.Size || Sha256.HashFileHex(temp) != item.Digest)
                throw new InvalidOperationException();
            if (FileSystem.Exists(dest)) throw new InvalidOperationException();
            FileSystem.Move(temp,dest);
            return "ZIP salvo e conferido. Sem instalação automática.";
        }
        catch
        {
            try { if (FileSystem.Exists(temp)) FileSystem.DeleteFile(temp); } catch { }
            return "Erro ao salvar. Confira o espaço e a permissão.";
        }
    }
}

internal sealed class Peppy : ProsperoApp
{
    static readonly Color Bg = new(0xff0b0f17), Tile = new(0xff141e2e), Ink = new(0xfff6f9ff),
        Dim = new(0xffa6bad4), Blue = new(0xff73b7ff), Accent = new(0xff75e1cd),
        Focus = new(0xff203e68), Border = new(0xff273650);
    readonly int[] selection = new int[2];
    readonly bool[] favorites = new bool[Catalog.All.Length];
    readonly int[] visible = new int[Catalog.All.Length];
    int tab, count, jobIndex = -1;
    bool confirm, favoritesOnly, dirty = true;
    BackgroundOperation<string>? job;
    string result = "";
    SystemFont? font;
    PngImage? logo;
    Surface canvas;
    int Current => count == 0 ? -1 : visible[selection[tab]];
    const string Marks = Downloads.Directory + "/favoritos.txt";

    protected override void OnLoad()
    {
        try { logo = PngImage.Decode(PackageFile.ReadAllBytes("/app0/sce_sys/icon0.png")); } catch { }
        try { font = SystemFont.Open(); } catch { }
        try {
            if (FileSystem.GetFileSize(Marks) is > 0 and < 16384)
            {
                string saved = FileSystem.ReadAllText(Marks);
                for (int i=0; i<favorites.Length; i++)
                    favorites[i] = saved.Contains("|"+Catalog.All[i].Name+"|",StringComparison.Ordinal);
            }
        } catch { }
        Refresh();
    }

    void Refresh()
    {
        count=0;
        for (int i=0; i<Catalog.All.Length; i++)
            if (Catalog.All[i].Platform == (tab==0 ? "PS5" : "PS4") && (!favoritesOnly || favorites[i]))
                visible[count++]=i;
        if (selection[tab] >= count) selection[tab]=Math.Max(0,count-1);
        dirty=true;
    }

    string notice = "";
    void Mark()
    {
        int i=Current;
        if (i<0) return;
        favorites[i]=!favorites[i];
        Refresh();
        try {
            FileSystem.CreateDirectoryRecursive(Downloads.Directory);
            string saved="";
            for (int j=0; j<favorites.Length; j++) if (favorites[j]) saved+="|"+Catalog.All[j].Name+"|";
            FileSystem.WriteAllText(Marks,saved);
            notice="";
        } catch { notice="Favoritos apenas nesta sessão."; }
    }

    void Input(FrameContext frame)
    {
        bool Hit(ScePadButton key) => frame.Pressed(key);
        if (job != null && job.IsComplete) {
            result=job.Failed ? "Não foi possível concluir a transferência." : job.Result;
            job=null; dirty=true;
        }
        if (confirm)
        {
            if (Hit(ScePadButton.Circle)) { confirm=false; dirty=true; }
            else if (Hit(ScePadButton.Cross)) {
                confirm=false; dirty=true;
                jobIndex=Current;
                Item item=Catalog.All[jobIndex];
                result="Baixando e conferindo o ZIP...";
                try { job=new BackgroundOperation<string>(()=>Downloads.Save(item),"PeppyDownload"); }
                catch { result="Não foi possível iniciar. Use o QR."; }
            }
            return;
        }
        if (Hit(ScePadButton.Options)) {
            if (job==null) frame.RequestExit();
            else { notice="Aguarde o download antes de sair."; dirty=true; }
        }
        else if (Hit(ScePadButton.L1) || Hit(ScePadButton.R1) || Hit(ScePadButton.Left) || Hit(ScePadButton.Right)) {
            tab=1-tab; Refresh();
        }
        else if (Hit(ScePadButton.Triangle) || (favoritesOnly && Hit(ScePadButton.Circle))) {
            favoritesOnly=!favoritesOnly; selection[tab]=0; Refresh();
        }
        else if (count>0 && (Hit(ScePadButton.Up) || Hit(ScePadButton.Down))) {
            selection[tab]=(selection[tab]+count+(Hit(ScePadButton.Up)?-1:1))%count; dirty=true;
        }
        else if (Hit(ScePadButton.Square)) Mark();
        else if (Current>=0 && tab==0 && job==null && Hit(ScePadButton.Cross)) { confirm=true; dirty=true; }
    }

    int Measure(string str,int px)
    {
        if (font==null) return Surface.MeasureText(str,Math.Max(1,px/10));
        if (font.PixelSize!=px) font.PixelSize=px;
        return font.MeasureText(str);
    }
    void Label(string str,int x,int y,int px,Color color,int max=1600)
    {
        if (font==null) { canvas.DrawTextClipped(str,x,y,Math.Max(1,px/10),color,max); return; }
        if (Measure(str,px)>max) {
            while (str.Length>1 && Measure(str+"...",px)>max) str=str[..^1];
            str+="...";
        }
        font.DrawText(canvas,str,x,y,color);
    }
    void Wrap(string str,int x,int y,int max)
    {
        string line="";
        foreach (string word in str.Split(' ')) {
            string candidate=line.Length==0 ? word : line+" "+word;
            if (Measure(candidate,28)>max) { Label(line,x,y,28,Ink,max); y+=40; line=word; }
            else line=candidate;
        }
        Label(line,x,y,28,Ink,max);
    }
    void QR(Item a,int x,int y)
    {
        int m=354/(a.Side+8);
        canvas.FillRoundedRect(x,y,376,376,18,Color.White);
        int offset=(376-m*a.Side)/2;
        for (int i=0;i<a.Bits.Length;i++)
            if (a.Bits[i]=='1') canvas.FillRect(x+offset+i%a.Side*m,y+offset+i/a.Side*m,m,m,new Color(0xff000000));
    }

    void Render()
    {
        canvas.Clear(Bg);
        if (logo!=null) canvas.BlitScaled(logo.AsSurface(),80,47,83,83);
        Label("PEPPY",186,46,40,Ink); Label("S T O R E",188,94,22,Blue);
        for (int i=0;i<2;i++) {
            int x=510+i*172;
            if (tab==i) canvas.FillRoundedRect(x,57,146,64,32,Focus);
            Label(i==0?"PS5":"PS4",x+44,70,30,tab==i?Ink:Dim);
        }
        Label("L1 / R1   Trocar plataforma",900,74,25,Dim);
        Label("PRÉVIA   /   01",1590,72,25,Blue);
        canvas.HLine(80,157,1760,Border);
        Label(favoritesOnly?"Favoritos":"Catálogo",80,195,43,Ink);
        Label(count+" itens",576,211,24,Dim);
        int start=Math.Max(0,selection[tab]-5);
        for (int j=start;j<Math.Min(count,start+6);j++) {
            int i=visible[j], y=286+106*(j-start);
            Item a=Catalog.All[i];
            bool active=i==Current;
            canvas.FillRoundedRect(80,y,620,94,16,active?Focus:Tile);
            if (active) canvas.FillRoundedRect(80,y+15,6,64,3,Blue);
            Label(a.Name,113,y+12,29,Ink,487);
            Label(a.Category+"   /   "+a.Version,113,y+54,21,active?Blue:Dim,475);
            if (favorites[i]) Label("FAV",610,y+32,20,Accent);
        }
        canvas.FillRoundedRect(750,200,1090,712,26,Tile);
        if (Current<0) {
            Label("Nenhum favorito nesta plataforma",810,395,40,Ink);
            Label("Triângulo volta ao catálogo. Quadrado marca um item.",810,478,28,Blue);
        } else {
            Item a=Catalog.All[Current];
            Label(a.Platform+"    /    "+a.Category.ToUpperInvariant(),810,252,24,Blue);
            Label(a.Name,810,301,54,Ink,950);
            Label(a.Author+"    /    "+a.Version,810,388,26,Accent,500);
            Wrap(a.Description,810,454,515);
            QR(a,1380,381);
            Label("Página da versão",1436,778,26,Dim,354);
            if (tab==0) {
                string size=(a.Size/1000000)+","+((a.Size/100000)%10)+" MB";
                canvas.FillRoundedRect(810,661,508,70,34,confirm ? Accent : Blue);
                Label(confirm?"X   Confirmar     O   Voltar":job!=null?"Transferência em andamento":"X   Baixar ZIP    /    "+size,842,679,26,Bg,450);
                Label(Downloads.Directory,810,752,22,Dim,540);
                Label(a.File,810,786,22,Dim,545);
                Label(jobIndex==Current && !confirm ? result : "O ZIP fica salvo para instalação manual.",810,850,25,Accent,960);
            } else {
                Label("Somente consulta",810,676,32,Blue);
                Wrap("Leia o QR pelo celular para ver a edição de PS4 no GitHub.",810,736,490);
            }
        }
        canvas.HLine(80,943,1760,Border);
        Label("Cima / Baixo   Navegar       Quadrado   Marcar       Triângulo   "+(favoritesOnly?"Ver todos":"Favoritos")+"       Options   Sair",80,971,25,Ink,1300);
        Label(notice,1380,974,21,Dim,460);
    }

    // Draw text only when the selection or transfer changes. Each frame gets a full copy.
    readonly uint[] cache = new uint[1920*1080];
    protected override unsafe void OnFrame(FrameContext context)
    {
        Input(context);
        fixed (uint* pixels=cache) {
            canvas=new Surface(pixels,1920,1080);
            if (dirty) {
                try { Render(); } catch when (font!=null) { font.Dispose(); font=null; Render(); }
                dirty=false;
            }
            context.Surface.Blit(canvas,0,0);
            canvas=default;
        }
    }
    protected override void OnUnload() { font?.Dispose(); logo?.Dispose(); }
}

internal static class Program
{
    static void Main() { using var app=new Peppy(); app.Run(); }
}
