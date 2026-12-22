﻿using System;
using System.IO;
using System.Drawing;
using System.Text;
using System.Collections.Generic;
using System.Linq;
using System.Windows.Forms;

partial class Kit {
    const int ArchiveSize=128*1024;
    const int Core=1151, Side=1284, Mix=2314, FullMix=2432, Tail=Core+Side+Mix;
    // The .pdaw payload retains its old length unless a song actually uses
    // locks. Optional SML1 and PUL1 records follow in that order.
    const int FullProject=Core+Side+FullMix, LockSize=72;
    static int LockOffset(int slot){return 2*8192+0x1504+slot*LockSize;}
    const int PulseSize=168;
    static int PulseOffset(int n){return (5+n/2)*8192+0x1e20+(n%2)*PulseSize;}
    static bool ValidPulse(byte[] p,int pos,int song){
        if(p[pos]!='P'||p[pos+1]!='U'||p[pos+2]!='L'||p[pos+3]!='1'||
           p[pos+4]!=p[song+4]||p[pos+5]!=p[song+5]||
           HashPart(p,pos+8,160)!=p[pos+6]+256*p[pos+7])return false;
        for(int a=pos+8;a<pos+PulseSize;a+=10)for(int x=0;x<16;x++)
            if((p[a+8+x/8]&(1<<(x%8)))!=0&&((p[a+x/2]>>((x%2)*4))&15)>3)return false;
        return true;
    }
    static int BaseSizeFor(int length){
        foreach(int n in new[]{Tail,FullProject}){
            int d=length-n;
            if(d==0||d==LockSize||d==PulseSize||d==PulseSize+LockSize)return n;
        }
        return -1;
    }
    static int BaseSize(byte[] p){
        int n=BaseSizeFor(p.Length);
        return n<0?p.Length:n;
    }
    static bool LockTag(byte[] data,int at){
        return data[at]=='S'&&data[at+1]=='M'&&data[at+2]=='L'&&data[at+3]=='1';
    }
    static bool ValidLocks(byte[] data,int at,int song){
        if(!LockTag(data,at)||data[at+4]!=data[song+4]||data[at+5]!=data[song+5]||
           HashPart(data,at+8,64)!=data[at+6]+256*data[at+7])return false;
        bool used=false;
        for(int i=at+8;i<at+LockSize;i++){
            if((data[i]&15)>13||(data[i]>>4)>13)return false;
            if(data[i]!=0)used=true;
        }
        return used;
    }
    static byte[] CopyWithoutLocks(byte[] source){
        var p=new byte[BaseSize(source)];
        Array.Copy(source,p,p.Length);
        return p;
    }
    // The v9 header covers the legacy payload. The DS trailer has its own checksum.
    static int TrailerHash(byte[] p,int mix=Core+Side){
        int tag=mix+Mix;
        int h=HashPart(p,mix,Mix)^HashPart(p,tag+4,81);
        return p[tag+1]=='S'?h^HashPart(p,tag+85,33):h;
    }
    static bool TrailerTag(byte[] p,int tag){
        return p[tag]=='D'&&(p[tag+1]=='R'||p[tag+1]=='S');
    }
    static bool ValidTrailer(byte[] p,int mix){
        int tag=mix+Mix;
        return TrailerTag(p,tag)&&TrailerHash(p,mix)==p[tag+2]+256*p[tag+3];
    }
    static void RefreshTrailer(byte[] p){
        if(BaseSize(p)==Tail)return;
        int h=TrailerHash(p);
        p[Tail+2]=(byte)h;p[Tail+3]=(byte)(h>>8);
    }
    static void ClearPulseSlides(byte[] p){
        if(BaseSize(p)>Tail)Array.Clear(p,Tail+85,32);
    }
    static int[] Offsets(int n){
        if(n>=17&&n<20){
            int a=15*8192+0x300+(n-17)*0x990;
            return new[]{a,a+1152,(n-5)*8192,LockOffset(n),PulseOffset(n)};
        }
        if(n<0||n>16)throw new Exception("Ranura fuera de rango");
        int b=8192*(n<7?n+5:n-2);
        return new[]{n<7?n*1152:b+0x1300,n<7?8192*(1+n/4)+2048*(n%4):b+0x1780,b+(n<7?0:0x980),LockOffset(n),PulseOffset(n)};
    }
    static int HashPart(byte[] p,int i,int count){
        int h=0x1234;
        while(count-->0)h=(((h<<1)|(h>>15))^p[i++])&65535;
        return h;
    }
    static int SongHash(byte[] p){
        return HashPart(p,8,1143)^HashPart(p,Core,Side)^HashPart(p,Core+Side,Mix);
    }
    static void RefreshSong(byte[] p){
        RefreshTrailer(p);
        int h=SongHash(p),size=BaseSize(p);
        p[4]=(byte)h;p[5]=(byte)(h>>8);
        if(size<p.Length){p[size+4]=p[4];p[size+5]=p[5];}
        if(p.Length-size==PulseSize+LockSize){p[size+LockSize+4]=p[4];p[size+LockSize+5]=p[5];}
    }
    // Same bounds as valid_project and read_song on the cartridge. An editor
    // can recompute a valid checksum for data the ROM would still reject.
    static bool ValidCore(byte[] p){
        for(int i=8;i<520;i++)if(p[i]>96)return false;
        for(int i=1032;i<1048;i+=4)
            if(p[i]>15||p[i+1]>3||p[i+2]>7||p[i+3]>(i==1040?30:9))return false;
        for(int i=1048;i<1064;i++)if(p[i]>(i>=1056&&i<1062?12:7))return false;
        for(int i=1083;i<1115;i++){
            int lo=p[i]&15,hi=p[i]>>4;
            if((lo>7&&lo!=15)||(hi>7&&hi!=15))return false;
        }
        return true;
    }
    static void CheckSong(byte[] p,bool legacyFl=false){
        int size=BaseSize(p);
        if(size!=Tail&&(size!=FullProject||!ValidTrailer(p,Core+Side)))
            throw new InvalidDataException("Extensión de proyecto no válida.");
        if(Encoding.ASCII.GetString(p,0,3)!="PDA"||p[3]!=9||p[6]!=119||p[7]!=4||
           SongHash(p)!=p[4]+256*p[5]||p[1064]<1||p[1064]>16||p[1065]<40||p[1065]>240||
           (p[Core+Side+2217]&127)>6||p[Core+Side+2218]>11||!ValidCore(p)||(!legacyFl&&p[1126]!=0))
            throw new InvalidDataException("Proyecto v9 incompatible o dañado.");
        if(p.Length-size>=PulseSize&&!ValidPulse(p,p.Length-PulseSize,0))throw new InvalidDataException("Datos de pulso incorrectos.");
        if((p.Length-size==LockSize||p.Length-size==LockSize+PulseSize)&&!ValidLocks(p,size,0))throw new InvalidDataException("Datos de Sample Lock dañados.");
    }
    static byte[] ImportProject(byte[] p){
        // Older FL Studio templates padded all twelve title bytes with spaces.
        // Check the original checksums before repairing only that known title.
        bool legacy=p.Length>1126&&p[1126]==' '&&Encoding.ASCII.GetString(p,1115,12)=="FL STUDIO   ";
        CheckSong(p,legacy);
        if(!legacy)return p;
        var copy=(byte[])p.Clone();
        copy[1126]=0;
        RefreshSong(copy);
        return copy;
    }
    static byte[] TransferSong(byte[] sav,int slot,byte[] input){
        if(sav.Length!=ArchiveSize)throw new InvalidDataException("Se necesita un guardado de 128 KiB.");
        int[] at=Offsets(slot);
        int tag=at[2]+Mix,size;
        byte[] p=input;
        if(input==null){
            // The cartridge falls back to the base mix for a stale DR/DS
            // trailer. Never change the original bytes during extraction.
            size=ValidTrailer(sav,at[2])?FullProject:Tail;
            // Older ROMs can reuse a slot without removing its sidecar.
            // As on the cartridge, ignore any stale or damaged lock data.
            p=new byte[size+(ValidLocks(sav,at[3],at[0])?LockSize:0)+(ValidPulse(sav,at[4],at[0])?PulseSize:0)];
        }else{
            p=ImportProject(p); // Validate the entire .pdaw before changing the archive.
            size=BaseSize(p);
        }
        int pulse=p.Length-size>=PulseSize?PulseSize:0;
        int[] lengths={Core,Side,size-Core-Side,p.Length-size-pulse,pulse};
        for(int i=0,j=0;i<lengths.Length;j+=lengths[i++]){
            if(input==null)Array.Copy(sav,at[i],p,j,lengths[i]);
            else Array.Copy(p,j,sav,at[i],lengths[i]);
        }
        if(input==null)return ImportProject(p);
        if(size==Tail)Array.Clear(sav,tag,FullMix-Mix);
        if(lengths[3]==0)Array.Clear(sav,at[3],LockSize);
        if(pulse==0)Array.Clear(sav,at[4],PulseSize);
        sav[15*8192+60+slot]=(byte)(1+p[Tail-1]);
        return p;
    }
    static void Var(List<byte> dest,int v){
        if(v>=128)VarMore(dest,v>>7);
        dest.Add((byte)(v&127));
    }
    static void VarMore(List<byte> dest,int v){
        if(v>=128)VarMore(dest,v>>7);
        dest.Add((byte)(128|(v&127)));
    }
    static int HitByte(byte[] p,int i){return (p[520+2*i]>>4)|(p[521+2*i]&240);}
    static readonly byte[] drums={36,38,42,39,45,49,44,40,46,57};
    static byte[] Midi(byte[] p){
        CheckSong(p);
        var notes=new List<int[]>();
        var form=new List<int>();
        for(int i=0;i<p[1064];i++)for(int r=0;r<=(p[2483+i]>>6);r++)form.Add(i);
        for(int pos=0;pos<form.Count;pos++)for(int ch=0;ch<4;ch++){
            int bar=form[pos];
            int packed=p[1083+8*ch+bar/2],id=(bar%2==0?packed>>4:packed&15);
            if(id>=8)continue;
            for(int t=0;t<16;t++){
                int tick=(pos*16+t)*120,i=id*64+ch*16+t;
                if(p[8+i]>0){
                    int len=Math.Min(16-t,1+(p[520+i]&15));
                    notes.Add(new[]{tick,144+ch,p[8+i]+23,100});
                    notes.Add(new[]{tick+120*len,128+ch,p[8+i]+23,0});
                }
                if(ch!=3)continue;
                for(int k=0;k<10;k++){
                    if((HitByte(p,id*20+k*2+t/8)&(1<<(t%8)))==0)continue;
                    int mod=p[Core+id*160+k*16+t],count=1+(mod>>6);
                    int pitch=k==0?23+((mod&63)==0?25:mod&63):drums[k];
                    int c=k==0?4:9;
                    for(int j=0;j<count;j++){
                        int start=tick+j*120/count;
                        notes.Add(new[]{start,144+c,pitch,100});
                        notes.Add(new[]{start+90/count,128+c,pitch,0});
                    }
                }
            }
        }
        int tempo=60000000/p[1065],last=0;
        var body=new List<byte>{0,255,81,3,(byte)(tempo>>16),(byte)(tempo>>8),(byte)tempo};
        foreach(var n in notes.OrderBy(n=>n[0]).ThenBy(n=>n[1])){
            Var(body,n[0]-last);last=n[0];body.Add((byte)n[1]);body.Add((byte)n[2]);body.Add((byte)n[3]);
        }
        Var(body,form.Count*1920-last);body.AddRange(new byte[]{255,47,0});
        var result=new List<byte>{77,84,104,100,0,0,0,6,0,0,0,1,1,224,77,84,114,107};
        for(int j=24;j>=0;j-=8)result.Add((byte)(body.Count>>j));
        result.AddRange(body);return result.ToArray();
    }
    static bool KnownArchive(byte[] sav){
        // A cartridge can have random bytes in unused slots. Accept settings,
        // any song/template signature (including older versions), or blank RAM.
        if(sav.Length!=ArchiveSize)return false;
        if(sav[15*8192]==81&&sav[15*8192+1]<17)return true;
        for(int i=0;i<20;i++){
            int a=Offsets(i)[0];
            if((sav[a]=='P'||sav[a]==0)&&sav[a+1]=='D'&&sav[a+2]=='A')return true;
        }
        return (sav[0]==0||sav[0]==255)&&sav.All(v=>v==sav[0]);
    }
    static byte[] ReadPocketFile(string path,bool isArchive){
        using(var reader=new BinaryReader(File.OpenRead(path))){
            long size=reader.BaseStream.Length;
            if(isArchive&&size!=ArchiveSize)throw new InvalidDataException("Abre un .sav de Pocket DAW de 128 KiB.");
            if(!isArchive&&(size>ArchiveSize||BaseSizeFor((int)size)<0))
                throw new InvalidDataException("Tamaño de proyecto .pdaw no válido.");
            var data=reader.ReadBytes((int)size);
            if(data.Length!=size)throw new EndOfStreamException("No se pudo leer el archivo completo.");
            if(!isArchive)return ImportProject(data);
            if(!KnownArchive(data))throw new InvalidDataException("No se reconoce este .sav de Pocket DAW.");
            return data;
        }
    }
    static void WriteCopy(string path,byte[] data){
        // Stage beside the destination so File.Move can publish the complete
        // file without replacing an original, even if it appeared mid-export.
        path=Path.GetFullPath(path);
        string temp=Path.Combine(Path.GetDirectoryName(path),Path.GetRandomFileName());
        bool staged=false;
        try{
            using(var file=new FileStream(temp,FileMode.CreateNew,FileAccess.ReadWrite,FileShare.None)){
                staged=true;
                file.Write(data,0,data.Length);
                file.Flush(true);
                file.Position=0;
                using(var reader=new BinaryReader(file))
                    if(file.Length!=data.Length||!reader.ReadBytes(data.Length).SequenceEqual(data))
                        throw new IOException("No se pudo verificar la copia.");
            }
            File.Move(temp,path);
            staged=false;
        }finally{
            if(staged){
                try{File.Delete(temp);}catch(IOException){}catch(UnauthorizedAccessException){}
            }
        }
    }
    static bool SaveNew(byte[] data,string filter,string name){
        using(var f=new SaveFileDialog{Filter=filter,FileName=name,OverwritePrompt=false}){
            while(f.ShowDialog()==DialogResult.OK){
                if(File.Exists(f.FileName)){
                    MessageBox.Show("Ese archivo ya existe. Elige otro nombre para conservar ambas copias.","Pocket DAW");
                    continue;
                }
                WriteCopy(f.FileName,data);
                return true;
            }
            return false;
        }
    }
    readonly List<Control>[] pages={new List<Control>(),new List<Control>(),new List<Control>()};
    readonly Button[] tabs=new Button[3];
    int currentView;
    byte[] archive;
    string archiveName;
    bool archiveDirty;
    Label archiveLabel;
    ListBox songs,templates;
    void View(int index){
        SuspendLayout();currentView=index;
        for(int i=0;i<3;i++){
            foreach(var c in pages[i])c.Visible=i==index;
            tabs[i].BackColor=i==index?orange:slate;tabs[i].ForeColor=i==index?dark:Color.White;
        }
        ResumeLayout();Invalidate();
    }
    void CapturePage(int page,int start){
        for(int i=start;i<Controls.Count;i++)pages[page].Add(Controls[i]);
    }
    ListBox LibraryList(int x,int y,int w,int h){
        var list=new ListBox{BorderStyle=BorderStyle.None,IntegralHeight=false,Bounds=new Rectangle(x,y,w,h),Font=new Font("Consolas",13),BackColor=Color.FromArgb(10,18,28),ForeColor=Color.White};
        Controls.Add(list);return list;
    }
    bool ExportArchive(){
        Pick(false);
        if(!SaveNew(archive,"Game Boy|*.sav",Path.GetFileNameWithoutExtension(archiveName)+"-edit.sav"))return false;
        archiveDirty=false;RefreshArchive();return true;
    }
    bool CloseArchive(){
        if(!archiveDirty)return true;
        var choice=MessageBox.Show("¿Exportar una copia .sav antes de continuar? Si eliges No, se descartarán los cambios.",
            "Pocket DAW",MessageBoxButtons.YesNoCancel,MessageBoxIcon.Warning);
        if(choice!=DialogResult.Yes)return choice==DialogResult.No;
        try{return ExportArchive();}
        catch(Exception ex){MessageBox.Show(ex.Message,"Pocket DAW");return false;}
    }
    static bool HasRecord(byte[] sav,int slot){
        int a=Offsets(slot)[0];
        // The ROM writes the initial P last. A partial header is not free.
        return sav[a]=='P'||(sav[a+1]=='D'&&sav[a+2]=='A');
    }
    void RefreshArchive(){
        archiveLabel.Text=archive==null?"Abre un .sav o empieza un archivo nuevo":archiveName+(archiveDirty?"    /    Sin exportar":"");
        foreach(var list in new[]{songs,templates}){
            int selectedIndex=Math.Max(0,list.SelectedIndex);list.Items.Clear();
            if(archive==null)continue;
            int first=list==songs?0:17;
            for(int j=0;j<(first==0?17:3);j++){
                int n=j+first;string desc="  Libre";
                if(HasRecord(archive,n)){
                    try{
                        byte[] p=TransferSong(archive,n,null);
                        desc="  "+Encoding.ASCII.GetString(p,1115,11).Split((char)0)[0].TrimEnd().PadRight(15)+p[1065].ToString().PadLeft(3)+" BPM";
                        if(archive[Offsets(n)[0]+1126]!=0)desc+="  FL antiguo";
                        else if(BaseSize(p)==Tail&&TrailerTag(archive,Offsets(n)[2]+Mix))desc+="  Extra inválido";
                        else if(BaseSize(p)<p.Length)desc+=p.Length-BaseSize(p)==PulseSize?"  PU":p.Length-BaseSize(p)==LockSize?"  SMP":"  PU+SMP";
                        else if(LockTag(archive,LockOffset(n)))desc+="  SMP inválido";
                    }catch(Exception){desc="  No compatible";}
                }
                list.Items.Add("  "+(j+1).ToString("00")+desc);
            }
            list.SelectedIndex=selectedIndex;
        }
    }
    void OpenArchive(string path){
        var data=path==null?new byte[ArchiveSize]:ReadPocketFile(path,true);
        if(!CloseArchive())return;
        archive=data;archiveName=path==null?"Nuevo.sav":Path.GetFileName(path);archiveDirty=false;RefreshArchive();
    }
    int Pick(bool template){
        int n=(template?templates:songs).SelectedIndex;
        if(archive==null||n<0)throw new Exception("Abre un .sav o pulsa Nuevo.");
        return n+(template?17:0);
    }
    void PutSong(int n,byte[] song){
        if(HasRecord(archive,n)&&MessageBox.Show("¿Sustituir "+(n<17?"la canción "+(n+1):"la plantilla "+(n-16))+" en la copia?","Pocket DAW",MessageBoxButtons.YesNo,MessageBoxIcon.Warning,MessageBoxDefaultButton.Button2)!=DialogResult.Yes)return;
        TransferSong(archive,n,song);archiveDirty=true;RefreshArchive();
    }
    void ExportSong(bool template){
        int n=Pick(template);var p=TransferSong(archive,n,null);
        SaveNew(p,"Pocket DAW|*.pdaw",(template?"Plantilla-":"Cancion-")+(n<17?n+1:n-16)+".pdaw");
    }
    void ImportSong(bool template){
        int n=Pick(template);
        using(var f=new OpenFileDialog{Filter="Pocket DAW|*.pdaw"})if(f.ShowDialog()==DialogResult.OK)PutSong(n,ReadPocketFile(f.FileName,false));
    }
    static void SwapTracks(byte[] sav,int a,int b){
        if(sav.Length!=ArchiveSize)throw new InvalidDataException("Se necesita un guardado de 128 KiB.");
        if(a<0||b<0||a>=17||b>=17||a==b)throw new ArgumentOutOfRangeException();
        int[] left=Offsets(a),right=Offsets(b),sizes={Core,Side,FullMix,LockSize,PulseSize};
        // Check both tracks first. Leave unrecognized or older records untouched.
        foreach(int slot in new[]{a,b}){
            int start=Offsets(slot)[0];
            if(HasRecord(sav,slot))TransferSong(sav,slot,null);
            else if(sav[start]!=0&&sav[start]!=255)throw new Exception("Ranura desconocida.");
        }
        for(int i=0;i<sizes.Length;i++)for(int j=0;j<sizes[i];j++){
            byte tmp=sav[left[i]+j];sav[left[i]+j]=sav[right[i]+j];sav[right[i]+j]=tmp;
        }
        int meta=15*8192+60;
        byte level=sav[meta+a];sav[meta+a]=sav[meta+b];sav[meta+b]=level;
        int active=15*8192+1;
        // A blank archive has no active slot until the ROM sets up its header.
        if(sav[active-1]!=81)return;
        if(sav[active]==a)sav[active]=(byte)b;
        else if(sav[active]==b)sav[active]=(byte)a;
    }
    static void ClearSlot(byte[] sav,int n){
        if(sav.Length!=ArchiveSize)throw new InvalidDataException("Se necesita un guardado de 128 KiB.");
        int[] at=Offsets(n);
        Array.Clear(sav,at[0],Core);Array.Clear(sav,at[1],Side);
        Array.Clear(sav,at[2],FullMix);Array.Clear(sav,at[3],LockSize);Array.Clear(sav,at[4],PulseSize);
        sav[15*8192+60+n]=0;
    }
    void MoveTrack(int delta){
        int from=Pick(false),to=from+delta;
        if(to<0||to>=17)return;
        SwapTracks(archive,from,to);archiveDirty=true;RefreshArchive();songs.SelectedIndex=to;
    }
    void ProjectTools(){
        int start=Controls.Count;
        B("Abrir .sav",24,90,150,delegate{using(var f=new OpenFileDialog{Filter="Pocket DAW|*.sav"})if(f.ShowDialog()==DialogResult.OK)OpenArchive(f.FileName);});
        B("Nuevo",184,90,108,delegate{OpenArchive(null);});
        archiveLabel=L("",314,99,510,11,Color.White);
        var save=B("Exportar copia .sav",839,90,217,delegate{ExportArchive();});save.BackColor=orange;save.ForeColor=dark;
        L("PLAYLIST / 17",24,162,225,14,lime);
        B("Subir",265,152,119,delegate{MoveTrack(-1);});
        B("Bajar",394,152,119,delegate{MoveTrack(1);});
        L("MIS PLANTILLAS    /    03",564,162,490,14,lime);
        songs=LibraryList(24,206,489,358);templates=LibraryList(564,206,492,108);
        B("Importar .pdaw",24,580,239,delegate{ImportSong(false);});
        B("Extraer .pdaw",274,580,239,delegate{ExportSong(false);});
        B("Importar .pdaw",564,327,240,delegate{ImportSong(true);});
        B("Extraer .pdaw",816,327,240,delegate{ExportSong(true);});
        L("COPIAR ENTRE RANURAS",564,397,480,12,orange);
        L("Selecciona una fila de cada lista.",564,426,490,11,Color.White);
        B("Canción  >  Plantilla",564,468,240,delegate{int from=Pick(false);PutSong(Pick(true),TransferSong(archive,from,null));});
        B("Plantilla  >  Canción",816,468,240,delegate{int from=Pick(true);PutSong(Pick(false),TransferSong(archive,from,null));});
        B("Eliminar plantilla seleccionada",564,580,492,delegate{
            int n=Pick(true);
            if(MessageBox.Show("¿Eliminar la plantilla "+(n-16)+" de la copia?","Pocket DAW",MessageBoxButtons.YesNo,MessageBoxIcon.Warning,MessageBoxDefaultButton.Button2)!=DialogResult.Yes)return;
            ClearSlot(archive,n);
            archiveDirty=true;RefreshArchive();
        }).ForeColor=Color.LightSalmon;
        L("Ordena las canciones con Subir y Bajar. Exporta una copia .sav para usar ese orden en la consola.",24,639,1032,11,Color.LightGray);
        RefreshArchive();CapturePage(1,start);start=Controls.Count;
        var slot=new NumericUpDown{Minimum=1,Maximum=17,Value=1,BackColor=slate,ForeColor=Color.White};
        slot.SetBounds(258,104,75,35);Controls.Add(slot);
        L("Ranura de canción",32,104,215,13,Color.White);
        L("Origen: .sav o .pdaw",365,105,350,11,Color.LightGray);
        RenderButton(slot);
        L("MIDI",32,180,480,18,lime);L("LSDj",566,180,480,18,lime);
        L("MIDI  >  Pocket DAW",32,250,475,14,Color.White);
        L("Elige un .sav base y un MIDI.",32,292,470,11,Color.LightGray);
        L("Pocket DAW  >  MIDI",32,434,470,14,Color.White);
        L("Elige un .sav para extraer la ranura.",32,476,480,11,Color.LightGray);
        L("LSDj  >  Pocket DAW",566,250,470,14,Color.White);
        L("Selecciona un proyecto LSDj.",566,292,470,11,Color.LightGray);
        L("Pocket DAW  >  LSDj",566,434,470,14,Color.White);
        L("Usa un .pdaw y una base .lsdsng.",566,476,470,11,Color.LightGray);
        LSDJButton(slot);MidiButton(slot);
        B("Exportar MIDI",32,524,462,delegate{
            using(var f=new OpenFileDialog{Filter="Pocket DAW|*.sav"})if(f.ShowDialog()==DialogResult.OK)
                SaveNew(Midi(TransferSong(ReadPocketFile(f.FileName,true),(int)slot.Value-1,null)),"MIDI|*.mid",Path.GetFileNameWithoutExtension(f.FileName)+".mid");
        });
        FlButtons(slot);
        CapturePage(2,start);
        for(int i=0;i<3;i++){
            int j=i;tabs[i]=B(new[]{"Samples","Canciones y plantillas","MIDI / FLP / LSDj"}[i],346+i*238,14,230,delegate{View(j);});
        }
        View(0);
    }
}
