using System;
using System.Linq;

partial class Kit {
    static void RequireLocks(bool ok,string what){
        if(!ok)throw new Exception("Sample Lock: "+what);
    }
    static byte[] LockFixture(bool extended,int value){
        int size=extended?FullProject:Tail;
        var p=new byte[size+(value==0?0:72)];
        p[0]=80;p[1]=68;p[2]=65;p[3]=9;p[6]=119;p[7]=4;
        p[1064]=1;p[1065]=140;p[1043]=3;p[Core+Side+2178]=64+15;
        p[40]=25;p[41]=27;
        if(extended){p[Tail]=68;p[Tail+1]=83;p[Tail+4]=75;p[Tail+85]=1;}
        if(value!=0){
            p[size]=83;p[size+1]=77;p[size+2]=76;p[size+3]=49;
            p[size+8]=(byte)(value|0xd0);
            p[size+71]=(byte)(value<<4);
            int h=HashPart(p,size+8,64);
            p[size+6]=(byte)h;p[size+7]=(byte)(h>>8);
        }
        RefreshSong(p);
        return p;
    }
    public static void CheckLocks(){
        var sav=new byte[131072];
        for(int n=0;n<20;n++){
            var orig=LockFixture(n%2==0,n%3);
            int k=orig.Length;
            var p=orig.Concat(new byte[PulseSize]).ToArray();
            Array.Copy(System.Text.Encoding.ASCII.GetBytes("PUL1"),0,p,k,4);
            p[k+8]=(byte)(n%16);p[k+167]=128;
            int sum=HashPart(p,k+8,160);p[k+6]=(byte)sum;p[k+7]=(byte)(sum>>8);
            RefreshSong(p);TransferSong(sav,n,p);
            RequireLocks(p.SequenceEqual(TransferSong(sav,n,null)),"pulse round trip "+n);
        }
        var first=TransferSong(sav,0,null);
        SwapTracks(sav,0,16);RequireLocks(first.SequenceEqual(TransferSong(sav,16,null)),"pulse swap");
        sav[PulseOffset(16)+10]^=1;
        RequireLocks(TransferSong(sav,16,null).Length==FullProject,"pulse fallback");
        Array.Clear(sav,0,sav.Length);
        var ranks=Enumerable.Range(0,384).Select(i=>(byte)(i*13+17)).ToArray();
        Buffer.BlockCopy(ranks,0,sav,0x5e80,ranks.Length);
        for(int i=0;i<20;i++)TransferSong(sav,i,LockFixture(i%2==0,i%13+1));
        for(int i=0;i<20;i++){
            int size=i%2==0?FullProject:Tail;
            var p=LockFixture(i%2==0,i%13+1);
            RequireLocks(p.SequenceEqual(TransferSong(sav,i,null)),"slot "+i);
            RequireLocks(p.Skip(size).SequenceEqual(sav.Skip(0x5504+72*i).Take(72)),"SRAM offset "+i);
        }
        byte[] one=TransferSong(sav,0,null),two=TransferSong(sav,1,null);
        SwapTracks(sav,0,1);
        RequireLocks(TransferSong(sav,0,null).SequenceEqual(two)&&TransferSong(sav,1,null).SequenceEqual(one),"move");
        TransferSong(sav,19,one);
        RequireLocks(TransferSong(sav,19,null).SequenceEqual(one),"template");
        ClearSlot(sav,19);
        RequireLocks(!sav.Skip(0x5504+19*72).Take(72).Any(v=>v!=0),"delete");
        var legacy=LockFixture(false,0);
        TransferSong(sav,0,legacy);
        RequireLocks(TransferSong(sav,0,null).SequenceEqual(legacy)&&!sav.Skip(0x5504).Take(72).Any(v=>v!=0),"legacy overwrite");
        var before=(byte[])sav.Clone();
        foreach(int i in new[]{0,4,6,8,71}){
            var corrupt=(byte[])one.Clone();corrupt[FullProject+i]^=1;
            bool rejected=false;
            try{TransferSong(sav,0,corrupt);}catch(Exception){rejected=true;}
            RequireLocks(rejected&&sav.SequenceEqual(before),"corrupt .pdaw "+i);
        }
        foreach(int v in new[]{14,15}){
            bool rejected=false;
            try{TransferSong(sav,0,LockFixture(true,v));}catch(Exception){rejected=true;}
            RequireLocks(rejected&&sav.SequenceEqual(before),"invalid instrument");
        }
        // A v9 save rewritten by an older ROM may retain stale optional data.
        sav[LockOffset(1)+4]^=1;
        RequireLocks(TransferSong(sav,1,null).SequenceEqual(CopyWithoutLocks(one)),"stale extension");
        one[1065]++;RefreshSong(one);CheckSong(one);
        RequireLocks(one[FullProject+4]==one[4]&&one[FullProject+5]==one[5],"tempo refresh");
        int skipped;
        var replaced=ImportMidi(one,Midi(one),out skipped);
        RequireLocks(replaced.Length==FullProject&&replaced[40]==25,"MIDI replacement");
        RequireLocks(ranks.SequenceEqual(sav.Skip(0x5e80).Take(384)),"Pocket Worm rankings");
        Console.WriteLine("PASS 20 v9 slots, SML1 transfer, move, templates, validation and MIDI");
    }
}
class VerifySampleLocks { public static void Main(){Kit.CheckLocks();} }
