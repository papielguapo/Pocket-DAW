using System;
using System.IO;
using System.Text;
using System.Drawing;
using System.Windows.Forms;
using System.Media;
using System.Linq;

partial class Kit : Form {
    const int Bank=32768;
    static readonly int[] caps={3648,384,224,416,320,768,3072};
    byte[] rom;
    string file;
    int selected;
    ComboBox variants=new ComboBox();
    string[] presets={"CHIP SUB|DMG BUZZ|TRI SUB|PULSE 12|SQUARE|GB GRIT|SINE SUB|SAW SUB|FM BASS|SUB DROP","RIM 8|SNAP|TIGHT|WIDE|NOISE SD|BLOCK|BRIGHT|LO FI|HOLLOW|DRILL SD","TICK|TIN|OPEN HAT|METAL|DUST|HISS|SHORT|DIGI HAT|BELL HAT|CRISP","CLAP 8|DOUBLE|GANG|DRY CLAP|FLAM|ROOM|FINGER|POP|RATTLE|SLAP","KICK GB|KICK LOW|KICK 8|DRILL K|DEMBOW K|RIMSHOT|COWBELL|CONGA|WOOD|TOM","CRASH 8|RIDE|SPLASH|ZAP|LASER|AIR|BEEP|CHIME|DOWN FX|COIN"};
    static readonly int[] extra={2272,544,288,448,640,1056};
    static readonly int[] bonusCaps={1280,288,144,224,320,432};
    static readonly string[] bonus={"DUST SUB|SUB HIT","POP|BOX","CHIP HAT|RATTLE","CLICK|GHOST","KNOCK|TAP","BLIP|SPARK"};
    // Bank 12 also holds executable code. ROM size alone cannot identify
    // the thumbnail table because the two layouts have the same size.
    static int ThumbnailBase(byte[] b){
        if(b==null||(b.Length!=262144&&b.Length!=524288&&b.Length!=1048576))return 0;
        switch(Encoding.ASCII.GetString(b,0x21ff0,8)){
            case "PDWAVE11":return 12*16384+0x2400;
            case "PDWAVE12":return 12*16384+0x36e0;
            default:return 0;
        }
    }
    static bool Extended(byte[] b){return ThumbnailBase(b)!=0;}
    static void UpdateThumbnail(byte[] b,int n,int pos){
        int table=ThumbnailBase(b);
        if(table==0||n==6)return;
        int kind=n<6?n:(n-7)%6,variant=n<6?0:1+(n-7)/6;
        int thumb=table+kind*208+variant*16,size=Math.Min(U(b,E(n,0)+2),96);
        for(int j=0;j<16;j++)b[thumb+j]=(byte)(b[pos+j*size/16]>>4);
    }
    int destination;
    readonly int[] firstId={0,0,0,0,0,6,0,4,10,0},sizes={13,6,13,13,13,7,4,6,3,1};
    int Slot(){
        int v=firstId[destination]+Math.Max(0,variants.SelectedIndex);
        return v==0?selected:7+(v-1)*6+selected;
    }
    static int Base(int n){return n<7?Bank:49152+16384*((n-7)/12);}
    static int E(int n,int d){return n<7?Entry(n+7*d):Base(n)+(n>=67?0x1900:384)+6*((n-7)%12+12*d);}
    static int Cap(int n){return n<7?caps[n]:n>=67?bonusCaps[(n-7)%6]:extra[(n-7)%6];}
    static string BassLabel(byte[] b,int variant,string fallback){
        // Bank 8 stores twelve zero-terminated names for bass slots 02–13.
        int start=8*16384+0x0b00+12*(variant-1);
        for(int i=0;i<12;i++){
            byte c=b[start+i];
            if(c==0){
                string label=Encoding.ASCII.GetString(b,start,i).Trim();
                return label.Length==0?fallback:label;
            }
            if(c<32||c>95)return fallback;
        }
        return fallback;
    }
    void Options(){
        var items=new System.Collections.Generic.List<string>{"Original"};
        if(selected<6&&rom!=null&&rom.Length>=131072)items.AddRange(presets[selected].Split('|'));
        if(selected<6&&Extended(rom)){
            items.AddRange(bonus[selected].Split('|'));
            if(selected==0)for(int i=1;i<items.Count;i++)items[i]=BassLabel(rom,i,items[i]);
        }
        variants.Items.Clear();
        for(int i=firstId[destination];i<Math.Min(items.Count,firstId[destination]+sizes[destination]);i++)
            variants.Items.Add((i+1).ToString("00")+"    "+items[i]);
        variants.SelectedIndex=variants.Items.Count>0?0:-1;
    }
    SoundPlayer player=new SoundPlayer();
    bool changed;
    static int U(byte[] b,int i){return BitConverter.ToUInt16(b,i);}
    static int Entry(int n){return Bank+8+6*n;}
    static int Sum(byte[] b){int sum=-b[334]-b[335];for(int i=0;i<b.Length;i++)sum+=b[i];return sum&65535;}
    static void Check(bool ok){if(!ok)throw new Exception("Unsupported format or damaged file.");}
    static byte[] ReadRom(string path){
        Check(new FileInfo(path).Length==65536||new FileInfo(path).Length==131072||new FileInfo(path).Length==262144||new FileInfo(path).Length==524288||new FileInfo(path).Length==1048576);
        byte[] b=File.ReadAllBytes(path);
        Check(Encoding.ASCII.GetString(b,Bank,8)=="PDAW0301" && Encoding.ASCII.GetString(b,308,9)=="POCKETDAW" && Sum(b)==256*b[334]+b[335]);
        int pos=512;
        for(int i=0;i<14;i++){
            int e=Entry(i),cap=caps[i%7]>>(i/7);
            Check(U(b,e)==pos && U(b,e+4)==cap && U(b,e+2)>0 && U(b,e+2)<=cap);
            pos+=cap;
        }
        if(b.Length>=131072)for(int j=0;j<5;j++){
            int start=49152+16384*j;pos=544;
            Check(Encoding.ASCII.GetString(b,start,8)=="PDKIT050");
            for(int i=0;i<24;i++){
                int n=7+j*12+i%12,e=E(n,i/12),cap=Cap(n)>>(i/12);
                Check(U(b,e)==pos&&U(b,e+4)==cap&&U(b,e+2)>0&&U(b,e+2)<=cap&&pos+cap<=16384);
                pos+=cap;
            }
        }
        if(b.Length>=262144){
            Check(Extended(b));
            int p8=8192;
            for(int i=0;i<24;i++){
                int n=67+i%12,e=E(n,i/12),cap=Cap(n)>>(i/12);
                Check(U(b,e)==p8&&U(b,e+4)==cap&&U(b,e+2)>0&&U(b,e+2)<=cap&&p8+cap<=16384);
                p8+=cap;
            }
        }
        return b;
    }
    static double[] Audio(string path,out int rate){
        Check(new FileInfo(path).Length<64000000);
        byte[] b=File.ReadAllBytes(path);
        Check(Encoding.ASCII.GetString(b,0,4)=="RIFF"&&Encoding.ASCII.GetString(b,8,4)=="WAVE");
        int fmt=0,data=0,size=0;
        for(int i=12;i<=b.Length-8;){
            string id=Encoding.ASCII.GetString(b,i,4);int len=BitConverter.ToInt32(b,i+4);
            Check(len>=0 && len<=b.Length-i-8);
            if(id=="fmt " && len>=16)fmt=i+8;
            if(id=="data"){data=i+8;size=len;}
            i+=8+len+(len&1);
        }
        Check(fmt>0&&size>0);
        int ch=U(b,fmt+2),bits=U(b,fmt+14),type=U(b,fmt);
        rate=BitConverter.ToInt32(b,fmt+4);
        Check((ch==1||ch==2)&&rate>=2048&&rate<=384000&&((type==1&&(bits==8||bits==16||bits==24||bits==32))||(type==3&&bits==32)));
        double[] x=new double[size/(ch*bits/8)];
        double peak=0;
        for(int i=0;i<x.Length;i++){
            for(int j=0;j<ch;j++,data+=bits/8){
                x[i]+=type==3?BitConverter.ToSingle(b,data):bits==8?b[data]-128:bits==16?BitConverter.ToInt16(b,data):bits==24?(b[data]<<8 | b[data+1]<<16 | b[data+2]<<24):BitConverter.ToInt32(b,data);
            }
            peak=Math.Max(peak,Math.Abs(x[i]));
        }
        Check(peak>0&&!Double.IsInfinity(peak));
        int a=0,z=x.Length;
        while(Math.Abs(x[a])<peak*.003)a++;
        while(Math.Abs(x[z-1])<peak*.003)z--;
        a=Math.Max(0,a-rate/200);
        return x.Skip(a).Take(z-a+rate/40).ToArray();
    }
    static bool Replace(byte[] b,int n,string path,double hz){
        int cgb=PcmAddress(b,n,0);
        PcmAddress(b,n,1);
        int rate;double[] x=Audio(path,out rate);
        bool cut=false;
        for(int d=0;d<2;d++){
            int e=E(n,d),p=Base(n)+U(b,e),cap=U(b,e+4);
            double step=rate/(double)(4096>>d)*((n==0||(n>=7&&(n-7)%6==0))?32.70319566/hz:1);
            cut|=x.Length>cap*2*step;
            int count=Math.Min(cap*2,(int)Math.Ceiling(x.Length/step));
            double[] y=new double[count];double peak=0;
            for(int i=0;i<count;i++){
                int a=(int)(i*step),end=Math.Min(x.Length,Math.Max(a+1,(int)((i+1)*step)));
                for(int j=a;j<end;j++)y[i]+=x[j]/(end-a);
                peak=Math.Max(peak,Math.Abs(y[i]));
            }
            Check(peak>0);
            for(int i=0;i<cap;i++)b[p+i]=136;
            for(int i=0;i<count;i++){
                int q=8+(int)Math.Round(7*y[i]/peak*Math.Min(1,(count-i)/24.0));
                if(i%2==0)b[p+i/2]=(byte)(q*16+8);else b[p+i/2]+=(byte)(q-8);
            }
            int len=(count+1)/2;b[e+2]=(byte)len;b[e+3]=(byte)(len>>8);
        }
        UpdateThumbnail(b,n,cgb);
        int sum=Sum(b);b[334]=(byte)(sum>>8);b[335]=(byte)sum;
        return cut;
    }
    readonly string[] folders={"808s","Kicks","Snares","Hats","Claps","Percs","Crash","FX","Vocals","Startup"};
    readonly int[] defaultBank={0,4,1,2,3,4,5,5,5,6};
    readonly ListBox sounds=new ListBox();
    string library=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.MyDocuments),"Pocket DAW","Samples");
    int group=0;
    string Folder(){return Path.Combine(library,folders[group]);}
    string SelectedWav(){
        if(sounds.SelectedItem==null)throw new Exception("Select a WAV file in the library.");
        return Path.Combine(Folder(),sounds.SelectedItem.ToString());
    }
    void AddFiles(string[] files){
        Directory.CreateDirectory(Folder());
        string added=null;
        foreach(string f in files){
            if(!File.Exists(f)||!String.Equals(Path.GetExtension(f),".wav",StringComparison.OrdinalIgnoreCase))continue;
            string dest=Path.Combine(Folder(),Path.GetFileName(f));
            if(String.Equals(dest,f,StringComparison.OrdinalIgnoreCase))continue;
            int suffix=2;
            while(File.Exists(dest))dest=Path.Combine(Folder(),Path.GetFileNameWithoutExtension(f)+" ("+(suffix++)+").wav");
            File.Copy(f,dest,false);added=Path.GetFileName(dest);
        }
        RefreshGroup();if(added!=null)sounds.SelectedItem=added;
    }
    void ListenFile(){
        int rate;var x=Audio(SelectedWav(),out rate);var stream=new MemoryStream();var w=new BinaryWriter(stream);
        double peak=x.Max(v=>Math.Abs(v));int n=Math.Min(x.Length,rate*15);
        w.Write(Encoding.ASCII.GetBytes("RIFF"));w.Write(36+n*2);w.Write(Encoding.ASCII.GetBytes("WAVEfmt "));
        w.Write(16);w.Write(65537);w.Write(rate);w.Write(rate*2);w.Write((short)2);w.Write((short)16);
        w.Write(Encoding.ASCII.GetBytes("data"));w.Write(n*2);
        for(int i=0;i<n;i++)w.Write((short)(x[i]*24575/peak));
        stream.Position=0;player.Stop();player.Stream=stream;player.Play();
    }
    static string ConfigPath(){return Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"PocketDAW","studio-library.txt");}
    void PrepareLibrary(){foreach(string name in folders)Directory.CreateDirectory(Path.Combine(library,name));}
    Bitmap StudioBadge(){
        using(var file=typeof(Kit).Assembly.GetManifestResourceStream("badge.png")){
            if(file==null)return Icon.ToBitmap();
            using(var image=Image.FromStream(file))return new Bitmap(image);
        }
    }
}
