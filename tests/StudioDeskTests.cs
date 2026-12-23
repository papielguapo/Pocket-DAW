using System;
using System.IO;
using System.Drawing;
using System.Linq;
using System.Windows.Forms;
using System.Collections.Generic;

class VerifyDesk {
    [STAThread] public static void Main(){
        System.Threading.Thread.CurrentThread.CurrentCulture=System.Globalization.CultureInfo.GetCultureInfo("en-US");
        Application.EnableVisualStyles();
        Application.SetCompatibleTextRenderingDefault(false);
        Kit.TestDesk();
    }
}

partial class Kit {
    void ScreenCheck(string name,int w=DeskW,int h=DeskH){
        using(var b=new Bitmap(w,h))
        using(var g=Graphics.FromImage(b)){
            DrawDesk(g,b.Size);
            if(name!=null)b.Save("build/ui6/"+name+".png",System.Drawing.Imaging.ImageFormat.Png);
        }
    }
    void PressAt(int x,int y){
        ScreenCheck(null);var t=Under(new Point(x,y));
        if(t==null||t.Click==null)throw new Exception("Missing control at "+x+", "+y);
        t.Click();
    }
    public static void TestDesk(){
        Directory.CreateDirectory("build/ui6");
        using(var k=new Kit(Path.GetFullPath("build/ui6/Library-"+Guid.NewGuid().ToString("N")))){
            var pristine=ReadRom("build/pocket-daw.gb");
            Check(k.rom.SequenceEqual(pristine));k.ScreenCheck("Studio");
            k.PressAt(385,150);Check(k.menu==1);k.ScreenCheck("Slots");k.PressAt(355,215);Check(k.variants.SelectedIndex==1);
            for(int d=0;d<2;d++){
                k.model=d;
                string path=Path.Combine(k.library+"-"+d+".wav");
                var wave=k.SampleWav(false);WriteCopy(path,wave);
                int rate;Check(Audio(path,out rate).Length>0&&rate==(4096>>d));
                k.player.Stream=new MemoryStream(wave);k.StopAudio();
            }
            k.model=0;
            k.AddFiles(new[]{"assets/kit/808.wav","assets/kit/snare.wav","assets/kit/clap.wav","assets/kit/hh.wav"});
            Check(k.sounds.Items.Count==4);
            k.ScreenCheck("Library");k.ScreenCheck("Small",960,588);
            k.OnMouseDown(new MouseEventArgs(MouseButtons.Left,1,826,436,0));
            k.OnMouseUp(new MouseEventArgs(MouseButtons.Left,1,826,436,0));
            Check(k.flipped);k.pointer=new Point(-1,-1);
            k.ScreenCheck(null);k.Under(new Point(455,480)).Slide(405);
            k.Under(new Point(635,518)).Slide(655);
            k.Under(new Point(635,613)).Slide(555);
            k.ScreenCheck("Edit");k.PressAt(775,660);
            Check(k.changed&&!k.Tweaked&&!k.rom.SequenceEqual(pristine));
            var edited=k.rom;k.PressAt(260,656);Check(!k.changed&&k.rom.SequenceEqual(pristine));
            k.PressAt(390,662);Check(k.rom==edited);
            string temp=Path.Combine(k.library,"test.gb");
            WriteCopy(temp,k.rom);Check(ReadRom(temp).SequenceEqual(edited));
            bool denied=false;try{WriteCopy(temp,k.rom);}catch(IOException){denied=true;}Check(denied);
            k.History(false);
            HashSet<int> slots=new HashSet<int>();
            for(int i=0;i<10;i++){
                k.PressAt(55,145+44*i);
                for(int v=0;v<k.variants.Items.Count;v++){
                    k.PickVoice(v);slots.Add(k.Slot());
                    for(int d=0;d<2;d++){k.model=d;k.ScreenCheck(null);}
                }
            }
            Check(slots.Count==79);
            var custom=(byte[])pristine.Clone();
            foreach(int n in slots)Replace(custom,n,"assets/kit/808.wav",32.7);
            string patched=Path.Combine(k.library,"patched.gb");
            WriteCopy(patched,custom);Check(ReadRom(patched).SequenceEqual(custom));
            k.PickBank(0,0);
            for(int i=0;i<27;i++){k.flipped=true;k.Touch();k.ApplyEdit();}
            Check(k.past.Count==24);
            for(int i=0;i<24;i++)k.History(false);
            Check(k.past.Count==0&&k.future.Count==24);
            k.PressAt(500,36);Check(k.currentView==1);
            k.OpenArchive("Pocket-DAW-Playlist.sav");k.ScreenCheck("Songs");
            var save=(byte[])k.archive.Clone();
            int first=Enumerable.Range(0,20).FirstOrDefault(i=>!HasRecord(k.archive,i));
            k.FirstFreeSlot();Check(k.songs.SelectedIndex==first&&k.archive.SequenceEqual(save));
            k.songs.SelectedIndex=0;k.PressAt(230,645);k.PressAt(103,651);
            Check(k.archive.SequenceEqual(save));k.PressAt(665,36);
            Check(k.currentView==2&&k.commands.Count==8);k.ScreenCheck("Convert");
            k.PressAt(300,145);Check(k.slot.Value==2);
            Console.WriteLine("PASS 79 slots in CGB and DMG, all pages, WAV list, editing, history, file protection, save moves and 8 converters registered");
        }
    }
}
