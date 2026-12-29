from model import *
from scipy.sparse import coo_matrix
from scipy.sparse.csgraph import connected_components
def test_mesh(f):
 tri=np.fromfile(f,offset=84,dtype=[('n','<f4',(3,)),('p','<f4',(3,3)),('att','<u2')])['p'].astype(float)
 pts,ix=np.unique(tri.reshape((-1,3)),axis=0,return_inverse=True)
 ids=ix.reshape(-1,3)
 e=np.vstack((ids[:,[0,1]],ids[:,[1,2]],ids[:,[2,0]]))
 s=set(map(tuple,e))
 assert len(s)==len(e) and s==set((b,a) for a,b in s)
 g=coo_matrix((np.ones(len(e)),e.T),shape=(len(pts),len(pts)))
 assert connected_components(g,directed=False)[0]==1
 n,ok,v=meshcheck(f);assert ok
 dim=np.ptp(pts,axis=0)
 log(f.stem,dim.round(3),n,'triangles, single closed oriented component, cm3',round(v/1000,3))
for f in sorted((out/'STL').glob('*.stl')):test_mesh(f)
asm=cq.importers.importStep(str(out/'STEP'/'00_Assembly.step'))
assert len(asm.solids().vals())==7 and asm.val().isValid()
log('Assembly OK')
for f in sorted((out/'STEP').glob('0[1-7]*.step')):
 p=cq.importers.importStep(str(f))
 reg(f.stem,p)
 v=meshcheck(out/'STL'/(f.stem+'.stl'))[2]
 assert abs(p.val().Volume()/v-1)<.001
desk()
# wrench envelope at LCD screws. For an L key, short leg along +d, handle turns above the board.
for x in [15.5,106.5]:
 for s0 in [26.5,75.5]:
  a=F(cir(x,s0,10.15,4,19))
  for k,b in {'body':parts['01_Body'],**env}.items():assert ov(a,b)<1e-5,(k,x,s0)
log('LCD tool axis dia4 length19 ok')
# final approach of cover (electronics and retainers), checked against solid internals
moving={k:v for k,v in {**parts,**env,**fixtures}.items() if k.startswith(('02','03','04','pcb_','luty','plytka','komponenty'))}
static={k:v for k,v in {**parts,**env,**fixtures}.items() if k.startswith(('05','lcd_','enkoder','rgb','tasma'))}
# conservative approach by box, clipped to mounting beam width and front
# triage support fit by minimum B-rep distances
for n,m in [('01_Body','szklo'),('05_RGB_Bridge','lcd_elektronika'),('02_Back','pcb_przewody'),('02_Back','lcd_wiazka'),('02_Back','05_RGB_Bridge'),('07_Knob','nakretka'),('07_Knob','os'),('07_Knob','01_Body'),('02_Back','usb_wtyczka'),('02_Back','luty'),('rgb','lcd_wiazka')]:
 allp={**parts,**env}
 log(n,m,'gap',round(allp[n].val().distance(allp[m].val()),3))
for i in [0,.5,1,2,3,5,8,12,16,24,32,40,48]:
 for x,a in moving.items():
  shifted=a.translate((0,i,0))
  for y,b in static.items():
   assert ov(shifted,b)<1e-5,(x,y,i)
log('Cover slide 13 positions clear')
# Swept diameter cylinder of knob from 0.5 to 2.5 gap. Only need check fixed front and display.
for n in ['01_Body','szklo']:
 assert ov(parts.get(n,env.get(n)),F(cir(E,V,-20.5,36,20)))<1e-5
log('Knob swept exterior clear')
