"""The approved Torus startup "Lines" (V6.0.8, HaloStartup.h) for CANertia Studio.

Geometry and timing are the firmware's, formula by formula; the drawing goes through a painter interface (line, dot,
stroke, wedge, polygon, logo, mask) that studio_paint.py implements with QPainter.
"""
from pathlib import Path
import json, math, sys

ROOT=Path(getattr(sys,'_MEIPASS',Path(__file__).resolve().parents[1]))
DEG=math.pi/180
WHITE=(242,241,236);BLUE=(46,91,255)
LOGO_WHITE=(255,255,255);LASER=(220,229,255);TITAN_WING=BLUE

def clamp(v,lo,hi):return lo if v<lo else hi if v>hi else v
def smooth(t):t=clamp(t,0,1);return t*t*(3-2*t)
def lin(t,a,b):return 0. if t<=a else 1. if t>=b else (t-a)/(b-a)
def ease(t,a,b):return smooth(lin(t,a,b))
def sine(t,a,b):
    p=lin(t,a,b);return 0. if p<=0 else 1. if p>=1 else -(math.cos(math.pi*p)-1)/2

# ---------------------------------------------------------------- shared geometry
class Track:
    def __init__(self,points):
        self.p=points;self.cum=[0.]
        for a,b in zip(points,points[1:]):self.cum.append(self.cum[-1]+math.hypot(b[0]-a[0],b[1]-a[1]))
        self.total=self.cum[-1]
    def at(self,d):
        if d<=0:return self.p[0]
        if d>=self.total:return self.p[-1]
        lo,hi=1,len(self.p)-1
        while lo<hi:
            mid=(lo+hi)//2
            if self.cum[mid]<d:lo=mid+1
            else:hi=mid
        seg=self.cum[lo]-self.cum[lo-1];f=(d-self.cum[lo-1])/seg if seg>0 else 0
        a,b=self.p[lo-1],self.p[lo];return (a[0]+(b[0]-a[0])*f,a[1]+(b[1]-a[1])*f)
    def upto(self,length):
        out=[self.p[0]]
        for i in range(1,len(self.p)):
            if self.cum[i-1]>=length:break
            if self.cum[i]>length:out.append(self.at(length));break
            out.append(self.p[i])
        return out

def cubic(a,b,c,d,n=72):
    out=[]
    for i in range(n):
        p=i/(n-1);q=1-p
        out.append((q*q*q*a[0]+3*q*q*p*b[0]+3*q*p*p*c[0]+p*p*p*d[0],q*q*q*a[1]+3*q*q*p*b[1]+3*q*p*p*c[1]+p*p*p*d[1]))
    return out

class Assets:
    def __init__(self):
        self.paths=json.loads((ROOT/'assets/preview/titan_paths.json').read_text())
        scale=280/640;left,ytop=233-140,233-259*scale/2
        contours=json.loads((ROOT/'assets/source/logo_contours.json').read_text())
        # The two laser routes of tools/build_halo_assets.py: A = OJM (top contours), B = SYSTEMS; each contour closed,
        # starting at its point nearest the centre line, in order of its left edge.
        self.lasers=[]
        for top in (True,False):
            rings=[]
            for c in contours:
                if c['top']!=top:continue
                pts=[(left+x*scale,ytop+y*scale) for x,y in c['points']];minx=min(q[0] for q in pts)
                k=min(range(len(pts)),key=lambda i:abs(pts[i][1]-233)+(pts[i][0]-minx)*.3)
                rings.append((minx,pts[k:]+pts[:k]+[pts[k]]))
            self.lasers.append([r for _,r in sorted(rings,key=lambda r:r[0])])

class Laser:
    """One laser route: its contours in turn; the segment into a contour's first point is a jump (not drawn)."""
    def __init__(self,rings):
        pts=[];self.jump=set()
        for r in rings:
            if pts:self.jump.add(len(pts))
            pts+=r
        self.t=Track(pts)
    def polylines(self,lo,hi):
        t=self.t;out=[];cur=[]
        if hi<=lo:return out
        for i in range(1,len(t.p)):
            s0,s1=t.cum[i-1],t.cum[i]
            if s0>=hi:break
            if s1<=lo or i in self.jump or s1<=s0:
                if cur:out.append(cur);cur=[]
                continue
            a,b=t.p[i-1],t.p[i]
            if s0<lo:f=(lo-s0)/(s1-s0);a=(a[0]+(b[0]-a[0])*f,a[1]+(b[1]-a[1])*f)
            if s1>hi:f=(hi-s0)/(s1-s0);b=(t.p[i-1][0]+(b[0]-t.p[i-1][0])*f,t.p[i-1][1]+(b[1]-t.p[i-1][1])*f)
            if not cur:cur=[a]
            cur.append(b)
        if cur:out.append(cur)
        return out

# ---------------------------------------------------------------- startup (HaloStartup.h)
IN0,HIT,FADE0,FADE1,LASER0,LASER1=150,1250,1300,1800,1350,2900
FILL0,FILL1,TXT0,TXT1,UNFILL0,UNFILL1,ERASE0,ERASE1=2800,3600,3700,4300,4800,5250,5150,6100
HOP1,CAR0,CAR1,DET0,DET1,WING0,END=6450,6450,7250,7000,7600,7140,7600
SPEED,HOLD_OUT=1.25,1300
HIT_RAYS=((1,0,80),(0,1,30),(.70710678,.70710678,10),(-.70710678,.70710678,10));APEX_RAYS=((1,0,44),(0,1,18))
REAR=(1,5,4)

class Startup:
    """Two balls collide, two lasers trace OJM / SYSTEMS, white logo + "powered by CANertia", the outlines are taken
    away, the lasers meet at the roof apex and draw the car; the last frame is the first UI frame."""
    def __init__(self,assets):
        self.a=assets;self.lasers=[Laser(r) for r in assets.lasers]
        self.car=[Track([tuple(q) for q in p]) for p in assets.paths];self.apex=tuple(assets.paths[0][0])
        self.gaps=[math.dist(self.car[REAR[g]].p[-1],self.car[REAR[g+1]].p[0]) for g in range(2)]
        self.rear_total=sum(self.car[i].total for i in REAR)+sum(self.gaps)
        self.hold_at=int(TXT1/SPEED);self.hold_end=self.hold_at+HOLD_OUT
        self.car_at=self.hold_end+int((HOP1-UNFILL0)/SPEED);self.total=self.hold_end+int((END-UNFILL0)/SPEED)
        self.hit_ms=HIT/SPEED
    def anim(self,e):
        if e>=self.total:return END
        if e<self.hold_at:return e*SPEED
        if e<self.hold_end:return TXT1+(e-self.hold_at)*(UNFILL0-TXT1)/HOLD_OUT
        return UNFILL0+(e-self.hold_end)*SPEED
    def stage(self,e):return 0 if e<self.hold_at else 1 if e<self.hold_end else 2 if e<self.car_at else 3
    # ---- pieces
    @staticmethod
    def ball_x(k,t):start=233+833 if k else 233-833;return start+(233-start)*lin(t,IN0,HIT)
    def head_s(self,k,t):
        if t>=LASER1:return self.lasers[k].t.total
        p=lin(t,LASER0,LASER1)
        if p>.9:p=.9+.1*math.sin((p-.9)/.1*math.pi/2)
        return self.lasers[k].t.total*p
    def erase_s(self,k,t):return 0. if t<ERASE0 else self.lasers[k].t.total*sine(t,ERASE0,ERASE1)
    def head(self,k,t):
        """(kind, x, y, ux, uy, length): kind 1 ball with ribbon, 2 laser dot with sparks."""
        if IN0<=t<HIT:return (1,self.ball_x(k,t),233,-1 if k else 1,0,70)
        tr=self.lasers[k].t
        if HIT<=t<LASER0:
            px,py=tr.p[0];q=sine(t,HIT,LASER0);l=math.hypot(px-233,py-233) or 1
            return (1,233+(px-233)*q,233+(py-233)*q,(px-233)/l,(py-233)/l,26)
        s=-1
        if LASER0<=t<LASER1:s=self.head_s(k,t)
        elif ERASE0<=t<ERASE1:s=self.erase_s(k,t)
        if 0<=s<tr.total-.5:x,y=tr.at(s);return (2,x,y,0,0,0)
        if ERASE1<=t<HOP1:
            (ex,ey),(ax,ay)=tr.p[-1],self.apex;q=sine(t,ERASE1,HOP1);dx,dy=ax-ex,-2*(ey-ay)*(1-q);l=math.hypot(dx,dy)
            if l<1e-4:dx,dy=ax-ex,ay-ey;l=math.hypot(dx,dy) or 1
            return (1,ex+(ax-ex)*q,ay+(ey-ay)*(1-q)**2,dx/l,dy/l,30)
        return None
    def comet(self,g,x,y,ux,uy,length,v=1):
        g.wedge(x,y,x-ux*length,y-uy*length,3.2,0,LOGO_WHITE,230/255*v,0);g.dot(x,y,4.2,LOGO_WHITE,v)
    def draw_head(self,g,h,t,spin=0):
        if not h:return
        if h[0]==1:self.comet(g,*h[1:]);return
        big=h[0]==2;x,y=h[1],h[2];g.dot(x,y,2.6 if big else 2.2,LOGO_WHITE,1)
        for n in range(5 if big else 4):
            a=math.fmod(t*.013+n*(1.7 if big else 1.6)+spin,6.28);r=3+math.fmod(t*.05+n*3,9) if big else 2.5+math.fmod(t*.05+n*3,7)
            g.dot(x+math.cos(a)*r,y+math.sin(a)*r,.9 if big else .8,LOGO_WHITE,200/255*(1-r/12) if big else 190/255*(1-r/10))
    def star(self,g,cx,cy,rays,half,v,core):
        if v<=0:return
        for ux,uy,l in rays:
            dx,dy=ux*l*v,uy*l*v;g.wedge(cx,cy,cx+dx,cy+dy,half,half,LOGO_WHITE,v,0);g.wedge(cx,cy,cx-dx,cy-dy,half,half,LOGO_WHITE,v,0)
        g.dot(cx,cy,core,LOGO_WHITE,v)
    def car_state(self,t):
        """Lengths of the six car paths and the heads drawing them (front, rear balls; window, side dots)."""
        lens=[0.]*6;heads=[None]*4
        if t<CAR0:return lens,heads
        k=1. if t>=CAR1 else lin(t,CAR0,CAR1)
        if .85<k<1:k=.85+.15*math.sin((k-.85)/.15*math.pi/2)
        kd=sine(t,DET0,DET1);c=self.car
        lens[0]=c[0].total*k
        if 0<k<1:heads[0]=self._ball_on(0,lens[0])
        d=self.rear_total*k;placed=k<=0 or k>=1
        for g_,i in enumerate(REAR):
            if placed and k<1 and heads[1]:continue
            if not placed and d<c[i].total:lens[i]=max(0,d);heads[1]=self._ball_on(i,lens[i]);placed=True;continue
            lens[i]=c[i].total if k>0 else 0;d-=c[i].total
            if g_<2 and not placed and d<self.gaps[g_]:
                (ex,ey),(sx,sy)=c[i].p[-1],c[REAR[g_+1]].p[0];f=d/max(1e-4,self.gaps[g_]);l=math.hypot(sx-ex,sy-ey) or 1
                heads[1]=(1,ex+(sx-ex)*f,ey+(sy-ey)*f,(sx-ex)/l,(sy-ey)/l,22);placed=True;continue
            if g_<2:d-=self.gaps[g_]
        for j,i in enumerate((2,3)):
            lens[i]=c[i].total*kd
            if 0<kd<1:x,y=c[i].at(lens[i]);heads[2+j]=(3,x,y,0,0,0)
        return lens,heads
    def _ball_on(self,i,d):
        tr=self.car[i];x,y=tr.at(d);j=1
        while j<len(tr.p)-1 and tr.cum[j]<d:j+=1
        a,b=tr.p[j-1],tr.p[j];l=math.hypot(b[0]-a[0],b[1]-a[1]) or 1
        return (1,x,y,(b[0]-a[0])/l,(b[1]-a[1])/l,22)
    # ---- the scene
    def paint(self,g,e,wing_target,cache=None):
        t=self.anim(e)
        la=200/255*(1-ease(t,FADE0,FADE1)) if IN0<=t<FADE1 else 0
        for k in (0,1):
            if la>0:
                x=self.ball_x(k,t);start=470 if k else -4
                if (x<start) if k else (x>start):g.line(start,233,x,233,.55,LOGO_WHITE,la)
            if t<HIT:self.draw_head(g,self.head(k,t),t)
        if HIT<=t<HIT+600:
            v=math.exp(-(t-HIT)/180);self.star(g,233,233,HIT_RAYS,.55,v,3.6*v+.4)
            for i in range(10):
                a=(i*36+18)*DEG;sp=(t-HIT)*(.16+.05*(i%3));g.dot(233+math.cos(a)*sp,233+math.sin(a)*sp*.7,1.3,LOGO_WHITE,v*(1-(t-HIT)/600))
        oa=1-ease(t,FILL0,FILL1) if t<UNFILL0 else ease(t,UNFILL0,UNFILL1)
        for k in (0,1):
            if t<HIT:continue
            if LASER0<=t<ERASE1 and oa>0:
                for poly in self.lasers[k].polylines(self.erase_s(k,t),self.head_s(k,t)):g.stroke(poly,.5,LASER,oa)
            self.draw_head(g,self.head(k,t),t,2. if k else 0.)
        fill=ease(t,FILL0,FILL1)*(1-ease(t,UNFILL0,UNFILL1))
        if fill>0:g.logo(93,176,fill)
        ta=.82*ease(t,TXT0,TXT1)*(1-ease(t,UNFILL0,UNFILL0+300))
        if ta>0:g.mask('assets/source/canertia_powered_by_mask.png',149,316,168,ta)
        if HOP1-20<=t<HOP1+380:
            v=smooth((t-HOP1+20)/20)*math.exp(-max(0,t-HOP1)/130);self.star(g,*self.apex,APEX_RAYS,.5,v,3*v+.3)
        if t>=CAR0:
            lens,heads=self.car_state(t)
            for i,tr in enumerate(self.car):
                if lens[i]>0:g.stroke(tr.upto(lens[i]),.85,WHITE,230/255)
            if t>WING0:
                u=clamp((t-WING0)/460,0,1);q=u-1;wing(g,1,0,0,wing_target*(1+1.6*q*q*q+.6*q*q),smooth((t-WING0)/120),0)
            for h in heads:self.draw_head(g,h,t)

def wing(g,s,ox,oy,deg,alpha,zoom):
    """The Active Aero wing: a flush airfoil in the deck line (white edges, blue fill), pivot 392,232."""
    if alpha<=.002:return
    A=deg*DEG+math.atan2(1,18.6);ch=math.hypot(18.6,1);dx,dy,nx,ny=math.cos(A),-math.sin(A),math.sin(A),math.cos(A)
    upper=[];lower=[]
    for i in range(17):
        u=i/16;th=2.3*max(0,math.sin(math.pi*min(1,u*1.08)))**.75*(1-.55*u);x=392+u*ch*dx;y=232+u*ch*dy
        upper.append((x*s+ox,y*s+oy));lower.append(((x+th*nx)*s+ox,(y+th*ny)*s+oy))
    g.polygon(upper+lower[::-1],TITAN_WING,.9*alpha)
    g.stroke(upper,.85,WHITE,218/255*alpha)
    la=.55*alpha*min(1,deg/4+zoom)
    if la>0:g.stroke(lower,.55,WHITE,la)

