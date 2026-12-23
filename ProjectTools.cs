﻿using System;
using System.IO;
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
    const int ProdSize=32;
    static int ProdOffset(int n){
        return 8192+(n==0?0x7e0:n<4?0xf90+32*(n-1):n<7?0x1790+32*(n-4):0x1e50+32*(n-7));
    }
    static bool ValidProd(byte[] p,int offset,int song){
        if(p[offset]!=0xb6||p[offset+2]!=p[song+4]||p[offset+3]!=p[song+5]||
           p[offset+30]>=6||p[offset+31]>=3)return false;
        int h=83;
        for(int i=4;i<32;i++)h=(((h<<1)|(h>>7))^p[offset+i])&255;
        return h==p[offset+1];
    }
    static int ExtraSize(int length){return BasicSize(length-ProdSize)>0?ProdSize:0;}
    static int BaseSizeFor(int length){return BasicSize(length-ExtraSize(length));}
    static int BasicSize(int length){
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
            return new[]{a,a+1152,(n-5)*8192,LockOffset(n),PulseOffset(n),ProdOffset(n)};
        }
        if(n<0||n>16)throw new Exception("Slot number is out of range.");
        int b=8192*(n<7?n+5:n-2);
        return new[]{n<7?n*1152:b+0x1300,n<7?8192*(1+n/4)+2048*(n%4):b+0x1780,b+(n<7?0:0x980),LockOffset(n),PulseOffset(n),ProdOffset(n)};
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
        int end=p.Length-ExtraSize(p.Length);
        if(end<p.Length){p[end+2]=p[4];p[end+3]=p[5];}
        if(size<end){p[size+4]=p[4];p[size+5]=p[5];}
        if(end-size==PulseSize+LockSize){p[size+LockSize+4]=p[4];p[size+LockSize+5]=p[5];}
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
            throw new InvalidDataException("Invalid project extension data.");
        if(Encoding.ASCII.GetString(p,0,3)!="PDA"||p[3]!=9||p[6]!=119||p[7]!=4||
           SongHash(p)!=p[4]+256*p[5]||p[1064]<1||p[1064]>16||p[1065]<40||p[1065]>240||
           (p[Core+Side+2217]&127)>6||p[Core+Side+2218]>11||!ValidCore(p)||(!legacyFl&&p[1126]!=0))
            throw new InvalidDataException("This v9 project is incompatible or damaged.");
        int end=p.Length-ExtraSize(p.Length);
        if(end<p.Length&&!ValidProd(p,end,0))throw new InvalidDataException("Damaged production settings.");
        if(end-size>=PulseSize&&!ValidPulse(p,end-PulseSize,0))throw new InvalidDataException("Invalid pulse data.");
        if((end-size==LockSize||end-size==LockSize+PulseSize)&&!ValidLocks(p,size,0))throw new InvalidDataException("Damaged sample lock data.");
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
        if(Packed41(sav))throw new InvalidDataException("This conversion requires a legacy 8-pattern song. Use Save .PD16 for both banks.");
        if(sav.Length!=ArchiveSize)throw new InvalidDataException("A 128 KiB save file is required.");
        int[] at=Offsets(slot);
        int tag=at[2]+Mix,size;
        byte[] p=input;
        if(input==null){
            // The cartridge falls back to the base mix for a stale DR/DS
            // trailer. Never change the original bytes during extraction.
            size=ValidTrailer(sav,at[2])?FullProject:Tail;
            // Older ROMs can reuse a slot without removing its sidecar.
            // As on the cartridge, ignore any stale or damaged lock data.
            p=new byte[size+(ValidLocks(sav,at[3],at[0])?LockSize:0)+(ValidPulse(sav,at[4],at[0])?PulseSize:0)+(ValidProd(sav,at[5],at[0])?ProdSize:0)];
        }else{
            p=ImportProject(p); // Validate the entire .pdaw before changing the archive.
            size=BaseSize(p);
        }
        int extra=ExtraSize(p.Length),pulse=p.Length-size-extra>=PulseSize?PulseSize:0;
        int[] lengths={Core,Side,size-Core-Side,p.Length-size-pulse-extra,pulse,extra};
        for(int i=0,j=0;i<lengths.Length;j+=lengths[i++]){
            if(input==null)Array.Copy(sav,at[i],p,j,lengths[i]);
            else Array.Copy(p,j,sav,at[i],lengths[i]);
        }
        if(input==null)return ImportProject(p);
        if(size==Tail)Array.Clear(sav,tag,FullMix-Mix);
        if(lengths[3]==0)Array.Clear(sav,at[3],LockSize);
        if(extra==0)Array.Clear(sav,at[5],ProdSize);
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
    static bool Packed41(byte[] s){
        return s!=null && s.Length==ArchiveSize && Encoding.ASCII.GetString(s,2816,8)=="PD38V101";
    }
    static int Sum41(byte[] b,int at,int len,int h){
        while(len-->0)h=(((h<<1)|(h>>15))&65535)^b[at++];
        return h;
    }
    static void Word41(byte[] b,int at,int n){b[at]=(byte)n;b[at+1]=(byte)(n>>8);}
    static void Require41(bool ok){
        if(!ok)throw new InvalidDataException("Invalid 16-pattern song or damaged save. Use a backup.");
    }
    static int Dir41(byte[] s,int slot){
        Require41(slot>=0&&slot<20);
        int a=128*slot,b=a+64,found=-1;
        for(int i=a;i<=b;i+=64){
            if(s[i]!=184)continue;
            int len=BitConverter.ToUInt16(s,i+49);
            if(len<1 || len>46*256 || (len+255)/256!=s[i+2] ||
                Sum41(s,i+1,52,0x9357)!=BitConverter.ToUInt16(s,i+53))continue;
            if(found<0 || ((s[i+1]-s[found+1])&255)==1)found=i;
        }
        Require41(found>=0||(s[a]!=184&&s[b]!=184));
        return found;
    }
    static int Sector41(int n){Require41(n<240);return (7+n/30)*8192+(n%30)*256;}
    static byte[] Decode41(byte[] p){
        Require41(p.Length>10&&p.Length<=46*256+10&&Encoding.ASCII.GetString(p,0,8)=="PD16PACK");
        var raw=new byte[11272];int k=10,q=0;
        while(q<raw.Length){
            Require41(k<p.Length);int v=p[k++],n=(v&127)+1;
            Require41(n<=128-q%128 && q+n<=raw.Length && k+((v&128)!=0?1:n)<=p.Length);
            if(v>=128){byte value=p[k++];while(n-->0)raw[q++]=value;}
            else{Array.Copy(p,k,raw,q,n);q+=n;k+=n;}
        }
        Require41(k==p.Length&&Sum41(raw,0,q,0xa521)==BitConverter.ToUInt16(p,8));
        Require41(raw[5152]>=1&&raw[5152]<=16&&raw[10784]>=1&&raw[10784]<=16&&raw[5470]>=40&&raw[5470]<=240);
        return raw;
    }
    static byte[] Extract41(byte[] s,int n){
        int a=Dir41(s,n);if(a<0)throw new InvalidDataException("Empty slot.");
        int len=BitConverter.ToUInt16(s,a+49);var p=new byte[10+len];
        Encoding.ASCII.GetBytes("PD16PACK").CopyTo(p,0);Array.Copy(s,a+51,p,8,2);
        for(int i=0;i<s[a+2];i++)Array.Copy(s,Sector41(s[a+3+i]),p,10+i*256,Math.Min(256,len-i*256));
        Decode41(p);return p;
    }
    static bool[] Validate41(byte[] s,int omit){
        var used=new bool[240];
        for(int j=0;j<20;j++){
            int a=Dir41(s,j);if(a<0)continue;
            Extract41(s,j);
            for(int i=0;i<s[a+2];i++){
                int b=s[a+3+i];Require41(b<240&&!used[b]);used[b]=true;
            }
        }
        if(omit>=0){int a=Dir41(s,omit);if(a>=0)for(int i=0;i<s[a+2];i++)used[s[a+3+i]]=false;}
        return used;
    }
    static void Put41(byte[] s,int n,byte[] p){
        var raw=Decode41(p);var used=Validate41(s,n);
        var tmp=(byte[])s.Clone();int a=128*n,len=p.Length-10;
        Array.Clear(tmp,a,128);tmp[a]=184;tmp[a+2]=(byte)((len+255)/256);
        for(int i=0;i<tmp[a+2];i++){
            int b=Array.IndexOf(used,false);if(b<0)throw new IOException("Song memory full. No changes made.");
            used[b]=true;tmp[a+3+i]=(byte)b;
            Array.Copy(p,10+i*256,tmp,Sector41(b),Math.Min(256,len-256*i));
        }
        Word41(tmp,a+49,len);Array.Copy(p,8,tmp,a+51,2);
        Word41(tmp,a+53,Sum41(tmp,a+1,52,0x9357));
        Array.Copy(raw,5458,tmp,3072+12*n,12);
        Require41(Extract41(tmp,n).SequenceEqual(p));tmp.CopyTo(s,0);
    }
    static bool KnownArchive(byte[] sav){
        if(Packed41(sav)){Validate41(sav,-1);return true;}
        // A cartridge can have random bytes in unused slots. Accept settings,
        // any song/template signature (including older versions), or blank RAM.
        if(sav.Length!=ArchiveSize)return false;
        if(sav[15*8192+688]==174&&(sav[15*8192+689]^sav[15*8192+690])==255&&sav[15*8192+689]<32)return true;
        if(sav[15*8192]==81&&sav[15*8192+1]<20)return true;
        for(int i=0;i<20;i++){
            int a=Offsets(i)[0];
            if((sav[a]=='P'||sav[a]==0)&&sav[a+1]=='D'&&sav[a+2]=='A')return true;
        }
        return (sav[0]==0||sav[0]==255)&&sav.All(v=>v==sav[0]);
    }
    static byte[] ReadPocketFile(string path,bool isArchive){
        using(var reader=new BinaryReader(File.OpenRead(path))){
            long size=reader.BaseStream.Length;
            if(isArchive&&size!=ArchiveSize)throw new InvalidDataException("Open a 128 KiB Pocket DAW .sav file.");
            if(!isArchive&&(size>ArchiveSize||BaseSizeFor((int)size)<0))
                throw new InvalidDataException("Invalid .pdaw project size.");
            var data=reader.ReadBytes((int)size);
            if(data.Length!=size)throw new EndOfStreamException("Could not read the entire file.");
            if(!isArchive)return ImportProject(data);
            if(!KnownArchive(data))throw new InvalidDataException("Unrecognized Pocket DAW save file.");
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
                        throw new IOException("Could not verify the exported copy.");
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
                    MessageBox.Show("That file already exists. Choose a different name to keep both copies.","Pocket DAW");
                    continue;
                }
                WriteCopy(f.FileName,data);
                return true;
            }
            return false;
        }
    }
    byte[] archive;
    string archiveName;
    bool archiveDirty;
    ListBox songs=new ListBox();

    bool ExportArchive(){
        Pick();
        if(!SaveNew(archive,"Pocket DAW save|*.sav",Path.GetFileNameWithoutExtension(archiveName)+"-edit.sav"))return false;
        archiveDirty=false;RefreshArchive();return true;
    }
    bool CloseArchive(){
        if(!archiveDirty)return true;
        var choice=MessageBox.Show("Export a .sav copy before continuing? Choosing No will discard your changes.",
            "Pocket DAW",MessageBoxButtons.YesNoCancel,MessageBoxIcon.Warning);
        if(choice!=DialogResult.Yes)return choice==DialogResult.No;
        try{return ExportArchive();}
        catch(Exception ex){MessageBox.Show(ex.Message,"Pocket DAW");return false;}
    }
    static bool HasRecord(byte[] sav,int slot){
        if(Packed41(sav))return Dir41(sav,slot)>=0;
        int a=Offsets(slot)[0];
        // The ROM writes the initial P last. A partial header is not free.
        return sav[a]=='P'||(sav[a+1]=='D'&&sav[a+2]=='A');
    }
    void RefreshArchive(){
        foreach(var list in new[]{songs}){
            int selectedIndex=Math.Max(0,list.SelectedIndex);list.Items.Clear();
            if(archive==null)continue;
            for(int j=0;j<20;j++){
                int n=j;string desc="  Empty";
                if(Packed41(archive)&&HasRecord(archive,n)){
                    var raw=Decode41(Extract41(archive,n));
                    desc="  "+Encoding.ASCII.GetString(raw,5458,11).TrimEnd((char)0,' ').PadRight(15)+raw[5470]+" BPM  16P";
                }else if(HasRecord(archive,n)){
                    try{
                        byte[] p=TransferSong(archive,n,null);
                        desc="  "+Encoding.ASCII.GetString(p,1115,11).Split((char)0)[0].TrimEnd().PadRight(15)+p[1065].ToString().PadLeft(3)+" BPM";
                        if(archive[Offsets(n)[0]+1126]!=0)desc+="  Legacy FL";
                        else if(BaseSize(p)==Tail&&TrailerTag(archive,Offsets(n)[2]+Mix))desc+="  Invalid extras";
                        else if(BaseSize(p)<p.Length)desc+=p.Length-BaseSize(p)==PulseSize?"  PU":p.Length-BaseSize(p)==LockSize?"  SMP":"  PU+SMP";
                        else if(LockTag(archive,LockOffset(n)))desc+="  Invalid SMP";
                    }catch(Exception){desc="  Incompatible";}
                }
                list.Items.Add("  "+(j+1).ToString("00")+desc);
            }
            list.SelectedIndex=selectedIndex;
        }
    }
    void OpenArchive(string path){
        var data=path==null?new byte[ArchiveSize]:ReadPocketFile(path,true);
        if(!CloseArchive())return;
        if(path==null)Encoding.ASCII.GetBytes("PD38V101").CopyTo(data,2816);
        archive=data;archiveName=path==null?"New.sav":Path.GetFileName(path);archiveDirty=false;RefreshArchive();
    }
    int Pick(){
        int n=songs.SelectedIndex;
        if(archive==null||n<0)throw new Exception("Open a save file or create a new one, then select a slot.");
        return n;
    }
    void PutSong(int n,byte[] song){
        if(HasRecord(archive,n)&&MessageBox.Show("Replace song "+(n+1)+" in the working copy?","Pocket DAW",MessageBoxButtons.YesNo,MessageBoxIcon.Warning,MessageBoxDefaultButton.Button2)!=DialogResult.Yes)return;
        if(Packed41(archive))Put41(archive,n,song);else TransferSong(archive,n,song);archiveDirty=true;RefreshArchive();
    }
    void ExportSong(){
        int n=Pick();if(Packed41(archive)){SaveNew(Extract41(archive,n),"Pocket DAW 16 patterns|*.pd16","Song-"+(n+1)+".pd16");return;}var p=TransferSong(archive,n,null);
        SaveNew(p,"Pocket DAW project|*.pdaw","Song-"+(n+1)+".pdaw");
    }
    void ImportSong(){
        if(Packed41(archive)){
            using(var dlg=new OpenFileDialog{Filter="Pocket DAW 16 patterns|*.pd16"})
                if(dlg.ShowDialog()==DialogResult.OK){
                    Require41(new FileInfo(dlg.FileName).Length<=11786);
                    PutSong(Pick(),File.ReadAllBytes(dlg.FileName));
                }
            return;
        }
        int n=Pick();
        using(var f=new OpenFileDialog{Filter="Pocket DAW project|*.pdaw"})if(f.ShowDialog()==DialogResult.OK)PutSong(n,ReadPocketFile(f.FileName,false));
    }
    static void SwapTracks(byte[] sav,int a,int b){
        if(sav.Length!=ArchiveSize)throw new InvalidDataException("A 128 KiB save file is required.");
        if(a<0||b<0||a>=20||b>=20||a==b)throw new ArgumentOutOfRangeException();
        if(Packed41(sav)){
            Validate41(sav,-1);
            foreach(int size in new[]{128,12,1}){
                int pos=size==128?0:size==12?3072:15*8192+60;
                for(int j=0;j<size;j++){
                    int x=pos+a*size+j,y=pos+b*size+j;
                    byte v=sav[x];sav[x]=sav[y];sav[y]=v;
                }
            }
            int current=15*8192+1;
            if(sav[current]==a)sav[current]=(byte)b;else if(sav[current]==b)sav[current]=(byte)a;
            return;
        }
        int[] left=Offsets(a),right=Offsets(b),sizes={Core,Side,FullMix,LockSize,PulseSize,ProdSize};
        // Check both tracks first. Leave unrecognized or older records untouched.
        foreach(int slot in new[]{a,b}){
            int start=Offsets(slot)[0];
            if(HasRecord(sav,slot))TransferSong(sav,slot,null);
            else if(sav[start]!=0&&sav[start]!=255)throw new Exception("Unrecognized slot data.");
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
        if(Packed41(sav)){Dir41(sav,n);Array.Clear(sav,n*128,128);Array.Clear(sav,3072+12*n,12);sav[15*8192+60+n]=0;return;}
        if(sav.Length!=ArchiveSize)throw new InvalidDataException("A 128 KiB save file is required.");
        int[] at=Offsets(n);
        Array.Clear(sav,at[0],Core);Array.Clear(sav,at[1],Side);
        Array.Clear(sav,at[5],ProdSize);Array.Clear(sav,at[2],FullMix);Array.Clear(sav,at[3],LockSize);Array.Clear(sav,at[4],PulseSize);
        sav[15*8192+60+n]=0;
    }
    void MoveTrack(int delta){
        int from=Pick(),to=from+delta;
        if(to<0||to>=20)return;
        SwapTracks(archive,from,to);archiveDirty=true;RefreshArchive();songs.SelectedIndex=to;
    }
    void ChooseArchive(){
        using(var f=new OpenFileDialog{Filter="Pocket DAW save|*.sav"})
            if(f.ShowDialog()==DialogResult.OK)OpenArchive(f.FileName);
    }
    static int FactoryMask(byte[] sav){
        int a=15*8192+688;
        return sav!=null&&sav.Length==ArchiveSize&&sav[a]==174&&(sav[a+1]^sav[a+2])==255?sav[a+1]&31:0;
    }
    static void FlipFactory(byte[] sav,int n){
        if(n<0||n>4)throw new ArgumentOutOfRangeException("n");
        int a=15*8192+688,m=FactoryMask(sav)^(1<<n);
        sav[a]=174;sav[a+1]=(byte)m;sav[a+2]=(byte)(255^m);
    }
    void ToggleFactory(int n){
        if((FactoryMask(archive)&(1<<n))==0&&MessageBox.Show("Remove this factory starter? You can restore it later. Songs are unaffected.","Pocket DAW",MessageBoxButtons.YesNo,MessageBoxIcon.Warning,MessageBoxDefaultButton.Button2)!=DialogResult.Yes)return;
        FlipFactory(archive,n);archiveDirty=true;RefreshArchive();Invalidate();
    }
    void MidiOut(int slot){
        if(slot<1||slot>20)throw new ArgumentOutOfRangeException("slot","Choose a song slot from 1 to 20.");
        using(var f=new OpenFileDialog{Filter="Pocket DAW save|*.sav"}){
            if(f.ShowDialog()!=DialogResult.OK)return;
            var song=TransferSong(ReadPocketFile(f.FileName,true),slot-1,null);
            SaveNew(Midi(song),"MIDI file|*.mid",Path.GetFileNameWithoutExtension(f.FileName)+".mid");
        }
    }
}
