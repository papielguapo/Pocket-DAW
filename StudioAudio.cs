using System;
using System.Text;

partial class Kit {
    // Validate the actual slot layout before following any bank-relative offset.
    // A forged pointer must not turn a trim into a write to another instrument.
    static int PcmAddress(byte[] input,int n,int model){
        if(input==null)throw new ArgumentNullException("input");
        if(model<0||model>1)throw new ArgumentOutOfRangeException("model");
        Check(input.Length==65536||input.Length==131072||input.Length==262144||input.Length==524288);
        int slots=Extended(input)?79:input.Length>=131072?67:7;
        if(n<0||n>=slots)throw new ArgumentOutOfRangeException("n");
        int bank=Base(n),entry=E(n,model),cap=Cap(n)>>model;
        int first=n<7?0:n-(n-7)%12,count=n<7?7:12;
        int offset=n<7?512:n>=67?8192:544;
        if(n<67)Check(Encoding.ASCII.GetString(input,bank,8)==(n<7?"PDAW0301":"PDKIT050"));
        if(model==1)for(int j=0;j<count;j++)offset+=Cap(first+j);
        for(int i=first;i<n;i++)offset+=Cap(i)>>model;
        Check(U(input,entry)==offset&&U(input,entry+4)==cap&&offset+cap<=16384);
        Check(U(input,entry+2)>0&&U(input,entry+2)<=cap);
        return bank+offset;
    }

    // Unsigned 8-bit mono, 4096 Hz on CGB and 2048 Hz on DMG.
    static byte[] SlotPcm(byte[] input,int n,int model){
        int pos=PcmAddress(input,n,model);
        byte[] pcm=new byte[2*U(input,E(n,model)+2)];
        for(int i=0;i<pcm.Length;i+=2){
            int packed=input[pos+i/2];
            pcm[i]=(byte)(packed&240);
            pcm[i+1]=(byte)((packed&15)<<4);
        }
        return pcm;
    }

    static byte[] EditPcm(byte[] input,int n,int startPermille,int endPermille,int gainPercent,
                          bool reverse,int fadeInPercent,int fadeOutPercent){
        if(startPermille<0||startPermille>=1000)throw new ArgumentOutOfRangeException("startPermille");
        if(endPermille<=startPermille||endPermille>1000)throw new ArgumentOutOfRangeException("endPermille");
        if(gainPercent<0||gainPercent>400)throw new ArgumentOutOfRangeException("gainPercent");
        if(fadeInPercent<0||fadeInPercent>100)throw new ArgumentOutOfRangeException("fadeInPercent");
        if(fadeOutPercent<0||fadeOutPercent>100)throw new ArgumentOutOfRangeException("fadeOutPercent");
        int cgb=PcmAddress(input,n,0),dmg=PcmAddress(input,n,1);
        Check(Encoding.ASCII.GetString(input,308,9)=="POCKETDAW"&&Sum(input)==256*input[334]+input[335]);
        byte[] output=(byte[])input.Clone();
        if(startPermille==0&&endPermille==1000&&gainPercent==100&&!reverse&&fadeInPercent==0&&fadeOutPercent==0)
            return output;

        for(int d=0;d<2;d++){
            int entry=E(n,d),pos=d==0?cgb:dmg,length=2*U(input,entry+2);
            // Round outward to retain short transients. An odd tail is padded
            // with silence (8), as the ROM stores two samples per byte.
            int first=length*startPermille/1000,stop=(length*endPermille+999)/1000;
            int count=stop-first,bytes=(count+1)/2;
            int attack=(count*fadeInPercent+99)/100,release=(count*fadeOutPercent+99)/100;
            for(int i=0;i<count;i++){
                int source=reverse?stop-1-i:first+i;
                int sample=(input[pos+source/2]>>((source&1)==0?4:0))&15;
                double gain=gainPercent/100.0;
                if(i<attack)gain*=i/(double)Math.Max(1,attack-1);
                if(count-1-i<release)gain*=(count-1-i)/(double)Math.Max(1,release-1);
                int q=8+(int)Math.Round((sample-8)*gain,MidpointRounding.AwayFromZero);
                q=Math.Min(15,Math.Max(0,q));
                if((i&1)==0)output[pos+i/2]=(byte)((q<<4)|8);
                else output[pos+i/2]=(byte)((output[pos+i/2]&240)|q);
            }
            for(int i=bytes;i<(Cap(n)>>d);i++)output[pos+i]=0x88;
            output[entry+2]=(byte)(bytes&255);
            output[entry+3]=(byte)(bytes>>8);
        }
        // Match tools/bank.py. Startup has no sound-browser thumbnail.
        if(n!=6&&Extended(input)){
            int kind=n<6?n:(n-7)%6,variant=n<6?0:1+(n-7)/6;
            int thumb=12*16384+0x2400+kind*208+variant*16;
            int size=U(output,E(n,0)+2);
            for(int j=0;j<16;j++)output[thumb+j]=(byte)(output[cgb+j*Math.Min(size,96)/16]>>4);
        }
        int sum=Sum(output);
        output[334]=(byte)(sum>>8);output[335]=(byte)(sum&255);
        return output;
    }
}
