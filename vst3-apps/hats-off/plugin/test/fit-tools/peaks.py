import sys,wave,numpy as np
# strongest partials of hit 7, recorded vs synth, from ab.wav (rec, synth, rec, synth ...)
f=sys.argv[1]; h=int(sys.argv[2]) if len(sys.argv)>2 else 7; seg=float(sys.argv[3]); a0,a1=float(sys.argv[4]),float(sys.argv[5])
import struct
d=open(f,'rb').read(); p=12; fmt=None
while p<len(d):
    cid=d[p:p+4]; sz=struct.unpack('<I',d[p+4:p+8])[0]
    if cid==b'fmt ': fmt=struct.unpack('<HHIIHH',d[p+8:p+24])
    if cid==b'data': raw=d[p+8:p+8+sz]; break
    p+=8+sz+(sz&1)
ch,sr,bits=fmt[1],fmt[2],fmt[5]
x=np.frombuffer(raw[:len(raw)//(bits//8*ch)*(bits//8*ch)],'<f4' if bits==32 else '<i2').astype(float).reshape(-1,ch)[:,0]
print('sr',sr,'len s',len(x)/sr)
S=int(seg*sr)
for k,name in ((0,'rec'),(1,'syn')):
    y=x[(2*h+k)*S:(2*h+k+1)*S][int(a0*sr):int(a1*sr)]
    Y=20*np.log10(np.abs(np.fft.rfft(y*np.hanning(len(y)),1<<18))+1e-9); fr=np.fft.rfftfreq(1<<18,1/sr)
    m=(fr>150)&(fr<9000); Y=Y-Y[m].max()
    pk=[i for i in range(2,len(Y)-2) if m[i] and Y[i]>Y[i-1] and Y[i]>=Y[i+1]]
    pk.sort(key=lambda i:-Y[i]); out=[]
    for i in pk:
        if all(abs(fr[i]/fr[j]-1)>0.02 for j in out): out.append(i)
        if len(out)>=14: break
    print(name,' '.join('%d:%.0f'%(fr[i],Y[i]) for i in sorted(out)))
    med=[ (np.percentile(Y[(fr>=lo)&(fr<hi)],50)) for lo,hi in ((200,400),(400,800),(800,1600),(1600,3200),(3200,6400))]
    print('   median floor per octave from 200:',' '.join('%.0f'%v for v in med))
