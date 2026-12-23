using System;
using System.IO;
using System.Linq;
partial class Kit {
    public static void Check41(){
        var s=ReadPocketFile("build/migrate38.sav",true);
        var d=new byte[ArchiveSize];
        System.Text.Encoding.ASCII.GetBytes("PD38V101").CopyTo(d,2816);
        for(int i=0;i<20;i++)if(HasRecord(s,i))Put41(d,i,Extract41(s,i));
        SwapTracks(d,0,19);SwapTracks(d,19,0);
        for(int i=0;i<20;i++)if(HasRecord(s,i))Require41(Extract41(s,i).SequenceEqual(Extract41(d,i)));
        var before=(byte[])d.Clone();var bad=Extract41(s,0);bad[10]^=1;
        try{Put41(d,0,bad);throw new Exception("Damaged input accepted");}catch(InvalidDataException){}
        Require41(d.SequenceEqual(before));
        File.WriteAllBytes("build/repacked41.sav",d);
        for(int i=0;i<20;i++)Put41(d,i,Extract41(s,0));
        Validate41(d,-1);
        Console.WriteLine("PASS 20-slot pool, transfer, swap and corruption protection");
    }
}
class VerifyPacked41 { public static void Main(){ Kit.Check41(); } }
