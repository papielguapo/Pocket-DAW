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
    string[] names={"Bass   /   808","Drums   /   Snare","Drums   /   Hi-hat","Drums   /   Clap","Drums   /   Kick + Perc","Drums   /   Crash","Start · Guardar · Abrir"};
    byte[] rom;
    string file;
    int selected;
    ComboBox variants=new ComboBox();
    string[] presets={"CHIP SUB|DMG BUZZ|TRI SUB|PULSE 12|SQUARE|GB GRIT|SINE SUB|SAW SUB|FM BASS|SUB DROP","RIM 8|SNAP|TIGHT|WIDE|NOISE SD|BLOCK|BRIGHT|LO FI|HOLLOW|DRILL SD","TICK|TIN|OPEN HAT|METAL|DUST|HISS|SHORT|DIGI HAT|BELL HAT|CRISP","CLAP 8|DOUBLE|GANG|DRY CLAP|FLAM|ROOM|FINGER|POP|RATTLE|SLAP","KICK GB|KICK LOW|KICK 8|DRILL K|DEMBOW K|RIMSHOT|COWBELL|CONGA|WOOD|TOM","CRASH 8|RIDE|SPLASH|ZAP|LASER|AIR|BEEP|CHIME|DOWN FX|COIN"};
    static readonly int[] extra={2272,544,288,448,640,1056};
    static readonly int[] bonusCaps={1280,288,144,224,320,432};
    static readonly string[] bonus={"DUST SUB|SUB HIT","POP|BOX","CHIP HAT|RATTLE","CLICK|GHOST","KNOCK|TAP","BLIP|SPARK"};
    static bool Extended(byte[] b){return b!=null&&b.Length==262144&&Encoding.ASCII.GetString(b,0x21ff0,8)=="PDWAVE11";}
    int Slot(){return variants.SelectedIndex<=0?selected:7+(variants.SelectedIndex-1)*6+selected;}
    static int Base(int n){return n<7?Bank:49152+16384*((n-7)/12);}
    static int E(int n,int d){return n<7?Entry(n+7*d):Base(n)+(n>=67?0x1900:384)+6*((n-7)%12+12*d);}
    static int Cap(int n){return n<7?caps[n]:n>=67?bonusCaps[(n-7)%6]:extra[(n-7)%6];}
    void Options(){
        variants.Items.Clear();variants.Items.Add("Original");
        if(selected<6&&rom!=null&&rom.Length>=131072)variants.Items.AddRange(presets[selected].Split('|'));
        if(selected<6&&Extended(rom))variants.Items.AddRange(bonus[selected].Split('|'));
        variants.SelectedIndex=0;
    }
    Button[] pads=new Button[7];
    Color dark=Color.FromArgb(25,34,41),slate=Color.FromArgb(47,61,72),lime=Color.FromArgb(151,232,159),orange=Color.FromArgb(255,166,75);
    Label status,title,detail;
    Panel scope=new Panel();
    NumericUpDown root=new NumericUpDown();
    SoundPlayer player=new SoundPlayer();
    bool changed;
    static int U(byte[] b,int i){return BitConverter.ToUInt16(b,i);}
    static int Entry(int n){return Bank+8+6*n;}
    static int Sum(byte[] b){return (b.Sum(x=>(int)x)-b[334]-b[335])&65535;}
    static void Check(bool ok){if(!ok)throw new Exception("Formato no compatible o archivo dañado.");}
    static byte[] ReadRom(string path){
        Check(new FileInfo(path).Length==65536||new FileInfo(path).Length==131072||new FileInfo(path).Length==262144);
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
        if(Extended(b)){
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
        Check((ch==1||ch==2)&&rate>=4000&&rate<=384000&&((type==1&&(bits==8||bits==16||bits==24||bits==32))||(type==3&&bits==32)));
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
        if(n!=6 && Extended(b)){
            int kind=n<6?n:(n-7)%6,variant=n<6?0:1+(n-7)/6;
            int e0=E(n,0),pos=Base(n)+U(b,e0),size=U(b,e0+2);
            for(int j=0;j<16;j++) b[12*16384+0x2400+kind*208+variant*16+j]=(byte)(b[pos+Math.Min(size-1,j*Math.Min(size,96)/16)]>>4);
        }
        int sum=Sum(b);b[334]=(byte)(sum>>8);b[335]=(byte)sum;
        return cut;
    }
    byte[] Samples(){
        int n=Slot(),e=E(n,0),p=Base(n)+U(rom,e);
        return Enumerable.Range(0,2*U(rom,e+2)).Select(i=>(byte)(((rom[p+i/2]>>(i%2==0?4:0))&15)*16)).ToArray();
    }
    void Hear(){
        byte[] x=Samples();var m=new MemoryStream();var w=new BinaryWriter(m);
        w.Write(Encoding.ASCII.GetBytes("RIFF"));w.Write(36+x.Length);w.Write(Encoding.ASCII.GetBytes("WAVEfmt "));
        w.Write(16);w.Write(65537);w.Write(4096);w.Write(4096);w.Write((short)1);w.Write((short)8);
        w.Write(Encoding.ASCII.GetBytes("data"));w.Write(x.Length);w.Write(x);m.Position=0;player.Stream=m;player.Play();
    }
    Label L(string s,int x,int y,int width,int size,Color c){
        var l=new Label{Text=s,Bounds=new Rectangle(x,y,width,32),ForeColor=c,Font=new Font("Segoe UI",size,FontStyle.Bold),AutoEllipsis=true};Controls.Add(l);return l;
    }
    Button B(string s,int x,int y,int width,Action run){
        var b=new Button{Text=s,Bounds=new Rectangle(x,y,width,38),FlatStyle=FlatStyle.Flat,BackColor=slate,ForeColor=Color.White,Cursor=Cursors.Hand};
        b.FlatAppearance.BorderSize=0;b.Click+=delegate{try{run();}catch(Exception ex){MessageBox.Show(ex.Message,"Pocket DAW");}};Controls.Add(b);return b;
    }
    bool Discard(){return !changed||MessageBox.Show("¿Descartar cambios sin exportar?","Pocket DAW",MessageBoxButtons.YesNo)==DialogResult.Yes;}
    void Export(string path){using(var stream=File.Open(path,FileMode.CreateNew))stream.Write(rom,0,rom.Length);}
    void LoadFile(string path){rom=ReadRom(path);file=path;changed=false;Options();UpdateView();}
    void UpdateView(){
        title.Text=names[selected];root.Enabled=selected==0;
        for(int i=0;i<7;i++){pads[i].BackColor=i==selected?lime:slate;pads[i].ForeColor=i==selected?dark:Color.White;}
        status.Text=rom==null?"Abre una ROM Pocket DAW 1.0":Path.GetFileName(file)+(changed?"   •   Cambios sin exportar":"");
        detail.Text=String.Format("CGB   4096 Hz      /      DMG   2048 Hz      /      Máx. {0:F2} s",Cap(Slot())/2048.0);scope.Invalidate();
    }
    Kit(){
        Text="Pocket DAW Studio 2.0";ClientSize=new Size(780,673);BackColor=dark;Font=new Font("Segoe UI",10,FontStyle.Bold);StartPosition=FormStartPosition.CenterScreen;FormBorderStyle=FormBorderStyle.FixedSingle;MaximizeBox=false;
        L("POCKET DAW",24,20,196,18,orange);L("STUDIO   /   A7",236,29,270,10,Color.LightGray);
        B("Abrir ROM",614,18,140,delegate{using(var f=new OpenFileDialog{Filter="Pocket DAW|*.gb"})if(Discard()&&f.ShowDialog()==DialogResult.OK)LoadFile(f.FileName);});
        for(int i=0;i<7;i++){int j=i;pads[i]=B(names[i],24,83+i*46,188,delegate{selected=j;Options();UpdateView();});}
        title=L("",238,82,500,15,lime);detail=L("",238,120,520,10,Color.LightGray);
        variants.SetBounds(488,82,265,36);variants.DropDownStyle=ComboBoxStyle.DropDownList;
        Controls.Add(variants);variants.BringToFront();variants.SelectedIndexChanged+=delegate{UpdateView();};title.Width=244;
        scope.Bounds=new Rectangle(240,156,514,136);scope.BackColor=Color.FromArgb(15,23,29);Controls.Add(scope);
        scope.Paint+=delegate(object o,PaintEventArgs e){
            var g=e.Graphics;for(int i=0;i<514;i+=32)g.DrawLine(Pens.DarkSlateGray,i,0,i,136);
            if(rom==null)return;var x=Samples();using(var pen=new Pen(lime))for(int i=0;i<x.Length;i++)g.DrawLine(pen,i*514/x.Length,68,i*514/x.Length,132-x[i]/2);
        };
        L("Raíz del WAV 808 (Hz)",238,310,180,10,Color.White);root.SetBounds(422,308,95,28);root.DecimalPlaces=2;root.Maximum=500;root.Minimum=15;root.Value=32.70M;Controls.Add(root);
        L("Recorte automático",550,310,205,10,lime);
        B("Escuchar",240,359,146,delegate{if(rom!=null)Hear();});
        B("Importar WAV",398,359,165,delegate{
            if(rom==null)throw new Exception("Abre una ROM primero.");
            using(var f=new OpenFileDialog{Filter="Audio WAV|*.wav"})if(f.ShowDialog()==DialogResult.OK){
                var temp=(byte[])rom.Clone();
                if(Replace(temp,Slot(),f.FileName,(double)root.Value)&&MessageBox.Show("El final excede el límite. ¿Recortarlo?","Sample Studio",MessageBoxButtons.YesNo)!=DialogResult.Yes)return;
                rom=temp;changed=true;UpdateView();Hear();
            }
        });
        var save=B("Exportar copia",575,359,179,delegate{
            if(rom==null)return;
            using(var f=new SaveFileDialog{Filter="Game Boy|*.gb",FileName=Path.GetFileNameWithoutExtension(file)+"-kit.gb",OverwritePrompt=false})if(f.ShowDialog()==DialogResult.OK){
                if(File.Exists(f.FileName))throw new Exception("Elige otro nombre para crear una copia.");
                Export(f.FileName);
                LoadFile(f.FileName);
            }
        });save.BackColor=orange;save.ForeColor=dark;
        ProjectTools();status=L("",24,437,720,11,Color.Silver);UpdateView();FormClosing+=delegate(object o,FormClosingEventArgs e){e.Cancel=!Discard();};
    }
    [STAThread] static int Main(string[] args){
        Application.EnableVisualStyles();
        try{
            var kit=new Kit();if(args.Length>0)kit.LoadFile(args[0]);
            #if TEST
            if(args.Length==3){
                for(int i=0;i<(Extended(kit.rom)?79:67);i++)Replace(kit.rom,i,args[1],32.70);
                kit.Export("build/test.gb");kit.LoadFile("build/test.gb");
                kit.selected=0;kit.Options();kit.variants.SelectedIndex=1;kit.UpdateView();kit.Show();Application.DoEvents();
                using(var bmp=new Bitmap(780,673)){kit.DrawToBitmap(bmp,kit.ClientRectangle);bmp.Save(args[2],System.Drawing.Imaging.ImageFormat.Png);}
                return Sum(kit.rom)==256*kit.rom[334]+kit.rom[335]?0:1;
            }
#endif
            Application.Run(kit);return 0;
        }catch(Exception ex){if(args.Length<3)MessageBox.Show(ex.Message);return 1;}
    }
}
