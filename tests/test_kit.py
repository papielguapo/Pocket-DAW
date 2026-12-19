import json,unittest,math
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
try:import numpy as np
except ImportError:np=None

class KitTests(unittest.TestCase):
    def test_packed_wave_blocks(self):
        for suffix in ('gbpcm','dmgpcm'):
            for name in ('808','snare','hh','clap','perc','crash'):
                data=(ROOT/'assets/kit'/f'{name}.{suffix}').read_bytes()
                self.assertGreater(len(data),0)
                self.assertEqual(len(data)%16,0)
    @unittest.skipIf(np is None,'numpy is needed for measured pitch verification')
    def test_corrected_808_root(self):
        data=np.frombuffer((ROOT/'assets/kit/808.gbpcm').read_bytes(),dtype=np.uint8)
        samples=np.empty(len(data)*2);samples[::2]=data>>4;samples[1::2]=data&15
        segment=samples[round(.2*4096):round(.75*4096)]
        segment=(segment-segment.mean())*np.hanning(len(segment))
        size=262144;spectrum=np.abs(np.fft.rfft(segment,n=size));freq=np.fft.rfftfreq(size,1/4096)
        band=np.where((freq>28)&(freq<38))[0];hz=freq[band[np.argmax(spectrum[band])]]
        cents=1200*math.log2(hz/32.70319566)
        self.assertLess(abs(cents),10,f'Packed 808 must be close to C1; measured {hz:.3f} Hz, {cents:.1f} cents')
        print(f'Corrected packed 808: {hz:.3f} Hz / {cents:+.1f} cents from C1')

if __name__=='__main__':unittest.main()
