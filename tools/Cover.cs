using System;
using System.Drawing;
using System.IO;
using System.Collections.Generic;
// Convert the approved artwork into 2-bit 8x8 tiles and CGB palette assignments.
class Cover {
 static int[][] colors={
  new[]{0x101828,0x972d08,0xff7000,0xffefbf},
  new[]{0x101828,0x9b2e08,0xff7000,0xffce26},
  new[]{0x101828,0x305181,0x31e9f4,0xb4f733},
  new[]{0x101828,0x305181,0xff7000,0x31e9f4},
  new[]{0x101828,0x9b2e08,0xff7000,0xb4f733},
  new[]{0x101828,0x805024,0xefaf29,0xffefbf},
  new[]{0x101828,0x305181,0xffefbf,0xb4f733},
  new[]{0x101828,0x9b2e08,0xffce26,0xffefbf}
 };
 static void Main(){
  var img=new Bitmap("assets/cover.png");var preview=new Bitmap(160,144);
  var data=new byte[4880];var ids=new Dictionary<string,int>();
  for(int p=0;p<8;p++)for(int k=0;k<4;k++){
   int c=colors[p][k],v=(c>>19)|((c>>11&31)<<5)|((c>>3&31)<<10);
   data[4816+p*8+k*2]=(byte)v;data[4817+p*8+k*2]=(byte)(v>>8);
  }
  for(int tile=0;tile<360;tile++){
   int x=tile%20*8,y=tile/20*8,min=int.MaxValue,sel=0;
   var best=new byte[16];
   for(int p=0;p<8;p++){
    int cost=0;var bits=new byte[16];
    for(int j=0;j<64;j++){
     int u=x+j%8,v=y+j/8;
     var c=img.GetPixel((2*u+1)*img.Width/320,(2*v+1)*img.Height/288);
     int nearest=0,m=int.MaxValue;
     for(int k=0;k<4;k++){
      int t=colors[p][k],dr=c.R-(t>>16),dg=c.G-(t>>8&255),db=c.B-(t&255);
      int e=dr*dr+dg*dg+db*db;if(e<m){m=e;nearest=k;}
     }
     cost+=m;
     for(int b=0;b<2;b++)bits[j/8*2+b]|=(byte)(((nearest>>b)&1)<<(7-j%8));
    }
    if(cost<min){min=cost;sel=p;best=bits;}
   }
   string key=Convert.ToBase64String(best);
   if(!ids.ContainsKey(key)){ids.Add(key,ids.Count);Array.Copy(best,0,data,16*ids[key],16);}
   data[4096+tile]=(byte)ids[key];data[4456+tile]=(byte)sel;
   for(int j=0;j<64;j++){
    int b=7-j%8,i=j/8*2,k=(best[i]>>b&1)+2*(best[i+1]>>b&1);
    preview.SetPixel(x+j%8,y+j/8,Color.FromArgb(colors[sel][k]|unchecked((int)0xff000000)));
   }
  }
  Console.WriteLine(ids.Count+" tiles");if(ids.Count>256)throw new Exception("Tile overflow");
  File.WriteAllBytes("assets/boot.bin",data);preview.Save("build/title.png");
 }
}
