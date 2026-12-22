using System;
using System.IO;
using System.Drawing;
using System.Drawing.Imaging;

// Use the Studio Edition box artwork at native Windows icon sizes.
class StudioIcon {
    static void Main(){
        int[] sizes={16,24,32,48,64,96,128,256};
        using(var art=Image.FromFile("assets/studio-cover.png"))
        using(var w=new BinaryWriter(File.Create("build/studio.ico"))){
            w.Write((short)0);w.Write((short)1);w.Write((short)sizes.Length);
            int offset=6+16*sizes.Length;
            foreach(int n in sizes){
                using(var image=new Bitmap(n,n))
                using(var g=Graphics.FromImage(image))
                using(var buf=new MemoryStream()){
                    g.InterpolationMode=System.Drawing.Drawing2D.InterpolationMode.HighQualityBicubic;
                    g.DrawImage(art,new Rectangle(0,0,n,n),new RectangleF(.23f*art.Width,.155f*art.Height,.66f*art.Width,.66f*art.Height),GraphicsUnit.Pixel);
                    image.Save(buf,ImageFormat.Png);
                    if(n==128)image.Save("build/studio-badge.png",ImageFormat.Png);
                    w.Write((byte)n);w.Write((byte)n);w.Write((short)0);w.Write((short)1);w.Write((short)32);
                    w.Write((int)buf.Length);w.Write(offset);
                    long pos=w.BaseStream.Position;w.BaseStream.Position=offset;w.Write(buf.ToArray());
                    offset+=(int)buf.Length;w.BaseStream.Position=pos;
                }
            }
        }
    }
}
