import os
from reportlab.pdfgen import canvas
from reportlab.lib.units import mm
from reportlab.lib.pagesizes import A4
from reportlab.pdfbase import pdfmetrics as pm
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.lib.utils import simpleSplit
import fitz, math, os,shutil
for f,s in [('r','400Regular'),('b','700Bold')]:pm.registerFont(TTFont(f,os.path.join(os.environ.get('ZIUT_FONT_DIR','/usr/share/fonts/truetype/artifacts/inter'),'Inter_'+s+'.ttf')))
nav='#102532'; muted='#405c68';teal='#006c64';stone='#eaf2f2';ink='#101a22';gray='#b3c5ca';orange='#ad4317';w='#ffffff'
def doc(path,title):
 global c
 c=canvas.Canvas(path,pagesize=A4)
 c.setTitle(title);c.setAuthor('EC11 • R1');c.setLineJoin(1)
def t(x,y,s,n=10,k=ink,f='r',mid=False):
 c.setFont(f,n);c.setFillColor(k)
 width=pm.stringWidth(s,f,n)/mm
 if (x+width/(2 if mid else 1)>207):print('Overflow',s)
 (c.drawCentredString if mid else c.drawString)(x*mm,(297-y)*mm,s)
def p(x,y,s,width=180,n=10,k=ink,ld=5,f='r'):
 for a in simpleSplit(s,f,n,width*mm):
  t(x,y,a,n,k,f);y+=ld
 return y
def pen(k,s=.3):
 c.setLineWidth(s*mm);c.setStrokeColor(k or ink)
def line(x,y,a,b,k=gray,s=.25):pen(k,s);c.line(x*mm,(297-y)*mm,a*mm,(297-b)*mm)
def box(x,y,a,b,k=None,stroke=None,r=0,s=.25):
 pen(stroke,s);c.setFillColor(k or w);c.roundRect(x*mm,(297-y-b)*mm,a*mm,b*mm,r*mm,fill=int(bool(k)),stroke=int(bool(stroke)))
def dot(x,y,r,k=nav,fill=None,s=.25):
 pen(k,s);c.setFillColor(fill or w);c.circle(x*mm,(297-y)*mm,r*mm,fill=int(bool(fill)),stroke=int(bool(k)))
def head(title,tag,idx):
 t(14,14,'EC11    /    R1      +      '+tag.upper(),9,teal,'b');t(184,14,idx,9,muted,'b')
 t(14,26,title,21,nav,'b');line(14,31,196,31)
def foot(txt='EC11    /    Spotify 3,5″      •      Dimensions in mm      •      Revision R1'):
 line(14,282,196,282);t(14,289,txt,8.5,muted)
 c.showPage()
def img(name,x,y,width):
 from reportlab.lib.utils import ImageReader
 im=ImageReader(name+'.png');a,b=im.getSize();h=width*b/a
 c.drawImage(im,x*mm,(297-y-h)*mm,width*mm,h*mm)
def title(x,y,a):t(x,y,a,13,teal,'b')
def call(y,a,txt,h=27):
 box(14,y,182,h,stone,None,2);t(19,y+7,a,10,teal,'b');end=p(19,y+13,txt,171,9.5,ink,4.6)
 if end>y+h+1:print('overfull',a,end,y+h)
def table(y,widths,items,h=9):
 for i,cols in enumerate(items):
  x=14
  box(x,y,sum(widths),h,nav if i==0 else (stone if i%2 else '#f7fafa'))
  for j,(s,d) in enumerate(zip(cols,widths)):
   if pm.stringWidth(s,'b',9)/mm>d-4:print('wider',s)
   t(x+2.5,y+h/2+1.15,s,9,w if i==0 else ink,'b' if j==0 or i==0 else 'r')
   x+=d
  y+=h
 return y
def scale():
 t(14,268,'Scale check',9,nav,'b');line(14,274,114,274,ink,.25)
 for i in range(11):line(14+10*i,274,14+10*i,274-(3 if i%5==0 else 1.5),ink,.25)
 t(118,275,'100 mm between outer marks',9,nav,'b')
def hatch(x,y):
 line(x-2.4,y,x+2.4,y,orange,.15);line(x,y-2.4,x,y+2.4,orange,.15)
doc('fit-template.pdf','EC11 / A4 fit template')
head('Check fit before ordering','A4     /     1:1','1 / 2')
t(14,38,'Print at actual size (100%), no fit-to-page. Check the 100 mm scale below.',10,ink,'b')
x=21;y=48
box(x,y,168,98,None,nav,8,.35)
t(105,55,'TOP   /   UNFOLDED FRONT',8,muted,'b',True)
box(x+12,y+19,98,56,None,nav,0,.25)
c.setDash(2,2);box(x+18.5,y+19.5,85,55,None,gray);c.setDash()
box(x+20.8,y+20.8,75.4,50.4,None,teal,1.2,.35)
box(x+22,y+22,73,48,None,gray)
for a in [15.5,106.5]:
 for b in [22.5,71.5]:dot(x+a,y+b,1.5,orange);hatch(x+a,y+b)
t(x+58.5,y+41,'LCD    98 × 56',12,nav,'b',True);t(x+58.5,y+48,'Holes 91 × 49',10,orange,'b',True)
t(x+58.5,y+55,'Opening 75.4 × 50.4',10,teal,'b',True)
for r,k in [(18,nav),(11.5,gray),(3.8,orange)]:dot(x+136,y+46,r,k)
hatch(x+136,y+46);t(x+136,y+71,'EC11    /    Ø7.6',9,nav,'b',True)
t(x+84,y+89,'BOTTOM    •    168 × 98 along the front face',9,muted,'b',True)
p(15,154,'Place the template on the display. Align the PCB corners and four crosses. Cut out the green window and hold it against the powered LCD. Verify all four image edges.',180,9.5,ink)
title(15,177,'Perfboard - top view')
x=24;y=193
box(x,y,60,40,None,nav)
for a in [0,57]:
 for b,h in [(0,12.5),(28.5,11.5)]:box(x+a,y+b,3,h,'#ffd3b3',orange,0,.15)
t(x+22.5,y-4,'USB-C',8,teal,'b',True)
box(x+18,y,9,6,None,teal);line(x+22.5,y-2,x+22.5,y+39,teal,.15)
t(x+34,y+19,'60 × 40',9,nav,'b',True)
t(x+30,y+46,'USB port at top',8,muted,'r',True)
p(94,187,'Orient the PCB as shown. Keep the orange areas clear of wires and tall solder joints above and below. These are the support and clamp contact areas.',100,9.5,ink,4.8)
p(94,214,'The USB port center is 22.5 mm from the left edge. The rear opening is 20 × 12 mm. A 12 × 6 mm plug has 4 mm side clearance and 3 mm vertical clearance.',100,9.5,ink,4.8)
t(14,251,'If holes, supports or the display area do not align, stop before ordering.',10,orange,'b')
scale();foot('EC11    /    1:1     •     Dimensions in mm     •     Fit template, not a 3D print file')
head('Cable and connector fit','A4    /    1:1','2 / 2')
t(14,39,'Side view. The LCD cable and RGB bridge occupy different lateral positions.',9.5,ink,'b')
S=math.sin(math.radians(25));C=math.cos(math.radians(25));ox=37;oy=145
def poly(v,color,fill=None):
 pen(color,.3);c.setFillColor(fill or w);g=c.beginPath()
 for i,(a,b) in enumerate(v):(g.moveTo if i==0 else g.lineTo)((ox+a)*mm,(297-oy+b)*mm)
 g.close();c.drawPath(g,fill=int(bool(fill)),stroke=1)
def tilted(u,d,hu,hd,k,fill=None):poly([(S*a+C*b,C*a-S*b) for a,b in [(u,d),(u+hu,d),(u+hu,d+hd),(u,d+hd)]],k,fill)
poly([(0,0),(98*S,98*C),(113.2,98*C),(113.2,0)],nav)
line(ox+110,oy,ox+110,oy-98*C,nav)
tilted(23,6.5,56,2,nav,stone);tilted(23.5,4,55,2.5,teal)
tilted(32,8.5,38,14.5,muted,stone)
c.setDash(3,2);tilted(29,23,44,21,orange);c.setDash()
tilted(34,-20,36,18,muted);t(ox+5,oy-55,'07',9,nav,'b')
box(ox+69,oy-36.5,60-20,1.5,teal);box(ox+69,oy-48.5,40,12,None,teal)
box(ox+105,oy-44.5,32,6,None,orange)
box(ox+30,oy-18,56,3,nav)
for a in [35,81]:box(ox+a-4.5,oy-15,9,12.2,nav)
box(ox+43,oy-13.5,30,3,teal)
box(ox+29,oy,58,1,gray)
for a in [18,94]:box(ox+a-8,oy,16,9,nav)
line(ox-10,oy+9,ox+135,oy+9)
t(ox+60,oy-73,'25° from vertical',9,nav,'b')
t(ox+89,oy-52,'ESP32',8.5,teal,'b',True)
t(ox+58,oy-5,'RGB',8,teal,'b',True)
t(ox+122,oy-48,'USB-C',8,orange,'b',True)
t(14,164,'The dashed orange outline shows clearance for the LCD cable bend.',9.5,orange,'b')
p(14,172,'Glass to connector end is 19 mm, or about 35 mm with a natural cable bend. The model provides 40 mm from the glass around the right connector. Test with the actual cables and avoid squeezing them.',181,9.5,ink)
title(14,198,'USB plug and RGB board fit')
box(19,216,20,12,None,teal,3)
box(23,219,12,6,None,orange,1)
t(29,237,'USB-C',8,nav,'b',True)
box(56,206,30,30,None,teal);box(62,213,18,16,stone,teal)
box(56,210.5,5,21,'#ffd3b3')
t(71,242,'RGB 30 × 30',8,nav,'b',True)
p(95,208,'Cut out the green 20 × 12 mm opening and pass the USB plug through it, including the plastic housing.',98,9.5,ink,4.7)
p(95,231,'Place the RGB board LEDs down. It needs a flat 18 × 16 mm center area for tape. Route the wires sideways beyond the bridge.',98,9.5,ink,4.7)
scale();foot('EC11    /    1:1     •     Dimensions in mm     •     Fit sketch with simplified component envelopes')
c.save()
