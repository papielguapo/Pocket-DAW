using System;
using System.IO;
using System.Linq;
using System.Text;
using System.Windows.Forms;
using System.Collections.Generic;

partial class Kit {
    static readonly byte[] Cycles={
    0x89,0xac,0xde,0xef,0xff,0xee,0xdc,0xa9,0x86,0x53,0x21,0x10,0x00,0x11,0x23,0x56, // SINE
    0x89,0xbd,0xef,0xff,0xfe,0xdc,0xba,0x98,0x87,0x65,0x43,0x21,0x00,0x00,0x12,0x46, // DEEP SUB
    0x8a,0xcd,0xef,0xff,0xff,0xff,0xed,0xca,0x85,0x32,0x10,0x00,0x00,0x00,0x12,0x35, // ROUND
    0x8b,0xef,0xfe,0xef,0xff,0xee,0xff,0xeb,0x84,0x10,0x01,0x10,0x00,0x11,0x00,0x14, // SOFT SQ
    0xff,0xff,0xff,0xff,0x55,0x55,0x55,0x55,0x55,0x55,0x55,0x55,0x55,0x55,0x55,0x55, // PULSE 25
    0xff,0xff,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66, // PULSE 12
    0xab,0xcb,0xa9,0x9a,0xaa,0x99,0xab,0xcb,0xa8,0x76,0x54,0x21,0x01,0x24,0x56,0x78, // PWM
    0x8a,0xce,0xff,0xfe,0xdb,0xa8,0x87,0x77,0x88,0x88,0x77,0x54,0x21,0x00,0x01,0x35, // OCTAVE
    0x8b,0xef,0xfe,0xcb,0xab,0xce,0xff,0xeb,0x84,0x10,0x01,0x34,0x54,0x31,0x00,0x14, // FIFTH
    0x87,0x78,0xab,0xdf,0xff,0xdb,0xa8,0x77,0x78,0x87,0x54,0x20,0x00,0x24,0x57,0x88, // HOLLOW
    0x7f,0xfb,0xab,0xcd,0xb8,0x8a,0xb9,0x76,0x79,0x86,0x45,0x77,0x42,0x34,0x54,0x00, // ACID
    0x8e,0xff,0xed,0xce,0xff,0xff,0xea,0x55,0x7a,0xa5,0x10,0x00,0x01,0x32,0x10,0x01, // GROWL
    0x8a,0xde,0xff,0xed,0xcb,0xa9,0x98,0x88,0x87,0x77,0x66,0x54,0x32,0x10,0x01,0x25, // RUBBER
    0x8f,0xfd,0x53,0xcd,0x7b,0xfc,0xfa,0x11,0x7e,0xe5,0x03,0x04,0x82,0x3c,0xa2,0x00, // METAL
    0x8c,0xef,0xfe,0xef,0xff,0xee,0xff,0xec,0x83,0x10,0x01,0x10,0x00,0x11,0x00,0x13, // FM BASS
    0x8b,0xef,0xfe,0xdc,0xbc,0xde,0xff,0xeb,0x84,0x10,0x01,0x23,0x43,0x21,0x00,0x14, // FOLDED
    0x00,0x00,0x22,0x22,0x44,0x44,0x66,0x66,0x99,0x99,0xbb,0xbb,0xdd,0xdd,0xff,0xff, // STAIRS
    0x88,0xbb,0xbb,0xbf,0xff,0xbb,0xbb,0xb8,0x88,0x44,0x44,0x40,0x00,0x44,0x44,0x48, // BIT CRUSH
    0x8d,0xee,0xff,0xdc,0xdf,0xda,0x87,0x55,0x7a,0xa8,0x75,0x20,0x23,0x20,0x01,0x12, // ORGAN
    0x9a,0xbb,0xad,0xfb,0xbd,0xdd,0xc9,0xcc,0x65,0x44,0x52,0x04,0x42,0x22,0x36,0x33, // GRIT
    };
    const int MX=Core+Side;
    static readonly string[] Tracks={"PU1","PU2","WAV","NOI","WAV 808","WAV Snare","WAV Hat","WAV Clap","Kick","WAV Crash","NOI Hat","NOI Snare","NOI Clap","NOI Crash"};
    class Ev {
        public int id;
        public byte[] d;
        public Ev(int i,byte[] b){id=i;d=b;}
        public void Write(BinaryWriter w){
            w.Write((byte)id);
            if(id>=192){int n=d.Length;while(n>=128){w.Write((byte)(128|(n&127)));n>>=7;}w.Write((byte)n);}
            w.Write(d);
        }
    }
    static List<Ev> FlEvents(string file,out int ppq){
        var list=new List<Ev>();
        using(var r=new BinaryReader(File.OpenRead(file))){
            if(r.BaseStream.Length>32000000||r.ReadInt32()!=0x64684c46||r.ReadInt32()!=6||r.ReadInt16()!=0)throw new Exception("Unsupported FLP file. Use a valid project up to 32 MB.");
            r.ReadUInt16();ppq=r.ReadUInt16();
            if(ppq==0||r.ReadInt32()!=0x74644c46||r.ReadInt32()!=r.BaseStream.Length-22)throw new Exception("The FLP file is incomplete.");
            while(r.BaseStream.Position<r.BaseStream.Length){
                int id=r.ReadByte(),n=1<<(id/64);
                // FL Studio 26 writes extended event IDs followed by a typed payload.
                if(id==172){
                    int kind=(int)(r.ReadUInt32()>>24);
                    id=256+kind;n=1<<(kind/64);
                }
                if(id>=448||(id>=192&&id<256)){
                    n=0;for(int j=0;;j+=7){if(j>21)throw new Exception("Invalid FLP event length.");int b=r.ReadByte();n|=(b&127)<<j;if(b<128)break;}
                }
                if(n>r.BaseStream.Length-r.BaseStream.Position||list.Count>200000)throw new Exception("The FLP event data is incomplete or exceeds the supported size.");
                list.Add(new Ev(id,r.ReadBytes(n)));
            }
        }
        return list;
    }
    static byte[] Txt(string s){return Encoding.Unicode.GetBytes(s+"\0");}
    static byte[] Word(int n){return BitConverter.GetBytes((ushort)n);}
    static string Basic(){
        string path=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFiles),"Image-Line","FL Studio 2026","Data","Templates","Minimal","Basic","Basic.flp");
        if(File.Exists(path))return path;
        using(var f=new OpenFileDialog{Title="FL Studio 2026 - Data/Templates/Minimal/Basic/Basic.flp",Filter="Basic|Basic.flp"}){
            if(f.ShowDialog()!=DialogResult.OK)throw new OperationCanceledException();return f.FileName;
        }
    }
    static List<int[]> FlNotes(byte[] p){
        CheckSong(p);
        var notes=new List<int[]>();int pos=0;
        for(int bar=0;bar<p[1064];bar++)for(int rep=0;rep<=p[2483+bar]>>6;rep++,pos++)
        for(int ch=0;ch<4;ch++){
            int id=(p[1083+8*ch+bar/2]>>(bar%2==0?4:0))&15;
            if(id>=8)continue;
            for(int t=0;t<16;t++)for(int c=ch;c<(ch==3?14:ch+1);c++){
                int k=c-4,i=id*64+ch*16+t,vel=p[MX+id*272+(c<4?c:c-1)*16+t]&63;
                int pitch=p[8+i],len=1+(p[520+i]&15),count=1;
                if(c<3)count=1+(p[MX+id*272+c*16+t]>>6);
                if(c>=4){
                    if((HitByte(p,id*20+k*2+t/8)&(1<<(t%8)))==0)continue;
                    int mod=p[Core+id*160+k*16+t];pitch=(mod&63)==0?25:mod&63;count=1+(mod>>6);len=1;
                }
                if(pitch==0)continue;
                int v=vel==0?15:vel<=16?vel-1:vel&15;
                for(int j=0;j<count;j++)notes.Add(new[]{pos*384+t*24+j*24/count,c,pitch+23,count==1?Math.Min(16-t,len)*24:24/count,Math.Max(1,v*100/15)});
            }
        }
        return notes.OrderBy(n=>n[0]).ThenBy(n=>n[1]).ToList();
    }
    static byte[] NoteData(List<int[]> notes){
        using(var m=new MemoryStream())using(var w=new BinaryWriter(m)){
            foreach(var n in notes){
                w.Write(n[0]);w.Write((ushort)16384);w.Write((ushort)n[1]);w.Write(n[3]);w.Write(n[2]);
                w.Write(new byte[]{120,0,64,0,64,(byte)n[4],128,128});
            }
            return m.ToArray();
        }
    }
    static void WriteFl(string file,string template,byte[] p,List<int[]> notes){
        int ppq;var ev=FlEvents(template,out ppq);
        int start=ev.FindIndex(x=>x.id==64),end=ev.FindIndex(start+1,x=>x.id==64),arr=ev.FindIndex(x=>x.id==99);
        if(ppq!=96||start<0||end<=start||arr<=end||!ev.Skip(start).Take(end-start).Any(x=>x.id==196)||ev.Any(x=>x.id==224))throw new Exception("Use the Minimal / Basic template from FL Studio 2026.");
        using(var w=new BinaryWriter(File.Open(file,FileMode.CreateNew))){
            w.Write(0x64684c46);w.Write(6);w.Write((short)0);w.Write((short)Tracks.Length);w.Write((short)96);w.Write(0x74644c46);w.Write(0);
            foreach(var a in ev.Take(start)){
                if(a.id==156)a.d=BitConverter.GetBytes(p[1065]*1000);
                if(a.id==9)a.d[0]=1;
                a.Write(w);
            }
            new Ev(65,Word(1)).Write(w);new Ev(224,NoteData(notes)).Write(w);
            for(int c=0;c<Tracks.Length;c++)foreach(var a in ev.Skip(start).Take(end-start)){
                byte[] d=a.d;
                if(a.id==64)d=Word(c);
                if(a.id==203)d=Txt(Tracks[c]);
                if(a.id==196)d=Txt(Tracks[c]+".wav");
                if(a.id==104)d=Word(c+1);
                if(a.id==128)d=BitConverter.GetBytes(new[]{0x62eea2,0xffcf65,0xee85cc,0x2599ff}[Math.Min(c,3)]);
                if(a.id==143)d=BitConverter.GetBytes(0);
                if(a.id==155)d=BitConverter.GetBytes(0);
                new Ev(a.id,d).Write(w);
            }
            foreach(var a in ev.Skip(arr)){
                if(a.id==233){
                    var clip=new byte[60];int len=Math.Max(384,notes.Select(n=>n[0]+n[3]).DefaultIfEmpty().Max());
                    Buffer.BlockCopy(new int[]{0,0x50015000,((len+383)/384)*384,499,0x400078,unchecked((int)0x80806440),-1,-1,1},0,clip,0,36);
                    new Ev(233,clip).Write(w);
                }else a.Write(w);
            }
            w.BaseStream.Position=18;w.Write((int)w.BaseStream.Length-22);
        }
    }
    static void Sound(string dir,int c,byte[] p,byte[] bank){
        int k=c-4,baseId=1032+4*Math.Min(c,3),shape=p[1043],rate=32768,sz=rate;
        int voice=k,off=0,mode=-1,env=0,decay=p[baseId+2],duty=p[baseId+1]&3;
        if(k>0){
            int f=(p[MX+2205+k]>>2)&7;
            if(f>0&&f<=(k<6?5:4))voice=k<6?f:f+5;
        }
        bool noise=c==3||k>=6||(k==4&&(p[MX+2209]&128)!=0);
        if(c==2&&shape>=3&&shape<=8)mode=shape-3;
        if(k>=0&&!noise)mode=voice;
        double hz=261.625565;
        if(mode>=0){
            int v=Math.Min(12,(int)p[1056+(k>=0?k:mode)]),n=v==0?mode:7+6*(v-1)+mode;
            int e=E(n,0);off=Base(n)+U(bank,e);sz=U(bank,e+2)*2;
            if(sz==0||off+sz/2>bank.Length)throw new Exception("The ROM has no valid sample for "+Tracks[c]+".");
            rate=mode==0&&c==2?32768:8192;
        }
        int width=15;
        if(noise){
            int id=k>=6?voice-6:Math.Max(0,Math.Min(3,p[1046]-1));
            env=k==4?(p[MX+2205]>>2)|((p[MX+2209]&96)<<1):p[Core+1280+(k>=6?k-6:id)];
            int code=k==4?117:new[]{40,99,84,22}[id],shift=((env>>3)&7);
            if(shift>=4)shift-=8;
            code^=env>>6;
            hz=524288.0/Math.Max(0.5,code&7)/Math.Pow(2,Math.Max(0,(code>>4)+shift)+1);
            if((code&8)!=0)width=7;
            decay=env&7;if(decay==0)decay=k==4?1:id+1;
            sz=rate/2;
        }
        int lfsr=32767;double phase=0;
        using(var w=new BinaryWriter(File.Open(Path.Combine(dir,Tracks[c]+".wav"),FileMode.CreateNew))){
            w.Write(0x46464952);w.Write(36+2*sz);w.Write(0x45564157);w.Write(0x20746d66);w.Write(16);w.Write(65537);
            w.Write(rate);w.Write(2*rate);w.Write((short)2);w.Write((short)16);w.Write(0x61746164);w.Write(sz*2);
            for(int j=0;j<sz;j++){
                double v,sec=j/(double)rate;
                if(mode>=0)v=((bank[off+j/2]>>(j%2==0?4:0))&15)-8;
                else if(noise){
                    phase+=hz/rate;
                    while(phase>=1){int bit=(lfsr^(lfsr>>1))&1;lfsr=(lfsr>>1)|(bit<<(width-1));phase--;}
                    v=(lfsr&1)==0?7:-7;
                }else if(c==2&&shape!=30){
                    int j32=(int)(sec*hz*32)%32,i=j32/2;
                    if(shape>=9&&shape<=29){
                        int packed=shape==9?p[1067+i]:Cycles[16*(shape-10)+i];
                        v=((packed>>(j32%2==0?4:0))&15)-7.5;
                    }else v=(shape==0?Math.Min(i,15-i)*2:shape==1?i:i<8?15:0)-7.5;
                }else v=(sec*hz%1)<new[]{0.125,0.25,0.5,0.75}[duty]?7:-7;
                if(mode<0)v*=Math.Min(1,(sz-j)/128.0)*(decay>0?Math.Max(0,1-sec*64/(15*decay)):1)*Math.Min(15,(int)p[baseId])/15.0;
                w.Write((short)(v*3000));
            }
        }
    }
    static byte[] ReadFl(string file,byte[] source){
        source=ImportProject(source);
        int ppq;var ev=FlEvents(file,out ppq);
        int channel=-1,pat=0,bpm=source[1065];var names=new Dictionary<int,int>();var notes=new List<int[]>();
        foreach(var a in ev){
            if(a.id==64)channel=U(a.d,0);
            if(a.id==203&&channel>=0){
                int c=Array.IndexOf(Tracks,Encoding.Unicode.GetString(a.d).TrimEnd('\0'));
                if(c>=0)names[channel]=c;
            }
            if(a.id==156)bpm=(BitConverter.ToInt32(a.d,0)+500)/1000;
            if(a.id==65)pat=U(a.d,0);
            if(a.id==224&&a.d.Length!=0){
                if(pat!=1||a.d.Length%24!=0)throw new Exception("Use only Pattern 1 of the Pocket DAW template.");
                for(int j=0;j<a.d.Length;j+=24){
                    int start=BitConverter.ToInt32(a.d,j),len=BitConverter.ToInt32(a.d,j+8);
                    if(start<0||start>=ppq*256||len<=0||len>ppq*256)throw new Exception("A note starts or lasts beyond the supported range.");
                    notes.Add(new[]{(int)Math.Round(start*96.0/ppq),U(a.d,j+6),a.d[j+12],(int)Math.Round(len*96.0/ppq),(int)a.d[j+21]});
                }
            }
        }
        if(names.Values.Distinct().Count()!=Tracks.Length||bpm<40||bpm>240)throw new Exception("Keep the original Pocket DAW channel names and set the tempo to 40–240 BPM.");
        foreach(var n in notes){if(!names.ContainsKey(n[1]))throw new Exception("A note uses a channel outside the Pocket DAW template.");n[1]=names[n[1]];}
        bool rebuild=!NoteData(notes.OrderBy(n=>n[0]).ThenBy(n=>n[1]).ToList()).SequenceEqual(NoteData(FlNotes(source)));
        var p=rebuild?CopyWithoutLocks(source):(byte[])source.Clone();p[1065]=(byte)bpm;
        if(rebuild){
            if(notes.Count==0)throw new Exception("Pattern 1 is empty.");
            p[1066]=0;
            for(int j=0;j<8;j++)p[1048+j]=(byte)j;
            Array.Clear(p,8,1024);Array.Clear(p,Core,1280);Array.Clear(p,MX,2176);ClearPulseSlides(p);Array.Clear(p,1127,24);
            for(int i=0;i<32;i++)p[1083+i]=255;
            for(int i=0;i<16;i++)p[2483+i]&=63;
            // The four playlist lanes can reuse patterns independently.
            int bars=1+notes.Max(n=>n[0])/384;
            if(bars>16)throw new Exception("Keep the edited sequence within 16 bars.");
            int[] ends=new int[4];
            var ids=new int[bars,4];
            for(int lane=0;lane<4;lane++){
                var known=new List<string>();
                for(int b=0;b<bars;b++){
                    var local=notes.Where(n=>n[0]/384==b&&Math.Min(n[1],3)==lane)
                        .OrderBy(n=>n[0]).ThenBy(n=>n[1]).Select(n=>new[]{n[0]%384,n[1],n[2],n[3],n[4]}).ToList();
                    if(local.Count==0){ids[b,lane]=15;continue;}
                    string key=Convert.ToBase64String(NoteData(local));
                    if(!known.Contains(key))known.Add(key);
                    if(known.Count>8)throw new Exception((lane==3?"Drums":Tracks[lane])+" has more than 8 different patterns. Repeat or simplify a bar.");
                    ids[b,lane]=known.IndexOf(key);
                }
            }
            foreach(var group in notes.GroupBy(n=>n[0]/24*16+n[1]).OrderBy(g=>g.Key)){
                var ns=group.OrderBy(n=>n[0]).ToList();int[] n0=ns[0];int step=n0[0]/24,bar=step/16,t=step%16,c=n0[1],key=n0[2]-23;
                if(key<(c<2?13:1)||key>(c>=4?63:c==2&&p[1043]>=3&&p[1043]<=8?84:96)||ns.Count>(c==3?1:4))throw new Exception("Check the pitch and hit count on "+Tracks[c]+" at step "+(step+1)+". Maximum hits per step: "+(c==3?1:4)+".");
                for(int r=0;r<ns.Count;r++)if(ns[r][0]!=step*24+r*24/ns.Count||ns[r][2]!=n0[2])throw new Exception("At step "+(step+1)+", snap to 1/16 or use an evenly spaced roll on one pitch.");
                bar=ids[bar,Math.Min(3,c)];
                int ix=bar*64+c*16+t;
                if(c<4){
                    int len=Math.Max(1,(n0[3]+12)/24);
                    if(ends[c]>step||len+t>16)throw new Exception("On "+Tracks[c]+", a note overlaps another note or crosses a bar line at step "+(step+1)+".");
                    ends[c]=step+len;p[8+ix]=(byte)key;p[520+ix]=(byte)(len-1);
                }else{
                    int k=c-4;if(k>0)p[MX+2205+k]&=253;p[520+bar*40+k*4+t/4]|=(byte)(16<<(t%4));
                    p[Core+160*bar+k*16+t]=(byte)(key+64*(ns.Count-1));
                }
                p[MX+272*bar+16*(c<4?c:c-1)+t]=(byte)(1+Math.Min(15,(n0[4]*15+50)/100)+(c<3?64*(ns.Count-1):0));
            }
            p[1064]=(byte)bars;
            for(int b=0;b<bars;b++)for(int c=0;c<4;c++){
                int pos=1083+8*c+b/2,id=ids[b,c];p[pos]=(byte)(b%2==0?id*16+15:(p[pos]&240)+id);
            }
        }
        RefreshSong(p);CheckSong(p);return p;
    }
    static byte[] BlankFlProject(byte[] source){
        var p=CopyWithoutLocks(source);
        Array.Clear(p,8,1024);Array.Clear(p,Core,1280);Array.Clear(p,MX,2176);ClearPulseSlides(p);Array.Clear(p,1127,24);
        for(int j=0;j<32;j++)p[1083+j]=255;
        for(int j=0;j<4;j++)p[1083+8*j]=15;
        for(int j=0;j<8;j++)p[1048+j]=(byte)j;
        p[1064]=1;p[1066]=0;
        Array.Copy(Encoding.ASCII.GetBytes("FL STUDIO  \0"),0,p,1115,12);
        RefreshSong(p);
        return p;
    }
    static void FlBundle(string dir,string template,byte[] p,byte[] bank,bool blank){
        if(!Extended(bank))throw new Exception("Open the Pocket DAW ROM that contains your samples.");
        p=ImportProject(p);
        if(Directory.Exists(dir)||File.Exists(dir))throw new Exception("Choose a new folder name.");
        if(blank)p=BlankFlProject(p);
        string tmp=dir+"-"+Guid.NewGuid().ToString("N");Directory.CreateDirectory(tmp);
        for(int i=0;i<Tracks.Length;i++)Sound(tmp,i,p,bank);
        File.WriteAllBytes(Path.Combine(tmp,"Base.pdaw"),p);
        // Expand repeats exactly as FlNotes does, keeping linked pattern IDs.
        var marks=new[]{"","INTRO","VERSE","HOOK","BREAK","OUTRO","BUILD","DROP"};
        var map=new StringBuilder("FL bar;DAW bar;Repeat;Section;Harmony;Melody;Bass;Drums");
        int pos=0;
        for(int bar=0;bar<p[1064];bar++){
            int tag=(p[2483+272+bar]>>6)|(((p[2483+544+bar]>>6)&1)<<2);
            for(int r=0;r<=(p[2483+bar]>>6);r++){
                map.AppendLine().Append(++pos).Append(';').Append(bar+1).Append(';').Append(r+1).Append(';').Append(marks[tag]);
                for(int ch=0;ch<4;ch++){
                    int id=(p[1083+8*ch+bar/2]>>(bar%2==0?4:0))&15;
                    map.Append(';').Append(id<8?"P"+(id+1).ToString("00"):"-");
                }
            }
        }
        File.WriteAllText(Path.Combine(tmp,"Playlist.csv"),map.ToString(),Encoding.UTF8);
        string file=Path.Combine(tmp,"Pocket DAW.flp");
        WriteFl(file,template,p,blank?new List<int[]>():FlNotes(p));
        if(!ReadFl(file,p).SequenceEqual(p))throw new Exception("The exported FLP failed verification.");
        File.WriteAllText(Path.Combine(tmp,"README.txt"),"Pocket DAW in FL Studio 2026\r\n\r\n"+
            "1. Open Pocket DAW.flp. Use Playlist.csv to find each bar's section and pattern numbers.\r\n"+
            "2. Edit Pattern 1 in the Piano Roll. Keep the original channel names. Use a 1/16 grid and one pitch per channel at a time. Drum rolls can have 2, 3 or 4 evenly spaced hits.\r\n"+
            "3. Keep the edited sequence within 16 bars and use up to 8 distinct patterns per track. End notes before the next bar.\r\n"+
            "4. Save the FLP beside Base.pdaw and the WAV files. In Pocket DAW Studio, import the FLP and add the resulting .pdaw project to a copy of your save.\r\n\r\n"+
            "Studio reads Pattern 1 and the tempo. Base.pdaw keeps the original sound bank settings. Changes to plugins, the Playlist, mixer, automation and WAV files stay in FL Studio.\r\n");
        if(BaseSize(p)<p.Length)File.AppendAllText(Path.Combine(tmp,"README.txt"),
            "\r\nBase.pdaw retains per-note sample and pulse assignments. The FLP uses one sound per channel. To hear the original assignments, render stems in Studio using the matching ROM. Editing notes in FL Studio clears those assignments on import.");
        Directory.Move(tmp,dir);
    }
    void FlButtons(NumericUpDown slot){
        Action<bool> export=delegate(bool blank){
            if(rom==null)throw new Exception("Open a Pocket DAW ROM in Samples first.");
            using(var f=new OpenFileDialog{Title=(blank?"Choose a sound bank source":"Choose a song")+" (save slot "+slot.Value+")",Filter="Pocket DAW|*.sav;*.pdaw"})
            using(var dest=new SaveFileDialog{Title="Name a new folder for the FL Studio project",FileName=blank?"Pocket Template":"Pocket FL",AddExtension=false}){
                if(f.ShowDialog(this)!=DialogResult.OK)return;
                bool save=Path.GetExtension(f.FileName).Equals(".sav",StringComparison.OrdinalIgnoreCase);
                byte[] p=ReadPocketFile(f.FileName,save);
                if(save)p=TransferSong(p,(int)slot.Value-1,null);
                if(dest.ShowDialog(this)!=DialogResult.OK)return;
                FlBundle(dest.FileName,Basic(),p,rom,blank);
                MessageBox.Show(this,"Project saved in "+dest.FileName+"\n\nUse Playlist.csv to find sections. Edit Pattern 1 and read README.txt before importing the FLP.","FL Studio 2026");
            }
        };
        Register("flOut",delegate{export(false);});
        Register("flTemplate",delegate{export(true);});
        Register("flIn",delegate{
            using(var f=new OpenFileDialog{Title="Choose an FLP exported by Pocket DAW Studio",Filter="Pocket FL|*.flp"}){
                if(f.ShowDialog(this)!=DialogResult.OK)return;
                string path=Path.Combine(Path.GetDirectoryName(f.FileName),"Base.pdaw");
                if(!File.Exists(path))throw new Exception("Place the original Base.pdaw in the same folder as the FLP file.");
                if(MessageBox.Show(this,"Import Pattern 1 and the tempo? Edited notes rebuild the sequence and clear per-note sample and pulse assignments.\n\nFL Studio automation, mixer settings, effects, Playlist edits and WAV changes stay in FL Studio.","FL Studio 2026",MessageBoxButtons.YesNo)!=DialogResult.Yes)return;
                SaveNew(ReadFl(f.FileName,ReadPocketFile(path,false)),"Pocket DAW|*.pdaw","FL-Edit.pdaw");
            }
        });
    }
}
