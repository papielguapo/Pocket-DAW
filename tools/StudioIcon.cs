using System;
using System.IO;
using System.Drawing;
using System.Drawing.Imaging;

// Render the GBC title tiles directly into an application icon.
class StudioIcon {
    static void Main(){
        byte[] art=File.ReadAllBytes("assets/boot.bin");
        using(var image=new Bitmap(96,96)){
            for(int y=0;y<87;y++)for(int x=32;x<128;x++){
                int cell=20*(y/8)+x/8;
                int tile=art[4096+cell];
                int off=16*tile+2*(y%8),bit=7-x%8;
                int id=(art[off]>>bit&1)+2*(art[off+1]>>bit&1);
                int rgb=BitConverter.ToUInt16(art,4816+8*(art[4456+cell]&7)+2*id);
                image.SetPixel(x-32,y+4,id==0?Color.Transparent:Color.FromArgb((rgb&31)*255/31,(rgb>>5&31)*255/31,(rgb>>10&31)*255/31));
            }
            using(var buf=new MemoryStream()){
                image.Save(buf,ImageFormat.Png);
                using(var w=new BinaryWriter(File.Create("build/studio.ico"))){
                    w.Write(new byte[]{0,0,1,0,1,0,96,96,0,0,1,0,32,0});
                    w.Write((int)buf.Length);w.Write(22);w.Write(buf.ToArray());
                }
            }
        }
    }
}
