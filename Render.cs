using System;
using System.IO;
using System.Diagnostics;
using System.ComponentModel;
using System.Windows.Forms;

partial class Kit {
    static void Render(byte[] bank,byte[] p,string folder) {
        if(!Extended(bank)||(bank.Length!=524288&&bank.Length!=1048576))throw new Exception("Open the 512 KiB or 1 MiB ROM for this version of Pocket DAW.");
        if(Directory.Exists(folder)||File.Exists(folder))throw new Exception("Choose a new folder name for the WAV files.");
        string node=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFiles),"nodejs","node.exe");
        if(!File.Exists(node))throw new Exception("WAV export requires Node.js. Install it in the default Program Files folder.");
        var sav=new byte[131072];TransferSong(sav,0,p);
        string temp=Path.Combine(Path.GetTempPath(),"PocketRender-"+Guid.NewGuid().ToString("N"));
        string output=Path.Combine(temp,"Audio");
        Directory.CreateDirectory(output);
        try{
            foreach(string resource in new[]{"render.cjs","pocket-daw.noi","binjgb.js","binjgb.wasm","binjgb-LICENSE.txt"}){
                using(var data=typeof(Kit).Assembly.GetManifestResourceStream(resource)){
                    if(data==null)throw new InvalidDataException("This build of Studio is missing "+resource+".");
                    using(var file=File.Open(Path.Combine(temp,resource),FileMode.CreateNew))data.CopyTo(file);
                }
            }
            File.WriteAllBytes(Path.Combine(temp,"rom.gb"),bank);
            File.WriteAllBytes(Path.Combine(temp,"slot.sav"),sav);
            var info=new ProcessStartInfo(node,"render.cjs rom.gb slot.sav Audio"){
                WorkingDirectory=temp,UseShellExecute=false,CreateNoWindow=true,RedirectStandardError=true
            };
            info.EnvironmentVariables.Remove("NODE_OPTIONS");
            using(var task=Process.Start(info)){
                var errors=task.StandardError.ReadToEndAsync();
                if(!task.WaitForExit(600000)){task.Kill();task.WaitForExit();throw new Exception("WAV export timed out after 10 minutes.");}
                if(task.ExitCode!=0)throw new Exception("WAV export failed. Check the ROM and song. "+errors.Result);
            }
            if(Directory.GetFiles(output,"*.wav").Length!=5)throw new Exception("Incomplete export. Expected one mix and four stems.");
            Directory.CreateDirectory(folder);
            foreach(string file in Directory.GetFiles(output,"*.wav"))File.Copy(file,Path.Combine(folder,Path.GetFileName(file)),false);
        }finally{
            if(Directory.Exists(output)){
                foreach(string file in Directory.GetFiles(output))File.Delete(file);
                Directory.Delete(output);
            }
            foreach(string file in Directory.GetFiles(temp))File.Delete(file);
            Directory.Delete(temp);
        }
    }
    void RenderButton(NumericUpDown slot){
        Register("render",delegate{
            if(renderBusy)return;
            if(rom==null)throw new Exception("Open a Pocket DAW ROM in Samples first.");
            using(var f=new OpenFileDialog{Title="Choose a project or save file (slot "+slot.Value+")",Filter="Pocket DAW|*.sav;*.pdaw"})
            using(var dest=new SaveFileDialog{Title="Name a new folder for the mix and stems",FileName="Pocket Stems",AddExtension=false}){
                if(f.ShowDialog(this)!=DialogResult.OK)return;
                bool save=Path.GetExtension(f.FileName).Equals(".sav",StringComparison.OrdinalIgnoreCase);
                byte[] p=ReadPocketFile(f.FileName,save);
                if(save)p=TransferSong(p,(int)slot.Value-1,null);
                if(dest.ShowDialog(this)!=DialogResult.OK)return;
                string folder=dest.FileName;var bank=(byte[])rom.Clone();
                var worker=new BackgroundWorker();
                worker.DoWork+=delegate{Render(bank,p,folder);};
                worker.RunWorkerCompleted+=delegate(object unused,RunWorkerCompletedEventArgs result){
                    renderBusy=false;
                    worker.Dispose();
                    if(!IsDisposed){
                        Invalidate();
                        MessageBox.Show(this,result.Error==null?"Mix and four stems saved in "+folder:result.Error.Message,
                            "Pocket DAW",MessageBoxButtons.OK,result.Error==null?MessageBoxIcon.Information:MessageBoxIcon.Error);
                    }
                };
                renderBusy=true;
                Invalidate();
                try{worker.RunWorkerAsync();}
                catch{renderBusy=false;worker.Dispose();Invalidate();throw;}
            }
        });
    }
}
