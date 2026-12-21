using System;
using System.IO;
using System.Diagnostics;
using System.ComponentModel;
using System.Windows.Forms;

partial class Kit {
    static void Render(byte[] bank,byte[] p,string folder) {
        if(!Extended(bank)||bank.Length!=524288)throw new Exception("Abre la ROM de 512 KiB de esta version.");
        if(Directory.Exists(folder)||File.Exists(folder))throw new Exception("Usa una carpeta nueva.");
        string node=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFiles),"nodejs","node.exe");
        if(!File.Exists(node))throw new Exception("La exportacion WAV necesita Node.js instalado en Archivos de programa.");
        var sav=new byte[131072];TransferSong(sav,0,p);
        string temp=Path.Combine(Path.GetTempPath(),"PocketRender-"+Guid.NewGuid().ToString("N"));
        string output=Path.Combine(temp,"Audio");
        Directory.CreateDirectory(output);
        try{
            foreach(string resource in new[]{"render.cjs","pocket-daw.noi","binjgb.js","binjgb.wasm","binjgb-LICENSE.txt"}){
                using(var data=typeof(Kit).Assembly.GetManifestResourceStream(resource))
                using(var file=File.Open(Path.Combine(temp,resource),FileMode.CreateNew))data.CopyTo(file);
            }
            File.WriteAllBytes(Path.Combine(temp,"rom.gb"),bank);
            File.WriteAllBytes(Path.Combine(temp,"slot.sav"),sav);
            var info=new ProcessStartInfo(node,"render.cjs rom.gb slot.sav Audio"){
                WorkingDirectory=temp,UseShellExecute=false,CreateNoWindow=true,RedirectStandardError=true
            };
            info.EnvironmentVariables.Remove("NODE_OPTIONS");
            using(var task=Process.Start(info)){
                var errors=task.StandardError.ReadToEndAsync();
                if(!task.WaitForExit(600000)){task.Kill();task.WaitForExit();throw new Exception("Tiempo agotado");}
                if(task.ExitCode!=0)throw new Exception("Error de audio. Verifica la ROM y la cancion. "+errors.Result);
            }
            if(Directory.GetFiles(output,"*.wav").Length!=5)throw new Exception("Audio incompleto.");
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
        Button b=null;
        b=B("WAV  /  Mix + 4 pistas",722,100,334,delegate{
            if(rom==null)throw new Exception("Abre primero la ROM en Samples.");
            using(var f=new OpenFileDialog{Filter="Pocket DAW|*.sav;*.pdaw"})
            using(var dest=new SaveFileDialog{Title="Nombre de carpeta nueva",FileName="Pocket Stems",AddExtension=false}){
                if(f.ShowDialog()!=DialogResult.OK||dest.ShowDialog()!=DialogResult.OK)return;
                byte[] p=File.ReadAllBytes(f.FileName);
                if(p.Length==131072)p=TransferSong(p,(int)slot.Value-1,null);
                CheckSong(p);
                string folder=dest.FileName;var bank=(byte[])rom.Clone();
                var worker=new BackgroundWorker();
                b.Enabled=false;b.Text="Renderizando WAV...";
                worker.DoWork+=delegate{Render(bank,p,folder);};
                worker.RunWorkerCompleted+=delegate(object unused,RunWorkerCompletedEventArgs result){
                    if(!IsDisposed){
                        b.Enabled=true;b.Text="WAV  /  Mix + 4 pistas";
                        MessageBox.Show(result.Error==null?"WAV exportados en "+folder:result.Error.Message,"Pocket DAW");
                    }
                    worker.Dispose();
                };
                worker.RunWorkerAsync();
            }
        });
    }
}
