using System;
using System.IO;
using System.Text;
using System.Collections.Generic;
using System.Linq;
using System.Windows.Forms;

partial class Kit {
    static int ReadInt(BinaryReader r,int n){
        int value=0;
        while(n-->0)value=checked(value*256+r.ReadByte());
        return value;
    }
    static int ReadVar(BinaryReader r){
        int v=0;
        for(int i=0;i<4;i++){
            int b=r.ReadByte();v=(v<<7)|(b&127);
            if(b<128)return v;
        }
        throw new InvalidDataException("Invalid MIDI event timing.");
    }
    static byte[] ImportMidi(byte[] source,byte[] midi,out int skipped){
        CheckSong(source);
        // A MIDI sequence replaces the source notes. Per-note sample indices
        // belong to those old notes and must not leak into the imported song.
        var p=CopyWithoutLocks(source);
        var events=new List<int[]>();
        int tempo=0,ppq;
        skipped=0;
        if(midi.Length>4194304)throw new InvalidDataException("The MIDI file exceeds 4 MiB.");
        using(var r=new BinaryReader(new MemoryStream(midi))){
            if(ReadInt(r,4)!=0x4d546864||ReadInt(r,4)!=6||ReadInt(r,2)>1)throw new InvalidDataException("Use a type 0 or type 1 MIDI file.");
            int tracks=ReadInt(r,2);ppq=ReadInt(r,2);
            if(ppq==0||ppq>=32768)throw new InvalidDataException("Export the MIDI file with PPQ timing.");
            while(tracks-->0){
                if(ReadInt(r,4)!=0x4d54726b)throw new InvalidDataException("Missing MIDI track header.");
                int size=ReadInt(r,4);long end=r.BaseStream.Position+size;
                if(end>midi.Length)throw new EndOfStreamException("The MIDI track is incomplete.");
                int run=0,time=0;
                while(r.BaseStream.Position<end){
                    time=checked(time+ReadVar(r));
                    int status=r.ReadByte();
                    if(status==255||status==240||status==247){
                        int type=status==255?r.ReadByte():-1,len=ReadVar(r);
                        if(type==81&&len==3&&tempo==0)tempo=ReadInt(r,3);
                        else r.BaseStream.Position+=len;
                        continue;
                    }
                    if(status<128){status=run;r.BaseStream.Position--;}
                    if(status<128||status>=240)throw new InvalidDataException("Invalid MIDI event status.");
                    run=status;
                    int op=status>>4,a=r.ReadByte(),b=op==12||op==13?0:r.ReadByte();
                    if(a>127||b>127)throw new InvalidDataException("Invalid MIDI event data.");
                    if(op==8||op==9)events.Add(new[]{(int)Math.Min(129,(time*4L+ppq/2)/ppq),status&15,a,op==9?b:0});
                }
                if(r.BaseStream.Position!=end)throw new InvalidDataException("Invalid MIDI track length.");
            }
        }
        Array.Clear(p,8,1024);Array.Clear(p,1127,24);Array.Clear(p,Core,1280);
        Array.Clear(p,Core+Side,2176);ClearPulseSlides(p);
        for(int j=0;j<32;j++)p[1083+j]=255;
        for(int c=0;c<8;c++)p[1048+c]=(byte)c;
        p[1066]=0;
        if(tempo>0)p[1065]=(byte)Math.Max(40,Math.Min(240,(60000000+tempo/2)/tempo));
        int used=0;
        var last=new int[5];var key=new int[5];
        foreach(var ev in events.OrderBy(x=>x[0])){
            int step=ev[0],ch=ev[1],note=ev[2],bar=step/16,t=step%16;
            if(ch<4&&last[ch]>0&&(ev[3]>0||key[ch]==note)){
                int start=last[ch]-1;
                int index=520+64*(start/16)+16*ch+start%16;
                p[index]=(byte)((p[index]&240)+Math.Max(0,Math.Min(16-start%16,step-start)-1));
                last[ch]=0;
            }
            if(ev[3]==0)continue;
            if(step>=128){skipped++;continue;}
            if(ch==9||ch==4){
                int kind=ch==4?0:Array.IndexOf(drums,(byte)note);
                if(kind<0||(ch==4&&(note<24||note>86))){skipped++;continue;}
                int pos=520+40*bar+kind*4+t/4;
                if(kind>0)p[Core+Side+2205+kind]&=253;
                p[pos]|=(byte)(16<<(t%4));
                if(ch==4)p[Core+160*bar+t]=(byte)(note-23);
            }else if(ch<4&&note>=(ch<2?36:24)&&note<=119){
                int index=bar*64+ch*16+t;
                if(p[8+index]!=0){skipped++;continue;}
                p[8+index]=(byte)(note-23);last[ch]=step+1;key[ch]=note;
            }else{skipped++;continue;}
            used=Math.Max(used,bar+1);
        }
        if(used==0)throw new Exception("No supported notes in the first 8 bars. Use MIDI channels 1 to 5 or 10.");
        p[1064]=(byte)used;
        for(int ch=0;ch<4;ch++)for(int j=0;j<used;j++){
            int ix=1083+8*ch+j/2;
            p[ix]=(byte)(j%2==0?j*16+15:(p[ix]&240)+j);
        }
        RefreshSong(p);
        CheckSong(p);return p;
    }
    void MidiButton(NumericUpDown slot){
        Register("midiIn",delegate{
            using(var f=new OpenFileDialog{Title="Choose a save with a song in slot "+slot.Value,Filter="Pocket DAW v9 save|*.sav"})
            using(var g=new OpenFileDialog{Title="Choose a type 0 or type 1 MIDI file",Filter="MIDI|*.mid;*.midi"}){
                if(f.ShowDialog(this)!=DialogResult.OK)return;
                int n=(int)slot.Value-1,skipped;
                var sav=ReadPocketFile(f.FileName,true);
                var source=TransferSong(sav,n,null);
                if(g.ShowDialog(this)!=DialogResult.OK)return;
                if(new FileInfo(g.FileName).Length>4194304)throw new InvalidDataException("The MIDI file exceeds 4 MiB.");
                var p=ImportMidi(source,File.ReadAllBytes(g.FileName),out skipped);
                string locks=source.Length>BaseSize(source)?" This clears the old per-note sample and pulse assignments.":"";
                if(MessageBox.Show(this,"Replace the sequence in slot "+(n+1)+" in a new copy of the save?"+locks+
                    "\n\nStudio uses the first 8 bars on channels 1 to 5 and 10, quantized to 1/16. Skipped notes: "+skipped+".",
                    "Import MIDI",MessageBoxButtons.YesNo)!=DialogResult.Yes)return;
                TransferSong(sav,n,p);
                SaveNew(sav,"Game Boy|*.sav",Path.GetFileNameWithoutExtension(g.FileName)+"-midi.sav");
            }
        });
    }
}
