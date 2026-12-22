using System;
using System.IO;
using System.Text;
using System.Collections.Generic;
using System.Drawing;
using System.Windows.Forms;

// File layout reference: https://github.com/stijnfrishert/libLSDJ
partial class Kit {
 static string LName(byte[] b,int at){
    var s=new StringBuilder();
    for(int i=0;i<8;i++){int v=b[at+i];if(v>=32&&v<127)s.Append((char)v);}
    return s.ToString().Trim();
 }
 static Dictionary<int,string> LEntries(byte[] b){
    var list=new Dictionary<int,string>();
    if(b.Length==131072){
        if(b[0x813e]!=106||b[0x813f]!=107)throw new InvalidDataException("This save file has no LSDj header.");
        list.Add(-1,"WORK / RAM");
        for(int i=0;i<32;i++)if(Array.IndexOf(b,(byte)i,0x8141,191)>=0)
            list.Add(i,(i+1).ToString("00")+"  "+LName(b,0x8000+i*8));
    }else if(b.Length>=521&&b.Length<=9+191*512&&(b.Length-9)%512==0)list.Add(-2,LName(b,0));
    else throw new InvalidDataException("Choose an LSDj .lsdsng or .sav file.");
    return list;
 }
 static byte[] LRead(byte[] b,int id){
    if(!LEntries(b).ContainsKey(id))throw new InvalidDataException("The selected LSDj song is missing.");
    var song=new byte[32768];
    int written=0;
    if(id==-1){Array.Copy(b,song,32768);written=32768;}
    else{
        int block=id==-2?0:Array.IndexOf(b,(byte)id,0x8141,191)-0x8141;
        bool[] visited=new bool[191];
        while(true){
            if(block<0||block>=191||visited[block]||(id>=0&&b[0x8141+block]!=id))throw new InvalidDataException("Invalid LSDj block chain.");
            visited[block]=true;
            int pos=(id==-2?9:0x8200)+block*512,end=pos+512,next=-1;
            if(end>b.Length)throw new EndOfStreamException("The LSDj song is incomplete.");
            while(pos<end){
                int v=b[pos++],count=1;
                if(v==192||v==224){
                    if(pos>=end)throw new EndOfStreamException("An LSDj block is incomplete.");
                    int tag=b[pos++];
                    if(tag!=v){
                        if(v==224&&tag!=240&&tag!=241){next=tag;break;}
                        if(pos>=end)throw new EndOfStreamException("An LSDj block is incomplete.");
                        count=b[pos++];
                        if(v==224){
                            byte[] fill=tag==240?new byte[]{142,205,204,187,170,169,153,136,135,118,102,85,84,67,50,49}:new byte[]{168,0,0,255,0,0,3,0,0,208,0,0,0,243,0,0};
                            if(written+16*count>song.Length)throw new InvalidDataException("An LSDj block exceeds the song size.");
                            while(count-->0){Array.Copy(fill,0,song,written,16);written+=16;}
                            continue;
                        }else v=tag;
                    }
                }
                if(count>song.Length-written)throw new InvalidDataException("An LSDj block exceeds the song size.");
                for(int j=0;j<count;j++)song[written++]=(byte)v;
            }
            if(next==255)break;
            if(next<1)throw new InvalidDataException("An LSDj block is incomplete.");
            block=id==-2?block+1:next-1;
        }
    }
    if(written!=32768||song[0x3e80]!=114||song[0x3e81]!=98)throw new InvalidDataException("Unrecognized LSDj song format.");
    return song;
 }
 static byte[] LConvert(byte[] b,int id,int start,out string report){
    byte[] song=LRead(b,id),p=new byte[Core+Side+Mix];
    var channels=new List<int[]>[4];
    int length=0,commands=0,notes=0;
    for(int c=0;c<4;c++){
        var seq=channels[c]=new List<int[]>();
        for(int r=0;r<256;r++){
            int chain=song[0x1290+4*r+c];if(chain>=128)continue;
            for(int j=0;j<16;j++){
                int index=16*chain+j,phrase=song[0x2080+index];if(phrase==255)break;
                seq.Add(new int[]{phrase,(sbyte)song[0x2880+index]});
            }
        }
        length=Math.Max(length,seq.Count);
    }
    if(start>=length||start<0)throw new Exception("No phrase at that position. This song contains "+length+" phrases.");
    int bars=Math.Min(8,length-start);
    Array.Copy(Encoding.ASCII.GetBytes("PDA"),p,3);p[3]=9;p[6]=119;p[7]=4;
    int bpm=song[0x3fb4];if(bpm<40)bpm+=256;
    p[1064]=(byte)bars;p[1065]=(byte)Math.Min(240,bpm);
    string name=id==-1?"LSDJ WORK":LName(b,id==-2?0:id*8+0x8000);
    if(name.Length==0)name="LSDJ";
    Array.Copy(Encoding.ASCII.GetBytes(name),0,p,1115,name.Length);
    int mix=Core+Side;
    for(int i=0;i<13;i++)p[mix+2176+i]=15;
    p[p.Length-1]=15;
    for(int j=0;j<32;j++)p[1083+j]=255;
    for(int i=0;i<16;i++)p[1067+i]=(byte)((i<8?i:15-i)*34);
    for(int ch=0;ch<4;ch++){
        int instrument=1032+ch*4;
        p[instrument]=11;p[instrument+1]=(byte)(ch==1?1:2);p[instrument+2]=3;
        for(int n=0;n<bars&&n+start<channels[ch].Count;n++){
            int[] ph=channels[ch][n+start];
            p[1048+n]=(byte)n;
            int ix=1083+8*ch+n/2;
            p[ix]=(byte)(n%2==0?n*16+15:(p[ix]&240)+n);
            for(int step=0;step<16;step++){
                int addr=ph[0]*16+step,raw=song[addr];
                if(song[0x4000+addr]!=0)commands++;
                if(raw==0||raw>=128)continue;
                int target=n*64+ch*16+step;
                int note=raw+12+ph[1]+(sbyte)song[0x3fb5];
                while(note>96)note-=12;
                while(note<(ch<2?13:1))note+=12;
                p[8+target]=(byte)note;notes++;
                int len=1;
                while(ch!=3&&len<4&&step+len<16&&song[addr+len]==0)len++;
                p[520+target]=(byte)(len-1);
            }
        }
    }
    if(notes==0)throw new Exception("The selected phrases contain no notes.");
    int sum=SongHash(p);p[4]=(byte)sum;p[5]=(byte)(sum>>8);CheckSong(p);
    report=String.Format("{0}  ·  {1} BPM  ·  {2} notes\nPhrases {3}–{4} of {5}. Skipped commands: {6}.\n\nThis experimental conversion joins the chains for each voice and approximates octaves, lengths and sounds. It skips tables, kits, tempo changes and effects.",name,p[1065],notes,start+1,start+bars,length,commands);
    return p;
 }
 static byte[] ToLsdj(byte[] p,byte[] template){
    CheckSong(p);
    var dst=LRead(template,-2);
    Array.Clear(dst,0,4080);Array.Clear(dst,0x4000,8160);
    Array.Clear(dst,0x3e82,48);Array.Clear(dst,0x2880,2048);
    for(int i=0;i<4080;i++)dst[0x7000+i]=255;
    for(int i=0;i<1024;i++)dst[0x1290+i]=255;
    for(int i=0;i<2048;i++)dst[0x2080+i]=255;
    dst[0x3fb4]=p[1065];dst[0x3fb5]=0;
    for(int ch=0;ch<4;ch++){
        int instrument=255;
        for(int i=0;i<64;i++)if(dst[0x2040+i]!=0&&dst[0x3080+16*i]==(ch<2?0:ch==2?1:3)){instrument=i;break;}
        dst[0x1290+ch]=(byte)ch;dst[0x3ea2]|=(byte)(1<<ch);
        for(int bar=0;bar<p[1064];bar++){
            int packed=p[1083+8*ch+bar/2],id=bar%2==0?packed>>4:packed&15;
            int phrase=16*ch+bar;
            dst[0x2080+phrase]=(byte)phrase;
            dst[0x3e82+phrase/8]|=(byte)(1<<(phrase%8));
            for(int t=0;t<16;t++){
                int note=id<8?p[8+64*id+16*ch+t]:0;
                if(note==0&&ch>=2){
                    int q=p[1083+24+bar/2],dr=bar%2==0?q>>4:q&15;
                    if(dr<8)for(int k=ch==2?0:1;k<(ch==2?1:10);k++){
                        if((HitByte(p,dr*20+2*k+t/8)&(1<<(t%8)))==0)continue;
                        int pitch=p[Core+160*dr+16*k+t]&63;
                        note=k==0?(pitch==0?25:pitch):drums[k]-11;break;
                    }
                }
                if(note==0)continue;
                while(note<=12)note+=12;
                dst[16*phrase+t]=(byte)(note-12);
                dst[0x7000+16*phrase+t]=(byte)instrument;
            }
        }
    }
    var buf=new List<byte>();
    for(int i=0;i<8;i++){byte c=p[1115+i];buf.Add((byte)(c>=32&&c<=90?c:32));}
    buf.Add(1);
    int pos=0,block=1;
    while(pos<dst.Length){
        int end=buf.Count+512;
        while(pos<dst.Length&&buf.Count<=end-5){
            byte c=dst[pos++];int reps=1;
            while(pos<dst.Length&&dst[pos]==c&&reps<255){reps++;pos++;}
            if(c==192||c==224){
                while(reps>0&&buf.Count<=end-4){buf.Add(c);buf.Add(c);reps--;}
                pos-=reps;
            }else if(reps>=3){buf.Add(192);buf.Add(c);buf.Add((byte)reps);}
            else while(reps-->0)buf.Add(c);
        }
        buf.Add(224);buf.Add((byte)(pos==dst.Length?255:++block));
        while(buf.Count<end)buf.Add(0);
    }
    var output=buf.ToArray();
    if(!System.Linq.Enumerable.SequenceEqual(dst,LRead(output,-2)))throw new InvalidDataException("The exported LSDj song failed verification.");
    return output;
 }
 void LSDJButton(NumericUpDown slot){
    Register("lsIn",delegate{
        using(var fileDialog=new OpenFileDialog{Title="Choose an LSDj song or save file",Filter="LSDj|*.lsdsng;*.sav"}){
            if(fileDialog.ShowDialog(this)!=DialogResult.OK)return;
            if(new FileInfo(fileDialog.FileName).Length>131072)throw new Exception("The LSDj file exceeds 128 KiB.");
            byte[] b=File.ReadAllBytes(fileDialog.FileName);
            var entries=LEntries(b);
            using(var face=new Font("Consolas",11,FontStyle.Bold))
            using(var f=new Form{Text="LSDj · Experimental import",ClientSize=new Size(460,220),StartPosition=FormStartPosition.CenterParent,BackColor=C(Steel),ForeColor=C(Ink),Font=face,FormBorderStyle=FormBorderStyle.FixedDialog,MaximizeBox=false,MinimizeBox=false}){
                var box=new ComboBox{DropDownStyle=ComboBoxStyle.DropDownList};box.SetBounds(18,18,420,32);
                int[] ids=new int[entries.Count];int j=0;
                foreach(var e in entries){ids[j++]=e.Key;box.Items.Add(e.Value);}
                box.SelectedIndex=0;
                var start=new NumericUpDown{Minimum=1,Maximum=4096,Value=1};start.SetBounds(320,71,100,34);
                var prompt=new Label{Text="First phrase (up to 8)",Bounds=new Rectangle(18,75,300,32)};
                var pd=new Button{Text="Project .pdaw",DialogResult=DialogResult.OK,BackColor=C(Violet),Bounds=new Rectangle(18,136,200,50)};
                var sv=new Button{Text="New .sav · slot "+slot.Value,DialogResult=DialogResult.Yes,BackColor=C(Green),Bounds=new Rectangle(232,136,206,50)};
                f.Controls.AddRange(new Control[]{box,start,prompt,pd,sv});
                var result=f.ShowDialog(this);if(result!=DialogResult.Yes&&result!=DialogResult.OK)return;
                string report;var p=LConvert(b,ids[box.SelectedIndex],(int)start.Value-1,out report);
                if(MessageBox.Show(this,report+"\n\nExport the converted song?","LSDj",MessageBoxButtons.YesNo)!=DialogResult.Yes)return;
                if(result==DialogResult.OK)SaveNew(p,"Pocket DAW|*.pdaw","LSDJ.pdaw");
                else{
                    var sav=new byte[131072];int n=(int)slot.Value-1;
                    TransferSong(sav,n,p);sav[15*8192]=81;sav[15*8192+1]=(byte)n;sav[15*8192+2]=7;
                    SaveNew(sav,"Game Boy|*.sav","LSDJ-pocket.sav");
                }
            }
        }
    });
    Register("lsOut",delegate{
        using(var f=new OpenFileDialog{Title="Choose a Pocket DAW project",Filter="Pocket DAW|*.pdaw"})
        using(var t=new OpenFileDialog{Title="Choose an LSDj template with your instruments",Filter="LSDj template|*.lsdsng"}){
            if(f.ShowDialog(this)!=DialogResult.OK||t.ShowDialog(this)!=DialogResult.OK)return;
            if(new FileInfo(t.FileName).Length>131072)throw new Exception("The LSDj template exceeds 128 KiB.");
            var song=ToLsdj(ReadPocketFile(f.FileName,false),File.ReadAllBytes(t.FileName));
            if(MessageBox.Show(this,"Export to LSDj using the template's instruments? Studio fits the notes to four voices and skips rolls, effects and samples. Check the instruments when you open the song in LSDj.","LSDj · Experimental export",MessageBoxButtons.YesNo)==DialogResult.Yes)
                SaveNew(song,"LSDj|*.lsdsng",Path.GetFileNameWithoutExtension(f.FileName)+".lsdsng");
        }
    });
 }
}
