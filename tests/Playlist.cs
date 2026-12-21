using System;
using System.IO;
using System.Linq;
using System.Text;
partial class Kit {
    public static void CheckPlaylist(){
        var s=File.ReadAllBytes("Pocket-DAW-Playlist.sav");
        var copy=(byte[])s.Clone();
        for(int i=0;i<11;i++){
            byte[] p=TransferSong(s,i,null);
            Console.WriteLine(Encoding.ASCII.GetString(p,1115,11)+" "+p[1065]);
            SwapTracks(copy,i,i+1);
            if(!p.SequenceEqual(TransferSong(copy,i+1,null)))throw new Exception("Track changed");
            SwapTracks(copy,i,i+1);
            if(!s.SequenceEqual(copy))throw new Exception("Restore failed");
        }
        SwapTracks(copy,0,10);
        File.WriteAllBytes("build/Reordered.sav",copy);
    }
}
class PlaylistTest { static void Main(){Kit.CheckPlaylist();} }
