# Makes the pixel sounds of the app: square waves and stepped noise, like the chosen tick.
# Run it to print the length and loudness of each sound. With a folder, it writes the chosen ones there:
#   python3 tools/sounds.py assets/sounds
import numpy as np, wave, io, base64
SR=44100
def env(n,attack=.002,floor=.02):
    t=np.arange(n)/SR; e=np.minimum(t/attack,1)*floor**(t/(n/SR)); k=min(n,int(.003*SR)); e[-k:]*=np.linspace(1,0,k); return e
def sq(f0,f1,dur,vol=1,duty=.5,floor=.02):
    n=int(dur*SR); f=f0*(f1/f0)**(np.arange(n)/n); ph=np.cumsum(f)/SR
    return (np.where(ph%1<duty,1.,-1.)-(2*duty-1))*env(n,floor=floor)*vol
def noise(dur,vol=1,hold=5,floor=.01,seed=7):
    n=int(dur*SR); v=np.repeat(np.random.default_rng(seed).uniform(-1,1,n//hold+1),hold)[:n]; return v*env(n,.0005,floor)*vol
def mix(*parts):
    n=max(int(at*SR)+len(a) for at,a in parts); out=np.zeros(n)
    for at,a in parts: i=int(at*SR); out[i:i+len(a)]+=a
    return out
def notes(seq,vol=1,gap=0,duty=.5,floor=.03):
    parts=[]; at=0
    for f,d in seq: parts.append((at,sq(f,f,d,vol,duty,floor))); at+=d*.92+gap
    return mix(*parts)
def wav(a):
    b=io.BytesIO(); w=wave.open(b,'wb'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR)
    w.writeframes((np.clip(a,-1,1)*32767).astype('<i2').tobytes()); w.close(); return b.getvalue()
def uri(a): return 'data:audio/wav;base64,'+base64.b64encode(wav(a)).decode()
A5,C6,E6,G6,A6=880,1046.5,1318.5,1568,1760; E5,B5=659.3,987.8
T=.03          # loudness of the tick the user chose
def tick():   # the same curve as the tick on design page 28
    n=int(.022*SR); a=int(.002*SR); t=np.arange(n)
    g=np.where(t<a,1e-4*(T/1e-4)**(t/a),T*(1e-4/T)**((t-a)/(n-a)))
    return np.where((t*880/SR)%1<.5,1.,-1.)*g
def pop(v=1): return mix((0,noise(.028,.11*v)),(0,sq(520,130,.075,.10*v,floor=.03)))
SOUNDS={
 'tick':tick(),
 'pop1':pop(),
 'pop2':mix((0,sq(300,1100,.13,.045,duty=.25,floor=1.0)*np.linspace(.25,1,int(.13*SR))),(.13,pop())),
 'pop3':mix((0,pop()),(.11,notes([(E6,.07),(A6,.20)],.06))),
 'pop4':mix((0,pop()),(.10,sq(900,260,.20,.05,duty=.25,floor=.08))),
 'brk1':notes([(A5,.09),(E6,.22)],.06),
 'brk2':notes([(C6,.07),(E6,.07),(G6,.20)],.06),
 'brk3':mix((0,sq(880,880,.045,.07)),(.14,sq(880,880,.045,.07))),
 'go1':sq(660,990,.08,.05),
 'go2':notes([(E5,.05),(B5,.10)],.05),
 'done1':notes([(E6,.03),(A6,.06)],.04),
 'done2':sq(500,1000,.06,.045,duty=.25),
}
CHOSEN={'tick':'tick','pop4':'pop','brk2':'break','go1':'start','done2':'task'}
if __name__=='__main__':
    import sys
    if len(sys.argv)>1:
        for k,name in CHOSEN.items(): open(f'{sys.argv[1]}/{name}.wav','wb').write(wav(SOUNDS[k]))
        sys.exit()
    for k,a in SOUNDS.items():
        sp=np.abs(np.fft.rfft(a)); print(f'{k:6} {len(a)/SR*1000:4.0f} ms  peak {np.abs(a).max():.3f}  rms {np.sqrt((a**2).mean()):.3f}  main {np.argmax(sp)*SR/len(a):5.0f} Hz')
