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
    static bool Extended(byte[] b){return b!=null&&(b.Length==262144||b.Length==524288)&&Encoding.ASCII.GetString(b,0x21ff0,8)=="PDWAVE11";}
    Label bankLabel;
    int destination;
    readonly int[] firstId={0,0,0,0,0,6,0,4,10,0},sizes={13,6,13,13,13,7,4,6,3,1};
    int Slot(){
        int v=firstId[destination]+Math.Max(0,variants.SelectedIndex);
        return v==0?selected:7+(v-1)*6+selected;
    }
    void Destination(int j){destination=j;selected=defaultBank[j];Options();UpdateView();}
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
        if(variants.Items.Count==0)variants.Items.Add("Abre una ROM compatible");
        variants.SelectedIndex=0;
    }
    Button[] pads=new Button[10];
    Color dark=Color.FromArgb(8,17,42),slate=Color.FromArgb(28,57,104),lime=Color.FromArgb(176,246,52),orange=Color.FromArgb(255,157,24);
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
        Check(new FileInfo(path).Length==65536||new FileInfo(path).Length==131072||new FileInfo(path).Length==262144||new FileInfo(path).Length==524288);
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
        var l=new Label{Text=s,Bounds=new Rectangle(x,y,width,32),ForeColor=c,Font=new Font("Consolas",size,FontStyle.Bold),BackColor=Color.Transparent,AutoEllipsis=true};Controls.Add(l);return l;
    }
    Button B(string s,int x,int y,int width,Action run){
        var b=new Button{Text=s,Bounds=new Rectangle(x,y,width,38),FlatStyle=FlatStyle.Flat,BackColor=slate,ForeColor=Color.White,Cursor=Cursors.Hand};
        b.FlatAppearance.BorderSize=0;b.FlatAppearance.MouseOverBackColor=Color.FromArgb(74,101,119);b.Click+=delegate{try{run();}catch(Exception ex){MessageBox.Show(ex.Message,"Pocket DAW");}};Controls.Add(b);return b;
    }
    bool Discard(){return !changed||MessageBox.Show("¿Descartar cambios sin exportar?","Pocket DAW",MessageBoxButtons.YesNo)==DialogResult.Yes;}
    void Export(string path){using(var stream=File.Open(path,FileMode.CreateNew))stream.Write(rom,0,rom.Length);}
    void LoadFile(string path){rom=ReadRom(path);file=path;changed=false;Options();UpdateView();}
    void UpdateView(){
        title.Text=folders[destination];bankLabel.Text=names[selected];root.Enabled=selected==0;
        for(int i=0;i<10;i++){pads[i].BackColor=i==destination?lime:slate;pads[i].ForeColor=i==destination?dark:Color.White;}
        status.Text=rom==null?"Selecciona tu archivo .gb para empezar":Path.GetFileName(file)+(changed?"   •   Cambios sin exportar":"");
        detail.Text=Slot()==6?"START + GUARDAR + ABRIR    /    GBC + DMG":String.Format("CGB   4096 Hz      /      DMG   2048 Hz      /      Máx. {0:F2} s",Cap(Slot())/2048.0);scope.Invalidate();
    }
    protected override void OnPaintBackground(PaintEventArgs e){
        base.OnPaintBackground(e);
        using(var rail=new SolidBrush(Color.FromArgb(18,39,81))){
            e.Graphics.FillRectangle(rail,0,0,Width,66);
            using(var line=new SolidBrush(orange))e.Graphics.FillRectangle(line,0,66,Width,2);
            if(currentView==0){
                e.Graphics.FillRectangle(rail,775,88,1,562);
                e.Graphics.FillRectangle(rail,24,148,730,1);
                e.Graphics.FillRectangle(rail,24,554,730,1);
            }else{
                e.Graphics.FillRectangle(rail,24,148,1032,1);
                e.Graphics.FillRectangle(rail,537,174,1,445);
            }
        }
    }
    readonly string[] folders={"808s","Kicks","Snares","Hats","Claps","Percs","Crash","FX","Vocals","Startup"};
    readonly int[] defaultBank={0,4,1,2,3,4,5,5,5,6};
    readonly ListBox sounds=new ListBox();
    readonly Button[] groups=new Button[10];
    string library=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.MyDocuments),"Pocket DAW","Samples");
    int group=0;
    Label targetInfo;
    string Folder(){return Path.Combine(library,folders[group]);}
    string SelectedWav(){
        if(sounds.SelectedItem==null)throw new Exception("Selecciona un WAV de la biblioteca.");
        return Path.Combine(Folder(),sounds.SelectedItem.ToString());
    }
    void RefreshGroup(){
        sounds.Items.Clear();
        for(int i=0;i<groups.Length;i++){
            groups[i].BackColor=i==group?orange:slate;groups[i].ForeColor=i==group?dark:Color.White;
        }
        if(Directory.Exists(Folder())){
            foreach(string f in Directory.EnumerateFiles(Folder(),"*.wav").OrderBy(t=>t))
                if(Path.GetExtension(f).Equals(".wav",StringComparison.OrdinalIgnoreCase))sounds.Items.Add(Path.GetFileName(f));
        }
        if(sounds.Items.Count>0)sounds.SelectedIndex=0;
        targetInfo.Text=folders[group].ToUpperInvariant()+"   /   "+sounds.Items.Count+" WAV";
    }
    void AddFiles(string[] files){
        Directory.CreateDirectory(Folder());
        foreach(string f in files){
            if(!File.Exists(f)||!String.Equals(Path.GetExtension(f),".wav",StringComparison.OrdinalIgnoreCase))continue;
            string dest=Path.Combine(Folder(),Path.GetFileName(f));
            if(String.Equals(dest,f,StringComparison.OrdinalIgnoreCase))continue;
            int suffix=2;
            while(File.Exists(dest))dest=Path.Combine(Folder(),Path.GetFileNameWithoutExtension(f)+" ("+(suffix++)+").wav");
            File.Copy(f,dest,false);
        }
        RefreshGroup();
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
    void ApplyFile(){
        if(rom==null)throw new Exception("Abre una ROM primero.");
        string wav=SelectedWav();int n=Slot();
        var copy=(byte[])rom.Clone();bool cut=Replace(copy,n,wav,(double)root.Value);
        string info=Path.GetFileName(wav)+"\n"+names[selected]+"  /  "+variants.Text+
            String.Format("\nCapacidad de la ROM: {0:F2} s",Cap(n)/2048.0);
        if(cut)info+="\nSe recortará el final del audio.";
        if(MessageBox.Show(info+"\n\n¿Sustituir este sonido en la copia de trabajo?","Pocket DAW",MessageBoxButtons.YesNo,MessageBoxIcon.Question,MessageBoxDefaultButton.Button2)!=DialogResult.Yes)return;
        rom=copy;changed=true;UpdateView();Hear();
    }
    static string ConfigPath(){return Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"PocketDAW","studio-library.txt");}
    void PrepareLibrary(){foreach(string name in folders)Directory.CreateDirectory(Path.Combine(library,name));}
    void Library(){
        #if !TEST
        try{
            if(File.Exists(ConfigPath()) && Directory.Exists(File.ReadAllText(ConfigPath())))library=File.ReadAllText(ConfigPath());
            PrepareLibrary();
        }catch(Exception ex){MessageBox.Show(ex.Message);}
        #endif
        L("BIBLIOTECA WAV",795,94,260,14,Color.White);
        for(int i=0;i<folders.Length;i++){
            int j=i;var b=B(folders[i],795+(i%2)*134,140+(i/2)*36,126,delegate{
                group=j;Destination(j);RefreshGroup();
            });b.Height=31;groups[i]=b;
        }
        targetInfo=L("",795,330,262,11,lime);
        sounds.SetBounds(795,363,260,115);sounds.BackColor=Color.FromArgb(9,17,28);sounds.ForeColor=Color.White;
        sounds.Font=new Font("Consolas",10);sounds.BorderStyle=BorderStyle.None;sounds.IntegralHeight=false;sounds.HorizontalScrollbar=true;
        Controls.Add(sounds);sounds.AllowDrop=true;
        sounds.DragEnter+=delegate(object o,DragEventArgs e){if(e.Data.GetDataPresent(DataFormats.FileDrop))e.Effect=DragDropEffects.Copy;};
        sounds.DragDrop+=delegate(object o,DragEventArgs e){try{AddFiles((string[])e.Data.GetData(DataFormats.FileDrop));}catch(Exception ex){MessageBox.Show(ex.Message);}};
        B("+ WAV",795,492,126,delegate{
            using(var f=new OpenFileDialog{Filter="WAV|*.wav",Multiselect=true})if(f.ShowDialog()==DialogResult.OK)AddFiles(f.FileNames);
        });
        B("Carpeta",929,492,126,delegate{
            using(var f=new FolderBrowserDialog{Description="Carpeta de biblioteca que contiene 808s, Kicks, Hats, FX, Vocals...",SelectedPath=library})
                if(f.ShowDialog()==DialogResult.OK){library=f.SelectedPath;PrepareLibrary();RefreshGroup();Directory.CreateDirectory(Path.GetDirectoryName(ConfigPath()));File.WriteAllText(ConfigPath(),library);}
        });
        B("Preescucha",795,539,126,ListenFile);
        B("Stop",929,539,126,player.Stop);
        var put=B("Aplicar WAV a la ROM",795,586,260,ApplyFile);put.BackColor=lime;put.ForeColor=dark;
        L("Arrastra WAV a la lista",795,636,264,10,Color.LightGray);
        RefreshGroup();
    }
    Bitmap StudioBadge(){
        using(var file=typeof(Kit).Assembly.GetManifestResourceStream("badge.png")){
            if(file==null)return Icon.ToBitmap();
            using(var image=Image.FromStream(file))return new Bitmap(image);
        }
    }
    Kit(){
        Text="Pocket DAW Studio   /   Studio Edition";AutoScaleMode=AutoScaleMode.None;ClientSize=new Size(1080,673);DoubleBuffered=true;BackColor=dark;Font=new Font("Segoe UI",10,FontStyle.Bold);StartPosition=FormStartPosition.CenterScreen;FormBorderStyle=FormBorderStyle.FixedSingle;MaximizeBox=false;
        Icon=Icon.ExtractAssociatedIcon(Application.ExecutablePath);
        var logo=new PictureBox{Bounds=new Rectangle(14,3,68,66),Image=StudioBadge(),SizeMode=PictureBoxSizeMode.Zoom,BackColor=Color.Transparent};Controls.Add(logo);
        L("POCKET DAW",91,10,242,20,orange);L("STUDIO EDITION",94,42,270,10,Color.White);
        int sampleStart=Controls.Count;
        Library();
        var open=B("Abrir ROM .gb",24,90,188,delegate{using(var f=new OpenFileDialog{Filter="Pocket DAW|*.gb"})if(Discard()&&f.ShowDialog()==DialogResult.OK)LoadFile(f.FileName);});
        open.BackColor=Color.FromArgb(52,82,103);
        status=L("",238,99,515,11,Color.White);
        L("BANCO DE DESTINO",24,172,202,12,lime);
        L("SONIDO DE LA ROM",240,172,430,12,lime);
        int shift=Controls.Count;
        for(int i=0;i<10;i++){
            int j=i;pads[i]=B(folders[i],24+98*(i%2),83+(i/2)*45,92,delegate{Destination(j);});
        }
        L("Cada grupo usa sus",24,322,205,10,Color.LightGray);
        L("propias variantes.",24,343,205,10,Color.LightGray);
        title=L("",238,82,500,15,lime);detail=L("",238,120,520,10,Color.LightGray);
        variants.SetBounds(488,82,265,36);variants.BackColor=slate;variants.ForeColor=Color.White;variants.FlatStyle=FlatStyle.Flat;variants.DropDownStyle=ComboBoxStyle.DropDownList;
        Controls.Add(variants);variants.SelectedIndexChanged+=delegate{UpdateView();};title.Width=244;
        scope.Bounds=new Rectangle(240,156,514,136);scope.BackColor=Color.FromArgb(15,23,29);Controls.Add(scope);
        scope.Paint+=delegate(object o,PaintEventArgs e){
            var g=e.Graphics;
            using(var grid=new Pen(Color.FromArgb(43,58,75))){
                for(int i=0;i<514;i+=16)for(int j=4;j<136;j+=16)g.DrawLine(grid,i,j,i,j+2);
                g.DrawLine(grid,0,68,513,68);
            }
            if(rom==null){g.DrawString("OPEN ROM  /  .GB",Font,Brushes.LightSlateGray,188,42);return;}
            var x=Samples();
            using(var pen=new Pen(lime,2))using(var fill=new Pen(Color.FromArgb(45,82,72))){
                int last=68;
                for(int i=0;i<514;i++){
                    int start=i*x.Length/514,end=Math.Max(start+1,(i+1)*x.Length/514);
                    int low=255,high=0;
                    for(int j=start;j<end;j++){low=Math.Min(low,(int)x[j]);high=Math.Max(high,(int)x[j]);}
                    int y=132-x[start]/2;
                    g.DrawLine(fill,i,Math.Min(68,132-high/2),i,Math.Max(68,132-low/2));
                    g.DrawLine(pen,Math.Max(0,i-1),last,i,y);last=y;
                }
            }
        };
        L("Raíz del WAV 808 (Hz)",238,310,180,10,Color.White);root.SetBounds(422,308,95,28);root.BackColor=slate;root.ForeColor=Color.White;root.DecimalPlaces=2;root.Maximum=500;root.Minimum=15;root.Value=32.70M;Controls.Add(root);
        bankLabel=L("",531,310,228,10,lime);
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
        for(int i=shift;i<Controls.Count;i++)Controls[i].Top+=122;
        L("CÓMO CAMBIAR UN SONIDO",24,575,730,11,orange);
        L("Elige el banco y la variante. Importa un WAV o aplica uno de la biblioteca.",24,605,745,11,Color.White);
        L("Exporta una copia .gb para conservar los cambios.",24,635,740,11,Color.LightGray);
        CapturePage(0,sampleStart);ProjectTools();UpdateView();
        FormClosing+=delegate(object o,FormClosingEventArgs e){e.Cancel=!Discard()||!CloseArchive();};
    }
    [STAThread] static int Main(string[] args){
        Application.EnableVisualStyles();
        try{
            var kit=new Kit();if(args.Length>0)kit.LoadFile(args[0]);
            #if TEST
            if(args.Length==3){
                kit.library=Path.GetFullPath(Path.Combine("build", Guid.NewGuid().ToString("N")));kit.PrepareLibrary();
                kit.Show();Application.DoEvents();
                var mapped=new System.Collections.Generic.HashSet<int>();
                for(int j=9;j>=0;j--){
                    kit.groups[j].PerformClick();
                    if(kit.selected!=kit.defaultBank[j]||kit.group!=j||kit.variants.Items.Count!=kit.sizes[j])return 4;
                    kit.pads[j].PerformClick();
                    for(int i=0;i<kit.sizes[j];i++){
                        kit.variants.SelectedIndex=i;
                        if(!mapped.Add(kit.Slot()))return 6;
                    }
                    kit.AddFiles(new[]{args[1],args[1]});if(kit.sounds.Items.Count!=2)return 5;
                }
                kit.variants.SelectedIndex=1;kit.UpdateView();Application.DoEvents();
                using(var bmp=new Bitmap(kit.Width,kit.Height)){kit.DrawToBitmap(bmp,new Rectangle(Point.Empty,kit.Size));bmp.Save("previews/studio-simple.png",System.Drawing.Imaging.ImageFormat.Png);}
                for(int i=0;i<(Extended(kit.rom)?79:67);i++)Replace(kit.rom,i,args[1],32.70);
                kit.OpenArchive(null);
                foreach(int tab in new[]{1,2,0}){
                    kit.View(tab);Application.DoEvents();
                    if(tab>0)using(var shot=new Bitmap(kit.Width,kit.Height)){
                        kit.DrawToBitmap(shot,new Rectangle(Point.Empty,kit.Size));
                        shot.Save("previews/studio-"+tab+".png",System.Drawing.Imaging.ImageFormat.Png);
                    }
                }
                var testPath=kit.library+".gb";kit.Export(testPath);kit.LoadFile(testPath);
                kit.selected=0;kit.Options();kit.variants.SelectedIndex=1;kit.UpdateView();kit.Show();Application.DoEvents();
                using(var bmp=new Bitmap(kit.Width,kit.Height)){kit.DrawToBitmap(bmp,new Rectangle(Point.Empty,kit.Size));bmp.Save(args[2],System.Drawing.Imaging.ImageFormat.Png);}
                return Sum(kit.rom)==256*kit.rom[334]+kit.rom[335]?0:1;
            }
#endif
            Application.Run(kit);return 0;
        }catch(Exception ex){if(args.Length<3)MessageBox.Show(ex.Message);return 1;}
    }
}
