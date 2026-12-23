using System;
using System.IO;
using System.Linq;
using System.Text;

// Compile with the Studio sources and /main:VerifySaveIntegrity.
partial class Kit {
    static void RequireSave(bool ok,string test){
        if(!ok)throw new Exception("Save integrity: "+test);
    }
    static void RejectSave(Action action,string test){
        try{action();}catch(InvalidDataException){return;}
        throw new Exception("Unexpectedly accepted: "+test);
    }
    static byte[] SaveFixture(){
        var p=new byte[FullProject+LockSize];
        Array.Copy(Encoding.ASCII.GetBytes("PDA"),p,3);
        p[3]=9;p[6]=119;p[7]=4;
        p[8]=96;p[519]=96;p[520]=255; // packed drum bits + note length
        p[1032]=15;p[1033]=3;p[1034]=7;p[1035]=9;p[1043]=30;
        p[1055]=7;p[1056]=12;p[1061]=12;p[1062]=7;
        p[1064]=16;p[1065]=240;p[1083]=0x7f;p[1114]=0xf7;
        p[Core+Side+2217]=128+6;p[Core+Side+2218]=11;p[Tail-1]=15;
        p[Tail]=(byte)'D';p[Tail+1]=(byte)'S';p[Tail+4]=65;p[Tail+85]=1;
        Array.Copy(Encoding.ASCII.GetBytes("SML1"),0,p,FullProject,4);
        p[FullProject+8]=0xd1;
        int h=HashPart(p,FullProject+8,64);
        p[FullProject+6]=(byte)h;p[FullProject+7]=(byte)(h>>8);
        RefreshSong(p);
        return p;
    }
    static void TestSaveBounds(byte[] p){
        var sav=new byte[ArchiveSize];
        SwapTracks(sav,0,1);
        RequireSave(KnownArchive(sav)&&sav.All(v=>v==0),"moved empty slots changed blank RAM");
        sav[15*8192]=81;
        TransferSong(sav,0,p);
        SwapTracks(sav,0,1);
        RequireSave(sav[15*8192+1]==1,"active slot");
        SwapTracks(sav,0,1);
        var before=(byte[])sav.Clone();
        var copyMask=(byte[])before.Clone();
        int initial=FactoryMask(copyMask);
        for(int i=0;i<5;i++){
            FlipFactory(copyMask,i);
            RequireSave(FactoryMask(copyMask)==(initial^((2<<i)-1)),"template mask");
        }
        for(int i=0;i<5;i++)FlipFactory(copyMask,i);
        RequireSave(FactoryMask(copyMask)==initial,"restore templates");
        Array.Copy(before,15*8192+688,copyMask,15*8192+688,3);
        RequireSave(copyMask.SequenceEqual(before),"template changed other bytes");
        foreach(int slot in new[]{17,18,19}){
            SwapTracks(sav,0,slot);
            RequireSave(sav[15*8192+1]==slot&&HasRecord(sav,slot)&&!HasRecord(sav,0),"shared slot move");
            RequireSave(TransferSong(sav,slot,null).SequenceEqual(TransferSong(before,0,null)),"shared song data");
            SwapTracks(sav,slot,0);
            RequireSave(sav.SequenceEqual(before),"shared move round trip");
        }
        foreach(var pair in new[]{
            new[]{8,97},new[]{519,97},new[]{1032,16},new[]{1033,4},new[]{1034,8},new[]{1035,10},
            new[]{1043,31},new[]{1055,8},new[]{1056,13},new[]{1061,13},new[]{1062,8},
            new[]{1064,0},new[]{1065,241},new[]{1083,0x8f},new[]{1114,0xfe},new[]{1126,32},
            new[]{Core+Side+2217,135},new[]{Core+Side+2218,12}
        }){
            var bad=(byte[])p.Clone();
            bad[pair[0]]=(byte)pair[1];RefreshSong(bad);
            RejectSave(()=>TransferSong(sav,0,bad),"recomputed checksum at "+pair[0]);
            RequireSave(sav.SequenceEqual(before),"failed import changed destination");
        }
        TransferSong(sav,1,p);
        sav[Offsets(1)[0]]=0; // interrupted commit
        before=(byte[])sav.Clone();
        RequireSave(HasRecord(sav,1),"partial header marked free");
        RejectSave(()=>SwapTracks(sav,0,1),"swap across partial slot");
        RequireSave(sav.SequenceEqual(before),"failed swap changed archive");
        var shortSave=before.Take(ArchiveSize-1).ToArray();
        RejectSave(()=>ClearSlot(shortSave,0),"delete in truncated archive");
        RequireSave(shortSave.SequenceEqual(before.Take(shortSave.Length)),"failed delete changed archive");
    }
    static void TestTrailers(byte[] p){
        foreach(char tag in "RS"){
            var song=(byte[])p.Clone();
            song[Tail+1]=(byte)tag;RefreshSong(song);
            var sav=new byte[ArchiveSize];
            TransferSong(sav,19,song);
            RequireSave(TransferSong(sav,19,null).SequenceEqual(song),"D"+tag+" round trip");
            sav[Offsets(19)[2]+Mix+4]^=1;
            var before=(byte[])sav.Clone();
            var fallback=TransferSong(sav,19,null);
            RequireSave(fallback.SequenceEqual(song.Take(Tail).Concat(song.Skip(FullProject))),"base song + locks");
            RequireSave(before.SequenceEqual(sav),"extract changed stale trailer");
            song[Tail+4]^=1;
            RejectSave(()=>TransferSong(sav,19,song),"bad .pdaw trailer");
            RequireSave(before.SequenceEqual(sav),"invalid trailer changed destination");
            sav[Offsets(19)[0]+8]^=1;
            RejectSave(()=>TransferSong(sav,19,null),"bad base checksum");
        }
    }
    static void TestFlTitles(byte[] p){
        var blank=BlankFlProject(p);CheckSong(blank);
        RequireSave(blank[1126]==0&&blank.Length==FullProject,"FL blank title or stale locks");
        var old=(byte[])blank.Clone();old[1126]=32;RefreshSong(old);
        var before=(byte[])old.Clone();
        var sav=new byte[ArchiveSize];TransferSong(sav,0,old);
        RequireSave(old.SequenceEqual(before)&&TransferSong(sav,0,null).SequenceEqual(blank),"old FL title repair");
        Array.Copy(old,0,sav,0,Core);
        var archiveBefore=(byte[])sav.Clone();
        RequireSave(TransferSong(sav,0,null).SequenceEqual(blank)&&archiveBefore.SequenceEqual(sav),"old FL archive extraction");
        old[8]^=1;
        RejectSave(()=>ImportProject(old),"old FL title with bad checksum");
        var locked=(byte[])p.Clone();
        Array.Copy(before,1115,locked,1115,12);RefreshSong(locked);
        var repaired=ImportProject(locked);CheckSong(repaired);
        RequireSave(repaired[1126]==0&&repaired[FullProject+8]==0xd1,"FL lock binding");
    }
    static void TestCopyFiles(byte[] p){
        string dir=Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"save-test-"+Guid.NewGuid().ToString("N"));
        Directory.CreateDirectory(dir);
        string archive=Path.Combine(dir,"copy.sav"),project=Path.Combine(dir,"song.pdaw");
        try{
            var sav=new byte[ArchiveSize];TransferSong(sav,19,p);
            WriteCopy(archive,sav);
            RequireSave(ReadPocketFile(archive,true).SequenceEqual(sav),"template-only archive");
            WriteCopy(project,p);
            RequireSave(ReadPocketFile(project,false).SequenceEqual(p),"project bytes");
            bool blocked=false;
            try{WriteCopy(archive,new byte[ArchiveSize]);}catch(IOException){blocked=true;}
            RequireSave(blocked&&File.ReadAllBytes(archive).SequenceEqual(sav),"existing copy overwritten");
            RequireSave(Directory.GetFiles(dir).Length==2,"staging file left behind");
            foreach(var bytes in new[]{p.Take(Tail).ToArray(),p.Take(FullProject).ToArray(),p.Take(Tail).Concat(p.Skip(FullProject)).ToArray()}){
                File.WriteAllBytes(project,bytes);
                RequireSave(ReadPocketFile(project,false).SequenceEqual(bytes),"project size "+bytes.Length);
            }
            File.WriteAllBytes(project,p.Take(p.Length-1).ToArray());
            RejectSave(()=>ReadPocketFile(project,false),"truncated .pdaw");
            RejectSave(()=>ReadPocketFile(archive,false),"oversized .pdaw");
            RejectSave(()=>ReadPocketFile(project,true),"truncated .sav");
            File.WriteAllBytes(archive,Enumerable.Repeat((byte)42,ArchiveSize).ToArray());
            RejectSave(()=>ReadPocketFile(archive,true),"foreign .sav");
            RequireSave(KnownArchive(new byte[ArchiveSize])&&KnownArchive(Enumerable.Repeat((byte)255,ArchiveSize).ToArray()),"blank RAM");
        }finally{
            File.Delete(project);File.Delete(archive);Directory.Delete(dir);
        }
    }
    public static void CheckSaveIntegrity(){
        var p=SaveFixture();
        var extended=new byte[p.Length+ProdSize];
        Array.Copy(p,extended,p.Length);int o=p.Length;
        extended[o]=0xb6;extended[o+2]=p[4];extended[o+3]=p[5];
        extended[o+4]=53;extended[o+30]=1;extended[o+31]=1;
        int h=83;
        for(int i=4;i<32;i++)h=(((h<<1)|(h>>7))^extended[o+i])&255;
        extended[o+1]=(byte)h;
        var store=new byte[ArchiveSize];
        for(int i=0;i<20;i++)TransferSong(store,i,extended);
        for(int i=0;i<20;i++)RequireSave(TransferSong(store,i,null).SequenceEqual(extended),"production slot "+i);
        extended[o+5]^=1;RejectSave(()=>TransferSong(store,0,extended),"production checksum");
        TestSaveBounds(p);TestTrailers(p);TestFlTitles(p);TestCopyFiles(p);
        Console.WriteLine("PASS Studio copy safety, v9 bounds, partial slots, DR/DS fallback, FL titles and SML1");
    }
}
class VerifySaveIntegrity {public static void Main(){Kit.CheckSaveIntegrity();}}
