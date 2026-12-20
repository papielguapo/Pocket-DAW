using System;
using System.IO;
using System.Drawing;
using System.Drawing.Imaging;

// Render the GBC title tiles directly into an application icon.
class StudioIcon {
    static void Main(){
        byte[] art=File.ReadAllBytes("assets/boot.bin");
        Color[] ink={Color.Transparent,Color.Black,Color.FromArgb(255,103,0),Color.FromArgb(255,238,197),Color.FromArgb(107,215,0)};
        int[][] palettes={new[]{0,1,2,3},new[]{0,1,4,3},new[]{0,1,2,4}};
        using(var image=new Bitmap(96,96)){
            for(int y=0;y<91;y++)for(int x=32;x<128;x++){
                int cell=20*(y/8)+x/8;
                int tile=art[2352+cell];
                int off=16*tile+2*(y%8),bit=7-x%8;
                int id=(art[off]>>bit&1)+2*(art[off+1]>>bit&1);
                image.SetPixel(x-32,y+2,ink[palettes[art[2712+cell]&7][id]]);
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
