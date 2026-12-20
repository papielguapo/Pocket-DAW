using System;
using System.IO;
using System.Text;
using System.Collections.Generic;
using System.Linq;
using System.Windows.Forms;

partial class Kit {
    const int Core=1151, Side=1284, Mix=2314;
    static int[] Offsets(int n){
        if(n<0||n>16)throw new Exception("Ranura fuera de rango");
        int b=8192*(n<7?n+5:n-2);
        return new[]{n<7?n*1152:b+0x1300,n<7?8192*(1+n/4)+2048*(n%4):b+0x1780,b+(n<7?0:0x980)};
    }
    static int HashPart(byte[] p,int i,int count){
        int h=0x1234;
        while(count-->0)h=(((h<<1)|(h>>15))^p[i++])&65535;
        return h;
    }
    static int SongHash(byte[] p){
        return HashPart(p,8,1143)^HashPart(p,Core,Side)^HashPart(p,Core+Side,Mix);
    }
    static void CheckSong(byte[] p){
        if(p.Length!=Core+Side+Mix||Encoding.ASCII.GetString(p,0,3)!="PDA"||p[3]!=9||p[6]!=119||p[7]!=4||
           SongHash(p)!=p[4]+256*p[5]||p[1064]<1||p[1064]>16||p[1065]<40||p[1065]>240||
           p[Core+Side+2217]>6||p[Core+Side+2218]>11)throw new Exception("Proyecto v9 incompatible o dañado.");
    }
    static byte[] TransferSong(byte[] sav,int slot,byte[] input){
        if(sav.Length!=131072)throw new Exception("Se necesita un guardado de 128 KiB.");
        int[] lengths={Core,Side,Mix},at=Offsets(slot);
        byte[] p=input??new byte[Core+Side+Mix];
        if(input!=null)CheckSong(p);
        for(int i=0,j=0;i<3;j+=lengths[i++]){
            if(input==null)Array.Copy(sav,at[i],p,j,lengths[i]);
            else Array.Copy(p,j,sav,at[i],lengths[i]);
        }
        CheckSong(p);
        if(input!=null)sav[15*8192+60+slot]=(byte)(1+p[p.Length-1]);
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
        for(int bar=0;bar<p[1064];bar++)for(int ch=0;ch<4;ch++){
            int packed=p[1083+8*ch+bar/2],id=(bar%2==0?packed>>4:packed&15);
            if(id>=8)continue;
            for(int t=0;t<16;t++){
                int tick=(bar*16+t)*120,i=id*64+ch*16+t;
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
        Var(body,p[1064]*1920-last);body.AddRange(new byte[]{255,47,0});
        var result=new List<byte>{77,84,104,100,0,0,0,6,0,0,0,1,1,224,77,84,114,107};
        for(int j=24;j>=0;j-=8)result.Add((byte)(body.Count>>j));
        result.AddRange(body);return result.ToArray();
    }
    static void SaveNew(byte[] data,string filter,string name){
        using(var f=new SaveFileDialog{Filter=filter,FileName=name,OverwritePrompt=false}){
            if(f.ShowDialog()!=DialogResult.OK)return;
            using(var o=File.Open(f.FileName,FileMode.CreateNew))o.Write(data,0,data.Length);
        }
    }
    void ProjectTools(){
        var slot=new NumericUpDown{Minimum=1,Maximum=17,Value=1};
        LSDJButton(slot);MidiButton(slot);slot.BackColor=slate;slot.ForeColor=System.Drawing.Color.White;slot.SetBounds(95,505,65,35);Controls.Add(slot);L("Slot",24,505,68,10,lime);
        B("Proyectos",430,18,150,delegate{MessageBox.Show("Elige una ranura del 1 al 17 abajo y pulsa una acción. Después abre un .sav v9. La restauración escribe una copia completa en un archivo nuevo.");});
        for(int i=0;i<3;i++){
            int action=i;
            B(new[]{"Extraer .pdaw","Restaurar .pdaw","Exportar MIDI"}[i],177+i*195,497,185,delegate{
                using(var f=new OpenFileDialog{Filter="Pocket DAW v9|*.sav"}){
                    if(f.ShowDialog()!=DialogResult.OK)return;
                    int n=(int)slot.Value-1;
                    var sav=File.ReadAllBytes(f.FileName);
                    string name=Path.GetFileNameWithoutExtension(f.FileName)+"-"+(n+1);
                    if(action==1){
                        using(var g=new OpenFileDialog{Filter="Proyecto v9|*.pdaw"}){
                            if(g.ShowDialog()!=DialogResult.OK)return;
                            if(MessageBox.Show("¿Sustituir la ranura "+(n+1)+" en una copia nueva?","Pocket DAW",MessageBoxButtons.YesNo)!=DialogResult.Yes)return;
                            TransferSong(sav,n,File.ReadAllBytes(g.FileName));
                            SaveNew(sav,"Game Boy|*.sav",name+".sav");
                        }
                    }else{
                        var song=TransferSong(sav,n,null);
                        if(action==0)SaveNew(song,"Proyecto|*.pdaw",name+".pdaw");
                        else SaveNew(Midi(song),"MIDI|*.mid",name+".mid");
                    }
                }
            });
        }
    }
}
