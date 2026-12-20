using System;
using System.IO;
using System.Linq;
partial class Kit {
 static void Verify(string file){
 var s=File.ReadAllBytes(file);
 for(int i=0;i<17;i++){
 var p=TransferSong(s,i,null);
 if(p[1065]!=140+i)throw new Exception("Tempo");
 var copy=(byte[])s.Clone();
 int dest=(i+1)%17;
 TransferSong(copy,dest,p);
 if(!TransferSong(copy,dest,null).SequenceEqual(p))throw new Exception("Roundtrip");
 if(!TransferSong(copy,i,null).SequenceEqual(p))throw new Exception("Source");
 var midi=Midi(p);
 int dropped;
 var result=ImportMidi(p,midi,out dropped);
 if(result[8]!=p[8]||result[1065]!=p[1065])throw new Exception("MIDI pitch/tempo");
 if(i==0){File.WriteAllBytes("build/demo.mid",midi);TransferSong(copy,0,result);File.WriteAllBytes("build/import.sav",copy);}
 p[300]^=1;bool rejected=false;
 try{CheckSong(p);}catch(Exception){rejected=true;}
 if(!rejected)throw new Exception("Bad checksum");
 }
 Console.WriteLine("PASS 17 slots, transfer, MIDI export, corruption");
 }
 public static void RunTest(){Verify("build/fixture.sav");}
}
class VerifyProjects {public static void Main(){Kit.RunTest();}}
