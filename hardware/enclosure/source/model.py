"""EC11 R1. CadQuery 2.7. Units mm. X right, Y rear, Z up.
 Run in a fresh directory. Global coords for STEP, print coords for STL.
"""
import cadquery as cq
from math import *
from pathlib import Path
import numpy as np
from collections import Counter
import struct
from itertools import combinations
out=Path('EC11_R1'); scene=Path('scene')
for q in [scene,out/'STL',out/'STEP',out/'Documentation']:q.mkdir(exist_ok=True,parents=True)
W=168;D=110;L=98;angle=25;C=cos(radians(angle));S=sin(radians(angle));H=L*C
X=58.5;E=136;V=52; BX=30; BY=69; BZ=35
rx=82;ry=58
def r(x,y,z,w,h,t,f=0):
 a=cq.Workplane('XY').box(w,h,t)
 if f:a=a.edges('|Z').fillet(f)
 return a.translate((x,y,z+t/2))
def cir(x,y,z,diam,t):
 return cq.Workplane('XY').circle(diam*.5).extrude(t).translate((x,y,z))
def tilt(a,an):return a.rotate((0,0,0),(1,0,0),an)
def rr(x,y,z,w,t,h,f=0):return tilt(r(x,z,-y-t,w,h,t,f),90)
def rod(x,y,z,diam,t):return tilt(cir(x,z,-y-t,diam,t),90)
def radial(x,z,diam,t):return cir(0,0,x,diam,t).rotate((0,0,0),(0,1,0),90).translate((0,0,z))
def F(a): return tilt(a.mirror('XY'),65)
# rotX65 on (x,s,-d) -> (x, sin25*s+cos25*d, cos25*s-sin25*d)
def loc(a):return tilt(a,-65).mirror('XY')
def frontbox(x,s,d,w,h,t,f=0):return F(r(x,s,d,w,h,t,f))
def trim(a,d):return a.cut(frontbox(84,45,d-180,240,350,180))
def bounds(p):
 b=p.val().BoundingBox()
 return np.array([b.xmin,b.ymin,b.zmin]),np.array([b.xmax,b.ymax,b.zmax])
def log(*a):print(*a,flush=True)
parts={};env={};fixtures={}
def reg(label,p):
 assert p.val().isValid() and len(p.solids().vals())==1,label
 parts[label]=p;log(label,round(p.val().Volume()/1000,2),'cm3')
def zone(k,p):env[k]=p
def cap(k,p):fixtures[k]=p
def surf(a):
 return cq.Workplane('XY').newObject([a.val()])
def shell():
 wall=2.8
 outer=trim(rr(84,-5,H/2,W,D+5,H,8),0)
 inner=trim(rr(84,-5,H/2,W-2*wall,D+8,H-2*wall,8-wall),3.2)
 a=outer.cut(inner)
 b=rr(84,D,H/2,W,3.2,H,8)
 for x in [6.8,W-6.8]:
  for z in [6.8,H-6.8]:
   a=a.union(trim(rod(x,-2,z,10.6,D+2),.2)).cut(rod(x,D-14,z,2.7,16))
   b=b.cut(rod(x,D-1,z,3.9,6))
   cap('tyl_sruba%d_%d'%(x,z),rod(x,D-8.8,z,2.99,12).union(rod(x,D+3.2,z,5.7,1.65)))
 # 45 degree opening flare, first build face down
 hole=r(X,V,-1,75.4,50.4,7,1.2)
 # stepped loft using rounded contours
 def wire(w,h,z,rad):
  g=r(X,V,z,w,h,1,rad)
  return g.faces('<Z').val().outerWire()
 flare=cq.Solid.makeLoft([wire(81.4,56.4,-.6,4.2),wire(75.4,50.4,2.4,1.2)],ruled=True)
 a=a.cut(F(hole.union(cq.Workplane(obj=flare))))
 for x in [15.5,106.5]:
  for s in [26.5,75.5]:
   boss=cir(x,s,3,6.6,3.5)
   boss=boss.cut(r(x+(1 if x<50 else -1)*6.85,s,2.9,10,10,5))
   a=a.union(F(boss)).cut(F(cir(x,s,1.3,2.7,6)))
   cap('lcd_sruba%d_%d'%(x,s),F(cir(x,s,2.5,2.99,6).union(cir(x,s,8.5,5.7,1.65))))
 a=a.cut(F(cir(E,V,2,31,3))).cut(F(cir(E,V,-1,7.6,6)))
 a=a.cut(r(rx,ry,-1,34,34,6,3))
 # bottom screws
 for y in [35,81]:
  a=a.cut(cir(rx,y,-1,3.9,6))
  cap('led_sruba%d'%y,cir(rx,y,-1,2.99,10).union(cir(rx,y,-2.65,5.7,1.65)))
 reg('01_Body',a)
 # rear cover and support rails
 b=b.cut(rr(52.5,D-1,41.5,20,6,12,3))
 for z in (12,H-12):
  for i in range(13):b=b.cut(rr(84+(i-6)*9,D-1,z,4,6,11,1.9))
 for x,j in [(24,1),(96,-1)]:
  rail=r(x+2*j,87,24,14,46,5.5)
  for y in (73.5,102):
   # symmetric ramps to keep pad undersides printable
   g=cq.Workplane('YZ',origin=(x+2*j-7,0,0)).polyline([(y-5,29),(y-5,35),(y+3.1,35),(y+8.6,29.5),(y+8.6,29)]).close().extrude(14)
   rail=rail.union(g).cut(cir(x,y,24.8,2.7,12))
   cap('pcb_sruba%d_%d'%(x,y),cir(x,y,27.5,2.99,12).union(cir(x,y,39.5,5.7,1.65)))
  # Mechanical stop for USB insertion. Beam pads support only 2.4 mm of PCB edge.
  stop=cq.Workplane('YZ',origin=(x+6*j-3,0,0)).polyline([(64,29),(64,37),(68.5,37),(68.5,29)]).close().extrude(6)
  rail=rail.union(stop).cut(r(x+13.4*j,87,23,10,50,18))
  b=b.union(rail.intersect(r(84,55,0,200,110,80)))
 reg('02_Back',b)
 # 2 identical clamps, 180 degree rotation. set gap 1.4mm
 for x,j in [(24,1),(96,-1)]:
  q=r(x+2*j,88.5,36.5,14,36.5,3,1.5)
  q=q.cut(r(x+10*j,88.5,35,13,16,6,2))
  q=q.union(r(x-3*j,88.5,35.1,3,33,1.6,.5))
  for y in [73.5,102]:q=q.cut(cir(x,y,34,3.8,8))
  reg(('03' if j==1 else '04')+'_Clamp',q)
 # saddle for LED, facing desk; taped at centre
 bridge=r(rx,ry,15,20,56,3,2)
 sheet=r(rx,ry,-1,46,58,1,4)
 for y in (35,81):
  bridge=bridge.union(r(rx,y,2.8,18,9,12.4,1.4)).cut(cir(rx,y,2,2.7,10.8))
  sheet=sheet.cut(cir(rx,y,-2,4,3))
 reg('05_RGB_Bridge',bridge)
 reg('06_Diffuser',sheet)
def knob():
 # z measured from back of knob toward user. Bottom counterbore hides fixed nut
 profile=[(0,0),(17.2,0),(18,.8),(18,16.75),(17.2,17.65),(16.4,18),(14.8,18),(12,17.55),(8,17.25),(4,17.1),(0,17.1)]
 a=cq.Workplane('XZ').polyline(profile).close().revolve()
 flutes=[cir(18.21*cos(i*pi/30),18.21*sin(i*pi/30),-1,1.6,21).val() for i in range(60)]
 a=a.cut(cq.Compound.makeCompound(flutes))
 a=a.cut(cir(0,0,-1,16.4,5.4)).cut(cir(0,0,3.5,6.55,11.8))
 a=a.cut(radial(0,8.5,3.8,22)).cut(r(11,0,-1,3.1,6.25,13.4))
 return a
def mountknob(a,g=2):return tilt(a,65).translate((E,V*S-C*g,V*C+S*g))
def desk():
 for x in (17,151):
  for y in (18,94):zone('noga_%d_%d'%(x,y),cir(x,y,-9,16,9))
 # PCB reference x 12..110, s 23..79. Full nominal LCD plus header envelope
 lcd=r(61,51,6.5,98,56,2)
 for x in [15.5,106.5]:
  for s in [26.5,75.5]:lcd=lcd.cut(cir(x,s,6,3.15,4))
 zone('lcd_pcb',F(lcd))
 zone('szklo',frontbox(61,51,4,85,55,2.5))
 zone('obraz',frontbox(X,V,3.97,73,48,.03))
 zone('lcd_elektronika',frontbox(60,51,8.5,82,54,8.5))
 zone('lcd_zlacze',frontbox(105.5,51,8.5,9,38,14.5))
 zone('lcd_wiazka',frontbox(105.5,51,23,14,44,21))
 zone('enkoder',F(cir(E,V,2,23,22)))
 zone('enkoder_kabel',F(cir(E,V,24,24,17)))
 zone('gwint',F(cir(E,V,-4,6.5,6)))
 zone('podkladka',F(cir(E,V,-.6,11.3,.6).cut(cir(E,V,-1,7,2))))
 zone('nakretka',F(cq.Workplane('XY',origin=(E,V,-2.6)).polygon(6,12.8).extrude(2).cut(cir(E,V,-3,6.6,3))))
 zone('os',F(cir(E,V,-16,6,12)))
 zone('plytka',r(60,89,35,60,40,1.5))
 zone('luty',r(60,89,31.5,53,39,3.5))
 zone('pcb_przewody',r(60,88.5,31.5,76,13,3.5))
 zone('komponenty',r(60,89,36.5,53,40,12))
 zone('usb_wtyczka',rr(52.5,105,41.5,12,32,6,1))
 zone('rgb',r(rx,ry,10.5,30,30,3))
 zone('tasma',r(rx,ry,13.5,18,16,1.5))
 zone('rgb_luty',r(rx-12.5,ry,13.5,5,21,5))
 # modeled nut centered on set screw, axis X, width across flats 5.5
 nut=cq.Workplane('YZ',origin=(9.8,0,8.5)).polygon(6,5.5,circumscribed=True).extrude(2.4)
 cap('docisk_nut',mountknob(nut.cut(radial(8,8.5,3.1,6))))
 cap('docisk_sruba',mountknob(radial(3,8.5,2.99,12)))
def ov(a,b):
 if all(bounds(a)[1] > bounds(b)[0]+1e-6) and all(bounds(b)[1] > bounds(a)[0]+1e-6):return abs(a.intersect(b).val().Volume())
 return 0
def check(kn):
 checks=[]
 def pair(x,y,a,b):
  v=ov(a,b)
  if v>1e-5:log('CLASH',x,y,v);checks.append((x,y,v))
 # All physical pairs except screw engagement, screw fasteners in own pilot, and empty clearance envelopes
 for (x,a),(y,b) in combinations({**parts,**env,**fixtures}.items(),2):
  if x in env and y in env and {x,y} in [{'komponenty','usb_wtyczka'},{'luty','pcb_przewody'}]:continue
  if y in fixtures and ((x.startswith('01') and y.startswith(('tyl_sr','lcd_sr'))) or (x.startswith('02') and y.startswith('pcb_sr')) or (x.startswith('05') and y.startswith('led_sr'))):continue
  pair(x,y,a,b)
 for g in (.5,2.5):
  for x,a in {**parts,**env}.items():
   if x=='07_Knob':continue
   if x=='os':a=F(cir(E,V,-16+(2-g),6,12))
   pair('klik '+str(g),x,mountknob(kn,g),a)
 for x in [15.5,106.5]:
  for s in [26.5,75.5]:
   for k,a in {**env,'korpus':parts['01_Body']}.items():
    pair('klucz',k,F(cir(x,s,10.2,4,19)),a)
 assert not checks
 log('No solid interference')
def meshcheck(fname):
 data=Path(fname).read_bytes()
 tris=np.frombuffer(data,offset=84,dtype=[('n','<f4',(3,)),('p','<f4',(3,3)),('att','<u2')])['p'].astype(float)
 pts,ids=np.unique(tris.reshape((-1,3)),axis=0,return_inverse=True)
 ids=ids.reshape(-1,3)
 edges=np.sort(np.vstack([ids[:,[0,1]],ids[:,[1,2]],ids[:,[2,0]]]),axis=1)
 cnt=np.unique(edges,axis=0,return_counts=True)[1]
 if np.any(cnt!=2):log('NONMANIFOLD',fname,Counter(cnt))
 a,b,c=tris.transpose(1,0,2)
 v=np.sum(a*np.cross(b,c))/6
 assert v>0
 areas=np.linalg.norm(np.cross(b-a,c-a),axis=1)
 if areas.min()<=1.e-10:log('zero triangles',fname,(areas<=1.e-10).sum())
 return len(tris),np.all(cnt==2) and areas.min()>1e-10,v
def build(kn):
 ass=cq.Assembly(name='EC11_R1')
 details=[]
 for label,p in parts.items():
  b=cq.Color(.85,.89,.93,.6) if label.startswith('06') else cq.Color(.17,.18,.2)
  ass.add(p,name=label,color=b)
  d=label[:2]
  printpos=tilt(p,115) if d=='01' else tilt(p,-90) if d=='02' else tilt(p,180) if d in ('03','04','05') else kn if d=='07' else p
  bed=printpos.translate(tuple(-bounds(printpos)[0]))
  fname=out/'STL'/(label+'.stl')
  cq.exporters.export(bed,str(fname),tolerance=.025,angularTolerance=.09,opt={'relative':False})
  nt,ok,v=meshcheck(fname);bb=np.ptp(np.fromfile(fname,offset=84,dtype=[('n','<f4',(3,)),('p','<f4',(3,3)),('att','<u2')])['p'],axis=(0,1)).astype(float)
  assert ok and abs(v/p.val().Volume()-1)<.01
  log('STL',label,bb.round(2),nt,ok)
  details.append([label,*bb.round(2),round(v/1000,2),nt,bool(ok)])
  p.val().exportStep(str(out/'STEP'/(label+'.step')))
 ass.export(str(out/'STEP'/'00_Assembly.step'))
 import json
 Path('sizes.json').write_text(json.dumps(details,indent=2))
 for k,a in {**parts,**env,**fixtures}.items():cq.exporters.export(a,str(scene/(k+'.stl')),tolerance=.04,angularTolerance=.12)
if __name__=='__main__':
 shell()
 kn=knob()
 reg('07_Knob',mountknob(kn))
 desk()
 build(kn)
 check(kn)
