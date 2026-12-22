using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Text;
using System.Linq;
using System.IO;
using System.Windows.Forms;

partial class Kit {
    const int Ink=0x101329,BasePlate=0x525b7a,Steel=0xa8b1c8,Light=0xd6def0,Ice=0xeef5ff,
        Edge=0x626e8a,Well=0x222944,Blue=0x303f68,CRT=0x071c21,Green=0xadff61,Mint=0x70edb0,
        Aqua=0x72e3ff,Amber=0xffb33e,Pink=0xff8598,Violet=0xcb9bff,Dim=0x94a7c7;
    readonly int[] tags={Violet,Amber,Pink,Aqua,0xff945b,0xffdd66,0xaceb81,0xa596ff,0x64e5ca,Green};
    static int Clamp(int x,int a,int b){return Math.Max(a,Math.Min(b,x));}
    static Color C(int rgb){return Color.FromArgb(unchecked((int)0xff000000)|rgb);}
    Graphics canvas;
    readonly Dictionary<int,Font> type=new Dictionary<int,Font>();
    int option;
    void Fill(int x,int y,int w,int h,int c){
        if(w<=0||h<=0)return;
        using(var b=new SolidBrush(C(c)))canvas.FillRectangle(b,x,y,w,h);
    }
    void Line(int x,int y,int xx,int yy,int c,int width=1){
        using(var p=new Pen(C(c),width))canvas.DrawLine(p,x,y,xx,yy);
    }
    void Frame(int x,int y,int w,int h,int c){
        using(var pen=new Pen(C(c)))canvas.DrawRectangle(pen,x,y,w-1,h-1);
    }
    // A one-pixel highlight and a two-pixel shadow reproduce the chiseled system controls.
    void Panel3(int x,int y,int w,int h,int face,bool inset=false){
        Fill(x,y,w,h,Ink);
        Fill(x+1,y+1,w-2,h-2,inset?Edge:Ice);
        Fill(x+2,y+2,w-3,h-3,inset?Ice:Edge);
        Fill(x+2,y+2,w-5,h-5,face);
        if(inset){Fill(x+2,y+2,w-4,h-4,Ink);Fill(x+3,y+3,w-5,h-5,face);}
    }
    void Txt(string s,int x,int y,int w,int h,int size,int c,int align=0){
        if(String.IsNullOrEmpty(s)||w<1)return;
        Font font;
        if(!type.TryGetValue(size,out font))type.Add(size,font=new Font("Consolas",size,FontStyle.Bold,GraphicsUnit.Pixel));
        using(var brush=new SolidBrush(C(c)))
        using(var fmt=(StringFormat)StringFormat.GenericTypographic.Clone()){
            fmt.FormatFlags=StringFormatFlags.NoWrap;
            fmt.Trimming=StringTrimming.EllipsisCharacter;
            fmt.LineAlignment=StringAlignment.Center;
            fmt.Alignment=align<0?StringAlignment.Near:align==0?StringAlignment.Center:StringAlignment.Far;
            canvas.DrawString(s,font,brush,new RectangleF(x,y+1,w,h),fmt);
        }
    }
    readonly string[] glyph={
        "1e11111e101010","0e11111111110e","0f10101010100f","11121418141211","1f10101e10101f","1f040404040404",
        "1e11111111111e","0e11111f111111","1111111515150a"
    };
    void Pixels(int x,int y,int unit,string hex,int c,int width=8){
        for(int i=0;i<hex.Length/2;i++){
            int b=Convert.ToInt32(hex.Substring(i*2,2),16);
            for(int j=0;j<width;j++)if((b&(1<<(width-j-1)))!=0)Fill(x+j*unit,y+i*unit,unit,unit,c);
        }
    }
    void Brand(){
        var mode=canvas.InterpolationMode;canvas.InterpolationMode=InterpolationMode.NearestNeighbor;
        canvas.PixelOffsetMode=PixelOffsetMode.Half;
        canvas.DrawImage(badge,16,10,56,56);canvas.InterpolationMode=mode;canvas.PixelOffsetMode=PixelOffsetMode.Default;
        for(int i=0;i<9;i++){
            int x=85+18*i+(i<6?0:8);
            Pixels(x+2,18,3,glyph[i],Ink,5);Pixels(x,16,3,glyph[i],i<6?Ice:Amber,5);
        }
        Txt("S T U D I O",85,40,113,22,16,Aqua,-1);
        Fill(199,46,12,10,0x9158e1);Fill(213,46,12,10,0xff6165);Fill(227,46,12,10,Amber);Fill(241,46,12,10,Green);
    }
    static readonly string[] symbols={
        "0038448282824438","003c428199995a3c","0042ff8155aaff00","18187e81ff181818","00482492c9643800",
        "00102a55aa441000","0018287eff181800","061c387e1c386000","3c2424a581423c18","183c7e18187e3c18",
        "006090fe82fcfc00","fe9292fe82babaFE","0040607078604000","007e7e7e7e7e7e00",
        "00081c3e7f000000","0000007f3e1c0800","0008103e10080000","0010083e08100000",
        "00000018247ec300","001018fcfe181000","0008183f7f180800","003c428181423c00",
        "7e425a5a42427e00","0066ff7e3c180000","00187e1818180000","00183c7eff000000"
    };
    void Icon8(int index,int x,int y,int c,int scale=2){Pixels(x,y,scale,symbols[index],c);}
    bool Hot(int x,int y,int w,int h){return new Rectangle(x,y,w,h).Contains(pointer);}
    void Zone(int x,int y,int w,int h,Action click,string hint,Action<int> slide=null,Action<int> wheel=null){
        targets.Add(new Target{Box=new Rectangle(x,y,w,h),Click=click,Hint=hint,Slide=slide,Wheel=wheel});
    }
    void Key(int x,int y,int w,int h,string text,Action action,int color=Steel,bool down=false,int icon=-1,string tip=null,int size=16){
        bool on=action!=null,hot=on&&Hot(x,y,w,h)&&menu==0;
        bool pressed=held!=null&&held.Box==new Rectangle(x,y,w,h)&&hot;
        int face=down?Well:!on?0x8c97b1:hot?(color==Steel?Light:color):color;
        int fg=down?Green:!on?0x515e7b:Ink;
        Panel3(x,y,w,h,face,pressed||down);
        if(hot)Frame(x+3,y+3,w-7,h-7,down?Aqua:Ice);
        int a=pressed?1:0;
        if(icon>=0)Icon8(icon,x+10+a,y+(h-16)/2+a,fg);
        Txt(text,x+a+(icon<0?2:26),y+a-1,w-(icon<0?5:30),h,size,fg);
        if(on)Zone(x,y,w,h,action,tip??text);
    }
    void Screw(int x,int y){
        Fill(x+1,y+2,8,7,Light);Fill(x,y+2,9,5,Ink);Fill(x+2,y,5,9,Ink);
        Fill(x+2,y+1,5,7,Edge);Fill(x+1,y+2,7,5,Edge);
        Line(x+2,y+6,x+6,y+2,Ink);Line(x+2,y+7,x+7,y+2,Steel);
    }
    void Rack(int x,int y,int w,int h,string name,string number,int color=Aqua){
        Panel3(x,y,w,h,Steel);
        Fill(x+5,y+5,w-11,30,Well);
        Fill(x+5,y+5,5,30,color);
        Txt(name,x+20,y+5,w-87,30,17,Ice,-1);
        Txt(number,x+w-82,y+5,68,30,15,color,1);
    }
    void Worm(int x,int y){
        // Pocket Worm, with cream segments, twin eye stalks and studio cans.
        for(int i=0;i<13;i++){
            int xx=x+22+i*10,yy=y+49+(int)(Math.Sin(i*.73)*8);
            Fill(xx-1,yy-2,14,16,Ink);Fill(xx,yy,12,12,0xffbd63);
            Fill(xx+1,yy,11,8,0xffe6a4);Fill(xx+2,yy,6,3,Ice);
        }
        Fill(x+18,y+28,18,28,Ink);Fill(x+20,y+28,14,28,0xffd886);
        Fill(x+21,y+30,9,24,0xffeabc);
        for(int i=0;i<2;i++){
            int xx=x+8+i*18;
            Fill(xx+3,y+10,14,22,Ink);Fill(xx,y+13,20,16,Ink);
            Fill(xx+3,y+14,14,14,0xffeabc);Fill(xx+6,y+12,9,16,Ice);
            Fill(xx+10,y+17,6,8,Ink);Fill(xx+10,y+17,2,2,Ice);
        }
        Fill(x+9,y+3,36,5,Aqua);Fill(x+5,y+7,5,16,Aqua);Fill(x+44,y+7,5,16,Aqua);
        for(int i=0;i<2;i++){int xx=x+1+i*42;Fill(xx,y+19,10,18,Ink);Fill(xx+1,y+21,8,14,Violet);Fill(xx+3,y+21,2,12,Ice);}
    }
    void Header(){
        Fill(0,0,DeskW,DeskH,BasePlate);
        for(int y=77;y<DeskH-30;y+=4)Fill(0,y,DeskW,1,0x48516f);
        Fill(0,0,1200,75,Ink);Fill(1,1,1198,71,Well);Fill(0,0,1200,2,0x8292b6);
        Brand();
        string[] labels={"SAMPLES","SONGS","CONVERT"};
        for(int j=0;j<3;j++){
            int i=j,x=282+i*156;bool active=currentView==i;
            Panel3(x,14,152,46,active?Amber:Hot(x,14,152,46)?Light:Steel,active);
            Fill(x+10,25,32,23,active?Ink:Blue);
            Txt("F"+(i+1),x+10,25,32,23,15,active?Amber:Ice);
            Txt(labels[i],x+46,14,98,46,18,Ink);
            Zone(x,14,152,46,delegate{SwitchPage(i);},"F"+(i+1)+"  "+labels[i]);
        }
        for(int i=0;i<10;i++)Fill(774+i*6,20,3,34,Ink);
        bool save=currentView==1;
        Key(860,14,144,46,save?"OPEN SAV":"OPEN ROM",delegate{if(save)ChooseArchive();else OpenBank();},Steel,false,10,"Ctrl+O   Open a "+(save?"save file":"ROM"));
        Key(1010,14,176,46,save?"EXPORT SAV":"EXPORT ROM",delegate{if(save)ExportArchive();else SaveBank();},Green,false,11,"Ctrl+S   Save a new copy. Your original stays intact.");
    }
    void Foot(){
        Fill(0,701,1200,35,Ink);Fill(0,702,1200,1,Steel);
        bool a=currentView==1,pending=a?archiveDirty:changed||Tweaked;
        Fill(15,714,10,10,pending?Amber:Green);
        Txt((a?archiveName:Path.GetFileName(file))+(pending?" *":""),34,702,266,34,16,Ice,-1);
        var t=focus>=0&&focus<targets.Count?targets[focus]:Under(pointer);
        string hint=notice!=""?notice:t!=null?t.Hint:currentView==0?"SPACE  Play    A/B  Compare    CTRL+Z  Undo    ENTER  Apply":a?"Select a slot to import, extract or reorder songs.":"Choose a file when prompted. Exports always use a new file.";
        Txt(hint,307,702,764,34,15,notice!=""?Green:Aqua,-1);
        Txt("RC10.1 / WIN",1066,702,118,34,15,Dim,1);
    }
    protected override void OnPaintBackground(PaintEventArgs e){}
    protected override void OnPaint(PaintEventArgs e){DrawDesk(e.Graphics,ClientSize);}
    void DrawDesk(Graphics g,Size size){
        var state=g.Save();
        canvas=g;targets.Clear();
        g.ScaleTransform(size.Width/(float)DeskW,size.Height/(float)DeskH);
        g.TextRenderingHint=TextRenderingHint.SingleBitPerPixelGridFit;
        Header();
        if(currentView==0)SamplesPage();else if(currentView==1)SongsPage();else ConvertPage();
        if(menu!=0)Popup();
        if(focus>=targets.Count)focus=-1;
        if(focus>=0){
            Rectangle r=targets[focus].Box;
            using(var border=new Pen(C(Pink),2)){border.DashStyle=DashStyle.Dash;g.DrawRectangle(border,r);}
        }
        Foot();canvas=null;g.Restore(state);
    }

    void SamplesPage(){
        int count=Extended(rom)?79:rom.Length>=131072?67:7;
        Rack(12,84,208,608,"ROM BANK",count+" PCM");
        for(int i=0;i<folders.Length;i++){
            int n=i,y=128+i*44;
            bool active=i==destination;
            int units=Math.Max(0,Math.Min(sizes[i],(defaultBank[i]==6||count==7?1:count==67?11:13)-firstId[i]));
            Panel3(21,y,189,42,active?Well:Hot(21,y,189,42)?Light:Steel,active);
            Fill(30,y+8,26,26,Ink);Icon8(n,35,y+13,tags[i]);
            Txt(folders[i].ToUpperInvariant(),65,y+1,98,40,18,active?Ice:Ink,-1);
            Txt(units.ToString("00"),165,y+1,31,40,16,active?tags[i]:Blue,1);
            if(active)Fill(203,y+5,3,31,tags[i]);
            Zone(21,y,189,42,delegate{PickBank(n,0);},"Open "+folders[n]+" and its WAV library");
        }
        Panel3(21,574,189,108,Well,true);
        for(int j=0;j<13;j++){
            int h=3+((j*11+j/4)%8);
            for(int i=0;i<h;i++)Fill(91+j*8,611-i*3,6,2,i>7?Amber:i>4?Mint:0x43879c);
        }
        Worm(35,585);
        Txt("P O C K E T   D A W",24,655,182,21,14,Ice);
        Rack(228,84,665,608,"SAMPLE EDITOR","4-BIT",Green);
        bool has=Available;
        string name=has?variants.SelectedItem.ToString():"No slots in this ROM";
        Key(239,128,40,42,"<",has?(Action)delegate{PickVoice(variants.SelectedIndex-1);}:null,Steel,false,-1,"Left   Previous sound",23);
        Panel3(282,128,339,42,Ink,true);
        Txt(name.ToUpperInvariant(),296,129,285,41,21,Green,-1);Icon8(15,592,141,Green);
        if(has)Zone(282,128,339,42,delegate{menu=1;option=variants.SelectedIndex;},"Choose a ROM slot",null,delegate(int d){PickVoice(variants.SelectedIndex-d);});
        Key(624,128,40,42,">",has?(Action)delegate{PickVoice(variants.SelectedIndex+1);}:null,Steel,false,-1,"Right   Next sound",23);
        Key(682,128,98,42,"CGB",delegate{StopAudio();model=0;},Steel,model==0,-1,"Preview Color hardware at 4096 Hz");
        Key(783,128,98,42,"DMG",delegate{StopAudio();model=1;},Steel,model==1,-1,"Preview original Game Boy at 2048 Hz");
        WaveDisplay();
        Key(239,417,95,40,"PLAY",has?(Action)PlayAudio:null,Green,clock.IsRunning,12,"Space   Play or stop the sample");
        Key(338,417,92,40,"STOP",StopAudio,Steel,false,13,"Esc   Stop playback");
        Key(434,417,88,40,"LOOP",delegate{looping=!looping;if(clock.IsRunning)PlayAudio();},Steel,looping);
        Key(536,417,110,40,"A: DRY",has?(Action)delegate{Compare(true);}:null,Steel,bypass,-1,"A   Hear the unprocessed slot");
        Key(649,417,110,40,"B: EDIT",has?(Action)delegate{Compare(false);}:null,Steel,!bypass,-1,"B   Hear the current sample settings");
        Key(770,417,111,40,"REVERSE",has?(Action)delegate{flipped=!flipped;Touch();}:null,Steel,flipped,-1,"Reverse the selected region");
        Fill(239,466,642,1,Edge);Fill(239,467,642,1,Ice);
        if(has){
            double ms=SlotPcm(rom,Slot(),model).Length/(double)(4096>>model);
            Fader(472,"START",startCut,1000,Amber,(ms*startCut).ToString("F1")+" ms",delegate(int a){startCut=Math.Min(a,endCut-1);});
            Fader(504,"END",endCut,1000,Amber,(ms*endCut).ToString("F1")+" ms",delegate(int a){endCut=Math.Max(startCut+1,a);});
            Fader(536,"GAIN",amp,200,Green,amp+" %",delegate(int a){amp=a;});
            Fader(568,"FADE IN",attack,100,Aqua,attack+" %",delegate(int a){attack=a;});
            Fader(600,"FADE OUT",release,100,Aqua,release+" %",delegate(int a){release=a;});
        }
        Key(239,642,101,39,"UNDO",past.Count>0||Tweaked?(Action)delegate{History(false);}:null,Steel,false,-1,"Ctrl+Z   Reset preview or undo a sample change");
        Key(344,642,101,39,"REDO",future.Count>0&&!Tweaked?(Action)delegate{History(true);}:null,Steel,false,-1,"Ctrl+Y   Restore a sample edit");
        Key(462,642,109,39,"RESET",Tweaked?(Action)ResetEdits:null,Steel,false,-1,"Reset preview controls");
        Key(582,642,145,39,"SAVE WAV",has?(Action)ExportWav:null,Steel,false,-1,"Export the edited sound in the selected model's sample rate");
        Key(738,642,143,39,"APPLY",Tweaked?(Action)ApplyEdit:null,Amber,false,-1,"Enter   Apply to both CGB and DMG in the working ROM");
        LibraryRack();
    }
    void Fader(int y,string label,int value,int max,int color,string output,Action<int> change){
        Txt(label,247,y,97,30,16,Ink,-1);
        const int x=355,w=397;
        Panel3(x-9,y+7,w+19,17,Ink,true);
        int p=x+value*w/max;
        Fill(x,y+14,p-x,4,0x68a6b0);
        for(int i=0;i<=20;i++)Fill(x+i*w/20,y+10,1,i%5==0?10:4,0x7889a1);
        Panel3(p-9,y+3,19,25,color);Fill(p-1,y+7,2,16,Ink);
        Panel3(768,y+2,112,27,Well,true);
        Txt(output,770,y+1,100,28,16,color,1);
        Zone(x-9,y,w+19,31,null,label+"    Drag the fader or use the wheel for fine adjustment.",
            delegate(int xx){change(Clamp(((xx-x)*max+w/2)/w,0,max));Touch();},
            delegate(int d){change(Clamp(value+d,0,max));Touch();});
    }
    void WaveDisplay(){
        const int x=253,w=613,y=211,height=161,mid=291;
        Panel3(239,178,642,231,CRT,true);
        if(!Available){Txt("OPEN A LARGER ROM FOR THIS BANK",245,208,629,162,20,Mint);return;}
        var raw=SlotPcm(rom,Slot(),model);
        var wet=bypass?raw:SlotPcm(Preview(),Slot(),model);
        int rate=4096>>model;
        int left=startCut*w/1000,right=Math.Max(left+1,endCut*w/1000);
        int hi=bypass?w:right,lo=bypass?0:left;
        double end=raw.Length*1000.0/rate;
        Txt((model==0?"CGB":"DMG")+"  "+rate+" Hz   /   "+wet.Length+" SAMPLES",x,183,290,24,15,Mint,-1);
        Txt((wet.Length*1000.0/rate).ToString("F1")+" ms   /   MAX "+(Cap(Slot())/2.048).ToString("F0")+" ms",x+295,183,317,24,15,Aqua,1);
        for(int i=0;i<=8;i++){
            int xx=x+w*i/8;
            Line(xx,y,xx,y+height,0x193e40);
            for(int t=0;t<=8;t++)Fill(xx-2,y+t*20,5,1,0x387372);
            if(i%2==0)Txt((end*i/8).ToString("F0")+" ms",i==0?xx:i==8?xx-94:xx-47,378,94,23,14,0x8bc4b6,i==0?-1:i==8?1:0);
        }
        for(int i=0;i<=8;i++)Line(x,y+i*20,x+w,y+i*20,i==4?0x498676:0x193e40);
        var pts=new Point[w];int[] low=new int[w],high=new int[w];
        for(int j=0;j<w;j++){
            bool use=j>=lo&&j<hi;var data=use?wet:raw;
            int r=use?j-lo:j,span=use?hi-lo:w;
            int a=r*data.Length/span,b=Math.Max(a+1,(r+1)*data.Length/span);
            low[j]=high[j]=mid+(128-data[a])*9/16;
            pts[j]=new Point(x+j,low[j]);
            for(int k=a+1;k<b;k++){int yy=mid+(128-data[k])*9/16;low[j]=Math.Max(yy,low[j]);high[j]=Math.Min(yy,high[j]);}
            Line(x+j,Math.Min(high[j],mid),x+j,Math.Max(low[j],mid),!use?0x233d44:j%3==0?0x196449:0x0e493b);
        }
        for(int j=0;j<w;j++){
            int color=j<lo||j>=hi?0x577779:Green;
            if(low[j]>high[j])Line(x+j,low[j],x+j,high[j],color);
            if(j>0&&j!=lo&&j!=hi)Line(x+j-1,pts[j-1].Y,x+j,pts[j].Y,color,2);
        }
        for(int side=0;side<2;side++){
            int q=x+(side==0?left:right);
            Fill(q-1,209,2,166,Amber);
            for(int k=0;k<8;k++)Fill(side==0?q:q-8+k,209+k,9-k,1,Amber);
            Fill(q-3,371,7,5,Amber);
        }
        if(clock.IsRunning){
            int pos=x+lo+(int)((hi-lo)*(clock.Elapsed.TotalMilliseconds%lengthMs)/lengthMs);
            Fill(pos,211,2,160,Ice);
        }
        bool movingStart=false,initial=true;
        Zone(x-6,207,w+12,171,null,"Drag the nearest orange marker to trim the sample.",delegate(int xx){
            int v=Clamp((xx-x)*1000/w,0,1000);
            if(initial){movingStart=Math.Abs(v-startCut)<=Math.Abs(v-endCut);initial=false;}
            if(movingStart)startCut=Math.Min(endCut-1,v);else endCut=Math.Max(startCut+1,v);
            Touch();
        });
    }

    void LibraryRack(){
        int n=sounds.Items.Count;
        Rack(901,84,287,608,"WAV LIBRARY",n.ToString("00"),Violet);
        Panel3(912,128,264,42,Well,true);Icon8(10,926,141,Amber);
        Txt(folders[group].ToUpperInvariant(),955,128,180,42,18,Ice,-1);Icon8(15,1146,141,Ice);
        Zone(912,128,264,42,delegate{menu=2;option=group;},"Browse a different WAV folder without switching ROM banks");
        Panel3(912,176,264,230,Ink,true);
        Zone(915,179,257,223,null,"Use the wheel to select a WAV file.",null,delegate(int d){if(n>0)sounds.SelectedIndex=Clamp(sounds.SelectedIndex-d,0,n-1);});
        if(n==0){
            for(int i=0;i<27;i++){
                int a=(int)(2+Math.Abs(Math.Sin(i*.55)*Math.Sin(i*.12))*26);
                Fill(965+i*6,258-a,4,a*2,i%5==1?Violet:0x7584b9);
            }
            Txt("DROP WAV FILES",914,301,258,23,19,Light);
            Txt("or press + ADD WAV",914,326,258,24,15,Dim);
        }else{
            int id=sounds.SelectedIndex;
            topFile=Clamp(topFile,Math.Max(0,id-7),Math.Max(0,id));
            for(int i=0;i<8&&topFile+i<n;i++){
                int j=topFile+i,y=183+27*i;bool on=j==id;
                Fill(920,y,240,26,on?Violet:Hot(920,y,240,26)?Well:Ink);
                Txt(sounds.Items[j].ToString(),928,y,226,26,15,on?Ink:Ice,-1);
                Zone(920,y,240,26,delegate{sounds.SelectedIndex=j;},sounds.Items[j].ToString(),null,delegate(int d){sounds.SelectedIndex=Clamp(id-d,0,n-1);});
            }
            if(n>8){
                Fill(1164,183,6,216,Well);Fill(1164,183+topFile*216/n,6,8*216/n,Violet);
                Zone(1161,183,12,216,null,"Select another file",null,delegate(int d){sounds.SelectedIndex=Clamp(id-d,0,n-1);});
            }
        }
        Key(912,415,130,38,"LISTEN",n>0?(Action)PreviewFile:null,Steel,false,12,"Listen to the library file before conversion");
        Key(1046,415,130,38,"STOP",StopAudio,Steel,false,13);
        Key(912,458,130,38,"+ ADD WAV",WavFiles,Steel,false,-1,"Copy WAV files to the current library folder");
        Key(1046,458,130,38,"FOLDER",PickLibrary,Steel,false,10,"Change root: "+library);
        Fill(912,508,264,1,Edge);Fill(912,509,264,1,Ice);
        bool bass=destination==0;
        Txt(bass?"808 ROOT FREQUENCY":"DESTINATION",915,518,260,23,16,Ink,-1);
        if(bass){
            Key(912,546,42,37,"-",delegate{rootHz=Math.Max(1500,rootHz-10);});
            Panel3(958,546,171,37,Well,true);
            Txt((rootHz/100.0).ToString("F2",System.Globalization.CultureInfo.InvariantCulture)+" Hz",960,546,167,37,18,Aqua);
            Zone(958,546,171,37,Tune,"Click to type the WAV root in Hz. Use the wheel for fine tuning.",null,delegate(int d){rootHz=Clamp(rootHz+d,1500,50000);});
            Key(1134,546,42,37,"+",delegate{rootHz=Math.Min(50000,rootHz+10);});
        }else{
            Panel3(912,546,264,37,Well,true);
            Txt(destination==9?"START / SAVE / OPEN":folders[destination].ToUpperInvariant()+"   "+(variants.SelectedIndex+1).ToString("00"),914,546,259,37,17,tags[destination]);
        }
        Txt("Auto trim   /   4-bit PCM",912,592,264,28,15,Blue);
        Key(912,632,130,48,"OPEN WAV",Available?(Action)OpenWav:null,Steel,false,-1,"Load a WAV file directly into this slot");
        Key(1046,632,130,48,"USE FILE",n>0&&Available?(Action)delegate{Patch(SelectedWav());}:null,Amber,false,-1,"Replace this slot with the selected library file");
    }
    void Popup(){
        targets.Clear();
        Zone(0,0,DeskW,DeskH,delegate{menu=0;},"Esc   Close menu");
        bool voice=menu==1;
        int n=voice?variants.Items.Count:folders.Length,x=voice?282:912,w=voice?339:264,h=n*29+12;
        Fill(x+5,175,w,h,Ink);Panel3(x,170,w,h,Well);
        for(int i=0;i<n;i++){
            int j=i,y=176+i*29;
            bool light=Hot(x+5,y,w-10,29)||j==option;
            if(light)Fill(x+5,y,w-11,28,Hot(x+5,y,w-10,29)?Amber:Aqua);
            Txt(voice?variants.Items[i].ToString().ToUpperInvariant():folders[i].ToUpperInvariant(),x+15,y,w-32,29,17,light?Ink:Ice,-1);
            Zone(x+5,y,w-10,29,delegate{if(voice)PickVoice(j);else SetGroup(j);},"Enter   Select     Esc   Close");
        }
    }
    void Records(ListBox list,int x,int y,int w,int row,int total){
        Panel3(x,y,w,row*total+12,Ink,true);
        for(int j=0;j<list.Items.Count;j++){
            int id=j,yy=y+6+j*row;
            string desc=list.Items[j].ToString().TrimStart();
            bool active=list.SelectedIndex==j;
            Fill(x+6,yy,w-13,row-1,active?Amber:Hot(x+5,yy,w-12,row)?Blue:j%2==0?Well:Ink);
            Txt(desc.Substring(0,2),x+14,yy,40,row,16,active?Ink:Aqua);
            Txt(desc.Substring(2).TrimStart(),x+69,yy,w-82,row,16,active?Ink:desc.EndsWith("Empty")?Dim:Green,-1);
            Zone(x+6,yy,w-13,row,delegate{list.SelectedIndex=id;},desc,null,delegate(int d){list.SelectedIndex=Clamp(list.SelectedIndex-d,0,list.Items.Count-1);});
        }
    }
    void SongsPage(){
        int id=songs.SelectedIndex,t=templates.SelectedIndex;
        bool full=HasRecord(archive,id),preset=HasRecord(archive,t+17);
        Rack(12,84,619,608,"SONG MEMORY    /    "+archiveName,"17 SAV");
        Records(songs,23,129,596,28,17);
        Key(23,630,142,50,"MOVE UP",id>0?(Action)delegate{MoveTrack(-1);}:null,Steel,false,14);
        Key(169,630,145,50,"MOVE DOWN",id<16?(Action)delegate{MoveTrack(1);}:null,Steel,false,15);
        Key(318,630,148,50,"IMPORT SONG",delegate{ImportSong(false);},Green);
        Key(470,630,149,50,"SAVE .PDAW",full?(Action)delegate{ExportSong(false);}:null);
        Rack(639,84,549,316,"TEMPLATE MEMORY","03 TPL",Violet);
        Records(templates,651,129,525,36,3);
        Key(651,260,254,45,"SONG  >  TEMPLATE",full?(Action)delegate{CopySelection(false);}:null);
        Key(910,260,266,45,"TEMPLATE  >  SONG",preset?(Action)delegate{CopySelection(true);}:null);
        Key(651,313,165,44,"IMPORT .PDAW",delegate{ImportSong(true);});
        Key(821,313,173,44,"SAVE .PDAW",preset?(Action)delegate{ExportSong(true);}:null);
        Key(999,313,177,44,"DELETE TPL",preset?(Action)DeleteTemplate:null,Pink);
        Txt("Select a song and a template before copying.",648,362,529,27,16,Blue);
        Rack(639,409,549,283,"CARTRIDGE MEMORY","128 KB",Green);
        Panel3(651,454,525,128,Well,true);
        Txt("SONG SLOTS",671,462,290,29,15,Aqua,-1);
        int used=0;
        for(int i=0;i<17;i++){
            int j=i;if(HasRecord(archive,i))used++;
            int x=671+i*29;
            Fill(x,498,23,37,Ink);if(HasRecord(archive,i))Fill(x+3,501,17,31,Green);
            if(i==id)Frame(x-2,496,27,41,Amber);
            Txt((i+1).ToString("00"),x-1,539,26,26,14,i==id?Amber:Ice);
            Zone(x-2,496,27,66,delegate{songs.SelectedIndex=j;},"Select song "+(i+1));
        }
        Txt(used+" USED / "+(17-used)+" FREE",917,462,239,29,16,Green,1);
        Txt("Export the working copy to keep your changes.",651,591,526,26,16,Ink);
        Key(651,630,253,50,"NEW SAVE",delegate{OpenArchive(null);});
        Key(910,630,266,50,"EXPORT SAV COPY",delegate{ExportArchive();},Amber,false,11);
    }
    void ConvertPage(){
        Rack(12,84,1176,100,"FILE CONVERTER   /   POCKET DAW STUDIO","I/O");
        Txt("SAV SLOT",30,128,98,42,18,Ink,-1);
        Key(132,128,45,43,"-",delegate{slot.Value=Math.Max(1,slot.Value-1);});
        Panel3(182,128,90,43,Well,true);Txt(slot.Value.ToString("00"),182,128,90,43,24,Green);
        Key(277,128,45,43,"+",delegate{slot.Value=Math.Min(17,slot.Value+1);});
        Txt("Choose files for each conversion. The slot applies to .sav files only.",350,130,810,40,17,Blue,-1);
        string[] titles={"MIDI SEQUENCES","FL STUDIO 26","LSDj TRANSFER","AUDIO RENDER"};
        string[] info={"Type 0 / 1   •   Quantized steps","Use Pattern 1 and keep the channel names.","Experimental   /   Note and rhythm transfer","Stereo mix + PU1, PU2, WAV and NOISE stems"};
        string[] extraInfo={"Open a MIDI file or export a song from a SAV.","Build a project with your ROM's instruments.","Check the result in both trackers before use.","Requires Node.js and matching RC10.1 ROM symbols."};
        string[][] names={new[]{"IMPORT MIDI","EXPORT MIDI"},new[]{"EXPORT FLP","TEMPLATE","IMPORT FLP"},new[]{"LSDj > POCKET","POCKET > LSDj"},new[]{renderBusy?"RENDERING...":"EXPORT 5 WAV FILES"}};
        string[][] keys={new[]{"midiIn","midiOut"},new[]{"flOut","flTemplate","flIn"},new[]{"lsIn","lsOut"},new[]{"render"}};
        for(int i=0;i<4;i++){
            int x=12+(i%2)*592,y=195+i/2*253;int color=new[]{Aqua,Amber,Violet,Green}[i];
            Rack(x,y,584,244,titles[i],"0"+(i+1),color);
            Panel3(x+12,y+46,558,105,Well,true);
            for(int j=0;j<14;j++){
                int v=(j*7+3+i)%11;
                if(i==0){Fill(x+27+j*7,y+85-((j/2)*7)%25,6,9,color);Fill(x+27+j*7,y+125-v*2,5,8,color);}
                if(i==1){Fill(x+27+j*7,y+74,6,50,Ice);if(j%7!=2&&j%7!=6)Fill(x+32+j*7,y+74,4,27,Ink);}
                if(i==2){Fill(x+27+j*7,y+65,5,65,Ink);for(int k=0;k<8;k++)if((j+k)%4==0)Fill(x+27+j*7,y+66+k*8,5,6,color);}
                if(i==3)Fill(x+27+j*7,y+98-v*3,5,3+v*6,color);
            }
            Txt(info[i],x+141,y+55,421,40,16,color,-1);
            Txt(extraInfo[i],x+141,y+94,420,48,15,Ice,-1);
            int step=562/keys[i].Length;
            for(int j=0;j<keys[i].Length;j++){
                string k=keys[i][j];
                Key(x+12+j*step,y+168,step-5,57,names[i][j],k=="render"&&renderBusy?null:(Action)delegate{
                    if((k=="render"||k=="flOut"||k=="flTemplate")&&!ResolveEdits())return;
                    commands[k]();
                },j==0?color:Steel);
            }
        }
    }
}
