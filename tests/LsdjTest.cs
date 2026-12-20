using System;
using System.IO;
using System.Linq;
partial class Kit {
 public static void CheckL(string folder){
 string report;
 var song=File.ReadAllBytes(Path.Combine(folder,"lsdsng/happy_birthday.lsdsng"));
 var sav=File.ReadAllBytes(Path.Combine(folder,"sav/happy_birthday.sav"));
 var p=LConvert(song,-2,0,out report);Console.WriteLine(report);
 if(!LConvert(sav,0,0,out report).SequenceEqual(p))throw new Exception("SAV differs");
 var converted=ToLsdj(p,song);
 var rt=LConvert(converted,-2,0,out report);
 if(rt[1065]!=88||!rt.Skip(8).Take(512).SequenceEqual(p.Skip(8).Take(512)))throw new Exception("Roundtrip");
 File.WriteAllBytes("build/back.lsdsng",converted);
 Console.WriteLine("PASS reverse LSDj notes");
 byte[] result=new byte[131072];TransferSong(result,0,p);File.WriteAllBytes("build/lsdj.sav",result);
 foreach(string f in Directory.GetFiles(Path.Combine(folder,"sav"),"*.sav")){
 var data=File.ReadAllBytes(f);int cnt=0;
 foreach(int n in LEntries(data).Keys){LRead(data,n);cnt++;}
 Console.WriteLine(Path.GetFileName(f)+" "+cnt);
 }
 }
}
class VerifyL {static void Main(string[] args){Kit.CheckL(args[0]);}}
