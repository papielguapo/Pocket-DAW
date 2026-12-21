using System;
using System.IO;
using System.Linq;
partial class Kit {
    public static void CheckFl(string[] args){
        if(args.Length>0&&args[0]=="template"){
            var seed=TransferSong(File.ReadAllBytes("build/fixture.sav"),0,null);
            seed[1043]=10;seed[1065]=140;seed[1066]=0;
            for(int c=0;c<4;c++)seed[1032+c*4]=12;
            int sum=SongHash(seed);seed[4]=(byte)sum;seed[5]=(byte)(sum>>8);
            FlBundle(args[1],Basic(),seed,ReadRom("build/pocket-daw.gb"),true);return;
        }
        if(args.Length>0){
            string file=args[0];
            var song=ReadFl(file,File.ReadAllBytes(Path.Combine(Path.GetDirectoryName(file),"Base.pdaw")));
            if(FlNotes(song).Count!=8||song[8]!=37||song[1065]!=140)throw new Exception("FL Studio round trip");
            Console.WriteLine("PASS FL Studio 2026 save, notes, tempo and rolls");return;
        }
        var bank=ReadRom("build/pocket-daw.gb");
        var save=File.ReadAllBytes("build/fixture.sav");
        string root=Path.GetFullPath("build/FL-"+Guid.NewGuid().ToString("N").Substring(0,8));
        string basic=Basic();
        for(int i=0;i<17;i++){
            var p=TransferSong(save,i,null);
            string dir=Path.Combine(root,i.ToString());
            FlBundle(dir,basic,p,bank,false);
            var file=Path.Combine(dir,"Pocket DAW.flp");
            int bars=0;
            for(int b=0;b<p[1064];b++)bars+=1+(p[2483+b]>>6);
            var rows=File.ReadAllLines(Path.Combine(dir,"Playlist.csv"));
            if(rows.Length!=bars+1||rows.Any(line=>line.Split(';').Length!=8))throw new Exception("Playlist map");
            if(!ReadFl(file,p).SequenceEqual(p))throw new Exception("round trip");
            if(i==0){
                Console.WriteLine(root);
                var notes=new System.Collections.Generic.List<int[]>();
                for(int c=0;c<4;c++)notes.Add(new[]{c*96,c,60+c,48,100});
                notes.Add(new[]{0,8,48,24,100});
                for(int j=0;j<3;j++)notes.Add(new[]{96+8*j,10,48,8,100});
                string edit=Path.Combine(dir,"Test.flp");
                WriteFl(edit,basic,p,notes);
                var changed=ReadFl(edit,p);
                if(FlNotes(changed).Count!=8||changed[8]!=37)throw new Exception("edit");
                File.WriteAllBytes(Path.Combine(dir,"Edited.pdaw"),changed);
                string blank=Path.Combine(root,"Template");
                FlBundle(blank,basic,p,bank,true);
                var empty=File.ReadAllBytes(Path.Combine(blank,"Base.pdaw"));
                if(FlNotes(empty).Count!=0)throw new Exception("Template not empty");
                if(FlNotes(ReadFl(edit,empty)).Count!=8)throw new Exception("Template edit failed");
                notes.Add(new[]{0,0,66,24,100});
                string chord=Path.Combine(dir,"Chord.flp");
                WriteFl(chord,basic,p,notes);
                bool rejected=false;
                try{ReadFl(chord,p);}catch(Exception){rejected=true;}
                if(!rejected)throw new Exception("Chord should be rejected");
                var longSong=new System.Collections.Generic.List<int[]>();
                for(int bar=0;bar<16;bar++){
                    longSong.Add(new[]{bar*384,0,50+bar%8,24,100});
                    if(bar%3!=0)longSong.Add(new[]{bar*384+24,1,71+bar/8,24,80});
                }
                string longFile=Path.Combine(dir,"Long.flp");
                WriteFl(longFile,basic,p,longSong);
                var result=ReadFl(longFile,empty);
                if(result[1064]!=16||!NoteData(FlNotes(result)).SequenceEqual(NoteData(longSong)))throw new Exception("16 bar round trip");
                longSong.Add(new[]{15*384+48,0,71,24,100});
                WriteFl(longFile+".overflow",basic,p,longSong);
                rejected=false;
                try{ReadFl(longFile+".overflow",empty);}catch(Exception){rejected=true;}
                if(!rejected)throw new Exception("Ninth pattern should be rejected");
            }
        }
        Console.WriteLine("PASS 17 slots, triplet, template, 16 bars, chord and overflow guards");
    }
}
class VerifyFl {public static void Main(string[] args){Kit.CheckFl(args);}}
