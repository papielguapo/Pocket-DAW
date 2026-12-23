using System;
using System.Collections.Generic;
using System.Drawing;
using System.IO;
using System.Linq;
using System.Media;
using System.Text;
using System.Windows.Forms;

partial class Kit {
    const int DeskW=1200,DeskH=736;
    int currentView,model,topFile,menu;
    int startCut,endCut=1000,amp=100,attack,release;
    int rootHz=3270;
    bool flipped,bypass,renderBusy,looping;
    readonly NumericUpDown slot=new NumericUpDown{Minimum=1,Maximum=20,Value=1};
    readonly Dictionary<string,Action> commands=new Dictionary<string,Action>();
    readonly Timer ticker=new Timer{Interval=32};
    readonly System.Diagnostics.Stopwatch clock=new System.Diagnostics.Stopwatch();
    double lengthMs;
    Bitmap badge;
    byte[] clean,staged;
    string notice="";
    DateTime noticeUntil;
    bool Available {get{return rom!=null && variants.SelectedIndex>=0;}}
    bool Tweaked {get{return startCut!=0||endCut!=1000||amp!=100||attack!=0||release!=0||flipped;}}
    void Register(string k,Action a){commands.Add(k,a);}
    void Safe(Action a){
        if(a==null)return;
        try{a();}
        catch(OperationCanceledException){}
        catch(Exception ex){MessageBox.Show(this,ex.Message,"Pocket DAW Studio",MessageBoxButtons.OK,MessageBoxIcon.Warning);}
        Invalidate();
    }
    void Note(string s){notice=s;noticeUntil=DateTime.UtcNow.AddSeconds(5);ticker.Start();Invalidate();}
    void RefreshGroup(){
        topFile=0;sounds.Items.Clear();
        try{
            if(Directory.Exists(Folder()))
                foreach(string path in Directory.EnumerateFiles(Folder(),"*.wav").OrderBy(p=>p,StringComparer.OrdinalIgnoreCase))
                    if(Path.GetExtension(path).Equals(".wav",StringComparison.OrdinalIgnoreCase))sounds.Items.Add(Path.GetFileName(path));
        }catch(UnauthorizedAccessException){Note("Library access denied. Use Folder to choose another location.");}
        catch(IOException){Note("Library unavailable. Use Folder to choose another location.");}
        if(sounds.Items.Count>0)sounds.SelectedIndex=0;
    }
    void PickLibrary(){
        using(var d=new FolderBrowserDialog{Description="Choose a root folder for the 10 sample banks.",SelectedPath=library}){
            if(d.ShowDialog()!=DialogResult.OK)return;
            string old=library;
            try{
                library=d.SelectedPath;PrepareLibrary();
                Directory.CreateDirectory(Path.GetDirectoryName(ConfigPath()));
                File.WriteAllText(ConfigPath(),library);
            }catch{library=old;throw;}
            RefreshGroup();Note("Library: "+library);
        }
    }
    void WavFiles(){
        using(var dlg=new OpenFileDialog{Title="Copy WAV files to "+folders[group],Filter="Wave files|*.wav",Multiselect=true})
            if(dlg.ShowDialog()==DialogResult.OK)AddFiles(dlg.FileNames);
    }
    void SetGroup(int i){group=i;menu=0;RefreshGroup();}
    void StopAudio(){
        clock.Reset();player.Stop();var old=player.Stream;
        if(old!=null){player.Stream=null;old.Dispose();}
        if(notice=="")ticker.Stop();
    }
    byte[] SampleWav(bool original){
        byte[] pcm=SlotPcm(original?rom:Preview(),Slot(),model);
        using(var stream=new MemoryStream()){
            var w=new BinaryWriter(stream);
            int rate=4096>>model;
            w.Write(Encoding.ASCII.GetBytes("RIFF"));w.Write(36+pcm.Length);w.Write(Encoding.ASCII.GetBytes("WAVEfmt "));
            w.Write(16);w.Write(65537);w.Write(rate);w.Write(rate);w.Write((short)1);w.Write((short)8);
            w.Write(Encoding.ASCII.GetBytes("data"));w.Write(pcm.Length);w.Write(pcm);
            return stream.ToArray();
        }
    }
    void PlayAudio(){
        if(!Available)return;
        StopAudio();
        var stream=new MemoryStream(SampleWav(bypass));
        player.Stream=stream;
        lengthMs=(stream.Length-44)*1000.0/(4096>>model);
        if(looping)player.PlayLooping();else player.Play();
        clock.Restart();ticker.Start();
    }
    void Compare(bool original){bypass=original;PlayAudio();}
    void PreviewFile(){
        StopAudio();ListenFile();Note("Auditioning "+sounds.SelectedItem);
    }
    void ExportWav(){
        SaveNew(SampleWav(false),"Wave file|*.wav",folders[destination]+"-"+(variants.SelectedIndex+1).ToString("00")+(model==0?"-CGB":"-DMG")+".wav");
    }
    void OpenWav(){
        using(var f=new OpenFileDialog{Title="Replace the current ROM slot from a WAV file",Filter="Wave files|*.wav"})
            if(f.ShowDialog()==DialogResult.OK)Patch(f.FileName);
    }
    void Tune(){
        using(var box=new Form{Text="808 root frequency",ClientSize=new Size(316,144),FormBorderStyle=FormBorderStyle.FixedDialog,
            StartPosition=FormStartPosition.CenterParent,BackColor=C(Steel),MinimizeBox=false,MaximizeBox=false,ShowInTaskbar=false})
        using(var face=new Font("Consolas",11,FontStyle.Bold)){
            box.Font=face;
            var input=new NumericUpDown{Minimum=15,Maximum=500,Value=rootHz/100M,DecimalPlaces=2,Increment=.01M,
                Bounds=new Rectangle(16,49,284,28),ForeColor=C(Green),BackColor=C(Ink)};
            var ok=new Button{Text="SET ROOT",DialogResult=DialogResult.OK,Bounds=new Rectangle(165,90,135,38),BackColor=C(Amber)};
            var reset=new Button{Text="C1 / 32.70",Bounds=new Rectangle(16,90,135,38)};
            reset.Click+=delegate{input.Value=32.70M;};
            box.Controls.AddRange(new Control[]{input,reset,ok,new Label{Text="Input WAV root (15 - 500 Hz)",Bounds=new Rectangle(16,14,284,30)}});
            box.AcceptButton=ok;
            box.Shown+=delegate{input.Focus();input.Select(0,input.Text.Length);};
            if(box.ShowDialog(this)==DialogResult.OK)rootHz=(int)Math.Round(input.Value*100);
        }
    }
    // A history entry is an immutable ROM snapshot and its rack location.
    class Revision {public byte[] Data; public int BankId,Index;}
    readonly List<Revision> past=new List<Revision>(),future=new List<Revision>();
    Revision Here(){return new Revision{Data=rom,BankId=destination,Index=variants.SelectedIndex};}
    void ResetEdits(){StopAudio();startCut=attack=release=0;endCut=1000;amp=100;flipped=false;Touch();}
    void Touch(){
        staged=null;bypass=false;
        if(clock.IsRunning&&!looping)StopAudio();
        if(looping&&clock.IsRunning&&held==null)PlayAudio();
        Invalidate();
    }
    byte[] Preview(){
        if(!Tweaked)return rom;
        return staged??(staged=EditPcm(rom,Slot(),startCut,endCut,amp,flipped,attack,release));
    }
    void CommitSample(byte[] data){
        if(data==rom)return;
        past.Add(Here());if(past.Count>24)past.RemoveAt(0);future.Clear();
        rom=data;changed=rom!=clean;ResetEdits();Note("Sample updated in working ROM. Export ROM to keep your changes.");
    }
    void ApplyEdit(){CommitSample(Preview());}
    bool ResolveEdits(){
        if(!Tweaked)return true;
        var a=MessageBox.Show(this,"Apply the current sample settings?\nChoose No to reset these controls.","Sample editor",
            MessageBoxButtons.YesNoCancel,MessageBoxIcon.Question);
        if(a==DialogResult.Cancel)return false;
        if(a==DialogResult.Yes)ApplyEdit();else ResetEdits();
        return true;
    }
    void History(bool redo){
        if(Tweaked){if(!redo)ResetEdits();return;}
        var src=redo?future:past;var dst=redo?past:future;
        if(src.Count==0)return;
        var r=src[src.Count-1];src.RemoveAt(src.Count-1);
        dst.Add(new Revision{Data=rom,BankId=r.BankId,Index=r.Index});
        rom=r.Data;changed=rom!=clean;PickBank(r.BankId,r.Index);Note(redo?"Redid sample change":"Undid sample change");
    }
    void PickBank(int i,int v){
        menu=0;if(!ResolveEdits())return;
        ResetEdits();destination=i;selected=defaultBank[i];Options();
        if(variants.Items.Count>0)variants.SelectedIndex=Math.Min(v,variants.Items.Count-1);
        SetGroup(i);
    }
    void PickVoice(int v){
        menu=0;
        if(!Available||!ResolveEdits())return;
        ResetEdits();int n=variants.Items.Count;variants.SelectedIndex=(v%n+n)%n;
    }
    void Patch(string wav){
        if(!Available||!ResolveEdits())return;
        byte[] copy=(byte[])rom.Clone();
        bool cut=Replace(copy,Slot(),wav,rootHz/100.0);
        string info=Path.GetFileName(wav)+"\n\nReplace "+folders[destination]+" / "+variants.SelectedItem+" in the working ROM?";
        if(cut)info+="\nThe sample exceeds the slot limit. Its tail will be trimmed.";
        if(MessageBox.Show(this,info,"Load WAV",MessageBoxButtons.YesNo,MessageBoxIcon.Question,MessageBoxDefaultButton.Button2)!=DialogResult.Yes)return;
        CommitSample(copy);PlayAudio();
    }
    bool SaveBank(){
        byte[] export=Preview();
        if(!SaveNew(export,"Pocket DAW cartridge|*.gb",Path.GetFileNameWithoutExtension(file)+"-edit.gb"))return false;
        CommitSample(export);clean=rom;changed=false;Note("ROM copy exported");return true;
    }
    bool CloseBank(){
        if(!changed&&!Tweaked)return true;
        var q=MessageBox.Show(this,"Export your ROM edits before continuing?\nChoose No to discard the working copy.","Pocket DAW Studio",MessageBoxButtons.YesNoCancel,MessageBoxIcon.Warning);
        return q==DialogResult.No||(q==DialogResult.Yes&&SaveBank());
    }
    void SetRom(byte[] data,string path){
        if(!CloseBank())return;
        ResetEdits();rom=clean=data;changed=false;file=path;past.Clear();future.Clear();
        PickBank(0,1);currentView=0;
    }
    void LoadFile(string path){SetRom(ReadRom(path),path);}
    void OpenBank(){
        using(var f=new OpenFileDialog{Title="Open a Pocket DAW cartridge",Filter="Pocket DAW ROM|*.gb;*.gbc"})
            if(f.ShowDialog()==DialogResult.OK)LoadFile(f.FileName);
    }
    void SwitchPage(int i){menu=0;notice="";focus=-1;StopAudio();currentView=i;Invalidate();}
    void LoadDrop(string[] paths){
        if(paths.Length==0)return;
        var p=paths[0];var ext=Path.GetExtension(p).ToLowerInvariant();
        if(ext==".gb"||ext==".gbc")LoadFile(p);
        else if(ext==".sav"){OpenArchive(p);SwitchPage(1);}
        else if(ext==".pdaw"){SwitchPage(1);PutSong(Pick(),ReadPocketFile(p,false));}
        else if(ext==".wav"){SwitchPage(0);AddFiles(paths);Note("Copied WAV files to "+folders[group]+". Select a file and press Use File.");}
        else Note("Drop a .gb, .gbc, .sav, .pdaw or .wav file.");
    }

    class Target {
        public Rectangle Box;
        public Action Click;
        public Action<int> Slide,Wheel;
        public string Hint;
    }
    readonly List<Target> targets=new List<Target>();
    Target held;
    int focus=-1;
    Point pointer=new Point(-1,-1);
    Target Under(Point p){return targets.FindLast(t=>t.Box.Contains(p));}
    Point Local(Point p){return new Point(p.X*DeskW/Math.Max(1,ClientSize.Width),p.Y*DeskH/Math.Max(1,ClientSize.Height));}
    protected override void OnMouseMove(MouseEventArgs e){
        base.OnMouseMove(e);
        Target prior=Under(pointer);focus=-1;
        pointer=Local(e.Location);var t=Under(pointer);
        Cursor=t==null?Cursors.Default:t.Slide!=null?Cursors.SizeWE:Cursors.Hand;
        if(held!=null&&held.Slide!=null){held.Slide(pointer.X);Invalidate();}
        else if(prior!=t)Invalidate();
    }
    protected override void OnMouseLeave(EventArgs e){pointer=new Point(-1,-1);Invalidate();base.OnMouseLeave(e);}
    protected override void OnMouseCaptureChanged(EventArgs e){if(!Capture){held=null;Invalidate();}base.OnMouseCaptureChanged(e);}
    protected override void OnMouseDown(MouseEventArgs e){
        base.OnMouseDown(e);if(e.Button!=MouseButtons.Left)return;
        pointer=Local(e.Location);focus=-1;held=Under(pointer);
        if(held==null)return;
        Capture=true;if(held.Slide!=null)held.Slide(pointer.X);Invalidate();
    }
    protected override void OnMouseUp(MouseEventArgs e){
        var old=held;held=null;Capture=false;pointer=Local(e.Location);
        base.OnMouseUp(e);
        if(old!=null&&old.Box.Contains(pointer)&&old.Click!=null)Safe(old.Click);
        else if(old!=null&&old.Slide!=null&&clock.IsRunning&&looping)Safe(PlayAudio);
        Invalidate();
    }
    protected override void OnMouseWheel(MouseEventArgs e){
        var t=Under(Local(e.Location));int direction=Math.Sign(e.Delta);
        if(t!=null&&t.Wheel!=null)Safe(delegate{t.Wheel(direction);});
        else base.OnMouseWheel(e);
    }
    void FirstFreeSlot(){
        if(archive==null){notice="Open a save or create a new one first.";Invalidate();return;}
        for(int i=0;i<20;i++)if(!HasRecord(archive,i)){
            songs.SelectedIndex=i;
            notice="Slot "+(i+1).ToString("00")+" is empty. Import a song, then export a SAV copy.";
            Invalidate();return;
        }
        notice="All 20 slots are used. Export a copy before making changes.";Invalidate();
    }
    protected override bool ProcessCmdKey(ref Message m,Keys k){
        if(k==Keys.F4){
            MessageBox.Show(this,currentView==0?
              "Choose a bank and a sound. Use Space to listen and A or B to compare.\nPress Enter to apply the preview. Ctrl+Z and Ctrl+Y undo and redo edits.\nCtrl+S exports a new ROM. Keep your original ROM and save together.":
              currentView==1?"Ctrl+O opens a save. Ctrl+F selects the first empty slot.\nImport a compatible song or move tracks to arrange your set.\nCtrl+S exports a SAV copy. Keep the original as a backup.\nThe 20 slots share storage. An empty slot does not guarantee enough space.":
              "Select the source slot and conversion direction. Choose the files when prompted.\nCheck the result in an emulator before transferring it to a cartridge.",
              "Pocket DAW Studio 1.1  /  Quick guide",MessageBoxButtons.OK,MessageBoxIcon.Information);
            return true;
        }
        if(currentView==1&&menu==0&&k==(Keys.Control|Keys.F)){Safe(FirstFreeSlot);return true;}
        if(menu!=0){
            if(k==Keys.Escape){menu=0;Invalidate();return true;}
            if(k==Keys.Up||k==Keys.Down||k==Keys.Enter){
                int max=menu==1?variants.Items.Count:folders.Length;
                if(k==Keys.Enter)Safe(delegate{if(menu==1)PickVoice(option);else SetGroup(option);});
                else option=(option+(k==Keys.Down?1:max-1))%max;
                Invalidate();return true;
            }
            menu=0;Invalidate();
        }
        if(k>=Keys.F1&&k<=Keys.F3){SwitchPage((int)k-(int)Keys.F1);return true;}
        if(k==Keys.Tab||k==(Keys.Shift|Keys.Tab)){
            if(targets.Count==0)return true;
            int delta=k==Keys.Tab?1:-1;
            for(int i=0;i<targets.Count;i++){
                focus=focus==-1?(delta==1?0:targets.Count-1):(focus+delta+targets.Count)%targets.Count;
                if(targets[focus].Click!=null||targets[focus].Wheel!=null)break;
            }
            notice="";pointer=new Point(-1,-1);Invalidate();return true;
        }
        if(focus>=0&&focus<targets.Count){
            var action=targets[focus];
            if(k==Keys.Enter&&action.Click!=null){focus=-1;Safe(action.Click);return true;}
            if((k==Keys.Left||k==Keys.Right)&&action.Wheel!=null){
                Safe(delegate{action.Wheel(k==Keys.Left?-1:1);});return true;
            }
        }
        if(k==Keys.Escape){focus=-1;StopAudio();Invalidate();return true;}
        if(k==(Keys.Control|Keys.S)){Safe(delegate{if(currentView==1)ExportArchive();else SaveBank();});return true;}
        if(k==(Keys.Control|Keys.O)){Safe(delegate{if(currentView==1)ChooseArchive();else OpenBank();});return true;}
        int d=k==Keys.Up||k==Keys.Left?-1:1;
        if(currentView==0){
            if(k==Keys.Space){Safe(delegate{if(clock.IsRunning)StopAudio();else PlayAudio();});return true;}
            if(k==Keys.A||k==Keys.B){Safe(delegate{Compare(k==Keys.A);});return true;}
            if(k==Keys.Left||k==Keys.Right){Safe(delegate{PickVoice(variants.SelectedIndex+d);});return true;}
            if(k==Keys.Up||k==Keys.Down){Safe(delegate{PickBank((destination+d+10)%10,0);});return true;}
            if(k==Keys.Enter&&Tweaked){Safe(ApplyEdit);return true;}
            if(k==(Keys.Control|Keys.Z)||k==(Keys.Control|Keys.Y)){Safe(delegate{History(k==(Keys.Control|Keys.Y));});return true;}
        }else if(k==Keys.Down||k==Keys.Up){
            if(currentView==1)songs.SelectedIndex=Clamp(songs.SelectedIndex+d,0,16);
            else slot.Value=Clamp((int)slot.Value+d,1,20);
            Invalidate();return true;
        }
        return base.ProcessCmdKey(ref m,k);
    }
    protected override void OnFormClosing(FormClosingEventArgs e){
        if(renderBusy){Note("Wait for WAV export to finish before closing.");e.Cancel=true;}
        else try{e.Cancel=!CloseBank()||!CloseArchive();}catch(Exception ex){e.Cancel=true;MessageBox.Show(ex.Message,Text);}
        base.OnFormClosing(e);
    }
    protected override void Dispose(bool disposing){
        if(disposing){
            ticker.Dispose();player.Dispose();if(badge!=null)badge.Dispose();
            foreach(var font in type.Values)font.Dispose();
            slot.Dispose();variants.Dispose();sounds.Dispose();songs.Dispose();
        }
        base.Dispose(disposing);
    }
    Kit(string sandbox){
        Text="Pocket DAW Studio   •   1.1 RC2";AutoScaleMode=AutoScaleMode.None;
        DoubleBuffered=true;ResizeRedraw=true;BackColor=C(Ink);KeyPreview=true;
        StartPosition=FormStartPosition.CenterScreen;
        Icon=Icon.ExtractAssociatedIcon(Application.ExecutablePath);badge=StudioBadge();
        var area=Screen.PrimaryScreen.WorkingArea;
        double scale=sandbox!=null?1:Math.Min(1.0,Math.Min((area.Width-32)/(double)DeskW,(area.Height-58)/(double)DeskH));
        ClientSize=new Size((int)(DeskW*scale),(int)(DeskH*scale));
        MinimumSize=new Size(Math.Min(956,Width),Math.Min(620,Height));
        MidiButton(slot);FlButtons(slot);LSDJButton(slot);RenderButton(slot);
        Register("midiOut",delegate{MidiOut((int)slot.Value);});
        AllowDrop=true;
        DragEnter+=delegate(object o,DragEventArgs e){if(e.Data.GetDataPresent(DataFormats.FileDrop))e.Effect=DragDropEffects.Copy;};
        DragDrop+=delegate(object o,DragEventArgs e){Safe(delegate{LoadDrop((string[])e.Data.GetData(DataFormats.FileDrop));});};
        ticker.Tick+=delegate{
            if(DateTime.UtcNow>=noticeUntil)notice="";
            if(clock.IsRunning&&!looping&&clock.Elapsed.TotalMilliseconds>=lengthMs)clock.Reset();
            if(!clock.IsRunning&&notice=="")ticker.Stop();
            Invalidate();
        };
        if(sandbox!=null)library=sandbox;
        else try{
            if(File.Exists(ConfigPath())){
                string saved=File.ReadAllText(ConfigPath());
                if(Directory.Exists(saved))library=saved;
            }
        }catch(IOException){Note("Library settings unavailable. Using Documents.");}
        catch(UnauthorizedAccessException){Note("Cannot read library settings. Using Documents.");}
        OpenArchive(null);
        using(var stream=typeof(Kit).Assembly.GetManifestResourceStream("factory.gb")){
            if(stream==null)throw new FileNotFoundException("Missing factory bank.");
            using(var br=new BinaryReader(stream))SetRom(br.ReadBytes((int)stream.Length),"Pocket-DAW-1.1 RC2.gb");
        }
    }
    [STAThread] static void Main(string[] args){
        System.Threading.Thread.CurrentThread.CurrentCulture=System.Globalization.CultureInfo.GetCultureInfo("en-US");
        System.Threading.Thread.CurrentThread.CurrentUICulture=System.Globalization.CultureInfo.GetCultureInfo("en-US");
        Application.EnableVisualStyles();Application.SetCompatibleTextRenderingDefault(false);
        try{
            using(var studio=new Kit(null)){
                if(args.Length>0)studio.Safe(delegate{studio.LoadDrop(args);});
                Application.Run(studio);
            }
        }catch(Exception ex){MessageBox.Show(ex.Message,"Pocket DAW Studio",MessageBoxButtons.OK,MessageBoxIcon.Error);}
    }
}
