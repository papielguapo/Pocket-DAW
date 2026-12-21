using System;
using System.IO;
using System.Linq;
partial class Kit {
    public static void CheckRender(string dir){
        var bank=ReadRom("build/pocket-daw.gb");
        var save=File.ReadAllBytes("build/fixture.sav");
        var p=TransferSong(save,0,null);
        Render(bank,p,dir);
        var stems=new[]{"Mix","PU1","PU2","WAV","NOI"}.Select(n=>File.ReadAllBytes(Path.Combine(dir,n+".wav"))).ToArray();
        int len=stems[0].Length;
        if(stems.Any(x=>x.Length!=len||BitConverter.ToInt32(x,24)!=44100||BitConverter.ToInt32(x,40)!=len-44))throw new Exception("WAV header");
        double[] power=new double[5];double err=0;
        for(int i=44;i<len;i+=2){
            int d=0;
            for(int j=0;j<5;j++){
                int v=BitConverter.ToInt16(stems[j],i);
                power[j]+=(double)v*v;d+=j==0?v:-v;
            }
            err+=(double)d*d;
        }
        if(power.Min()==0||err>power[0]*0.001)throw new Exception("Silent or misaligned stems");
        Console.WriteLine("PASS 44.1 kHz stereo samples: "+(len-44)/4+" relative RMS error "+Math.Sqrt(err/power[0]));
    }
}
class VerifyRender {public static void Main(string[] args){Kit.CheckRender(args[0]);}}
