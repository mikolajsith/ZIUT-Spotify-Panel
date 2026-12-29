import os
from reportlab.pdfgen.canvas import Canvas
from reportlab.lib.pagesizes import A3,landscape
from reportlab.lib.colors import HexColor as H
from reportlab.pdfbase import pdfmetrics as fm
from reportlab.pdfbase.ttfonts import TTFont
for f,n in [('r','400Regular'),('b','700Bold')]:fm.registerFont(TTFont(f,os.path.join(os.environ.get('ZIUT_FONT_DIR','/usr/share/fonts/truetype/artifacts/inter'),'Inter_'+n+'.ttf')))
W,L=landscape(A3); c=Canvas('wiring-a3.pdf',pagesize=(W,L));c.setTitle('Spotify 3.5″  |  EC11  •  Wiring diagram 03');c.translate(0,L);c.scale(W/1680,-L/1188)
ink='#142B40'; g='#364756'; v='#007B61'; p='#C03425'; s='#115BB2'; d='#843592'; pale='#EFF5F8'; wh='#FFFFFF';gray='#536A7B';gold='#9A5209'
def box(x,y,w,h,fill=wh,border=None,r=0,l=2):
 c.setLineWidth(l);c.setFillColor(H(fill));c.setStrokeColor(H(border or fill));c.roundRect(x,y,w,h,r,fill=1,stroke=int(bool(border)))
def txt(x,y,z,n=16,k=ink,f='b',a='left'):
 c.saveState();c.translate(x,y);c.scale(1,-1);c.setFillColor(H(k));c.setFont(f,n);{'left':c.drawString,'mid':c.drawCentredString,'right':c.drawRightString}[a](0,0,z);c.restoreState()
def mid(x,y,z,n=16,k=ink,f='b'):txt(x,y,z,n,k,f,'mid')
def line(k,*pts,w=3):
 c.setStrokeColor(H(k));c.setLineWidth(w);q=c.beginPath();q.moveTo(*pts[0])
 for z in pts[1:]:q.lineTo(*z)
 c.drawPath(q)
def dot(x,y,k,r=5):
 c.setFillColor(H(k));c.circle(x,y,r,stroke=0,fill=1)
def pin(x,y,z,k,a=1):
 dot(x,y,k,5);dot(x,y,wh,2.4);txt(x+a*14,y+5,z,16,k,'b','left' if a==1 else 'right')
def nc(x,y):
 line(gray,(x-6,y-6),(x+6,y+6),w=2);line(gray,(x-6,y+6),(x+6,y-6),w=2)
def unit(x,y,w,h,z):
 box(x,y,w,h,pale,ink,8);box(x,y,w,42,ink,None,5);txt(x+16,y+28,z,19,wh)
def earth(x,y):
 line(g,(x,y),(x,y+9))
 for i,r in enumerate([14,9,4]):line(g,(x-r,y+9+5*i),(x+r,y+9+5*i),w=2.4)
box(12,12,1656,1164,wh,'#9EB0BC',0,1.3)
txt(42,57,'Spotify desktop panel 3.5″   /   Wiring diagram',32)
txt(43,87,'ESP32-S3-Zero    +    ILI9488 SPI    +    EC11 encoder    +    WS2812 matrix 4 × 4',17,gray,'r')
for x,k,z in [(865,v,'3.3 V'),(975,p,'5 V'),(1070,g,'GND'),(1180,s,'Signals'),(1310,d,'RGB')]:
 line(k,(x,54),(x+32,54),w=4);txt(x+41,59,z,16,k)
txt(863,88,'Dot = connection.  × = unconnected.  Pins grouped by function.',15,gray,'r')
box(1470,30,172,64,ink,None,5);mid(1556,56,'E01    /    1 of 1',19,wh);mid(1556,80,'A3     •     REV. 03',14,wh)
line(ink,(32,108),(1648,108),w=1.5)
unit(180,209,294,543,'A1    ESP32-S3-Zero')
unit(1080,180,449,337,'DS1    TFT 3.5″   /   ILI9488')
unit(1080,545,449,207,'SW1    EC11   /   push encoder')
line(v,(281,209),(281,139),(1591,139),(1591,620),w=4)
mid(250,197,'3V3',17,v);dot(281,209,v);txt(320,130,'+3.3 V    /    LCD and encoder',16,v)
for y,z in [(258,'VCC'),(620,'VCC / +')]:
 line(v,(1529,y),(1591,y));dot(1591,y,v);pin(1529,y,z,v,-1)
line(v,(1591,313),(1577,313));dot(1591,313,v)
for x in [1551,1577]:dot(x,313,v);dot(x,313,wh,2.5)
line(v,(1551,313),(1574,298),w=2.6);line(v,(1529,313),(1547,313));pin(1529,313,'LED *',v,-1)
mid(1564,287,'*',19,gold)
line(g,(180,703),(62,703),(62,1090),(1630,1090),(1630,460),w=4);pin(180,703,'GND',g)
line(wh,(1580,460),(1602,460),w=11)
for y in [460,709]:
 line(g,(1529,y),(1630,y));dot(1630,y,g);pin(1529,y,'GND',g,-1)
earth(62,1090);earth(1630,1090);txt(85,1112,'GND    /    common ground',15,g)
for y,l,r,desc in [(267,12,'SCK / CLK','SPI clock'),(309,11,'SDI / MOSI','LCD data'),(351,10,'CS / TFT_CS','LCD chip select'),(393,9,'DC / RS','Data / command'),(435,8,'RESET / RST','LCD reset'),(618,6,'S1 / A','Channel A'),(668,7,'S2 / B','Channel B'),(718,4,'KEY / SW','Encoder switch')]:
 line(s,(474,y),(1080,y));pin(474,y,'GPIO'+str(l),s,-1);pin(1080,y,r,s);mid(770,y-8,desc,15,s,'r')
pin(1080,483,'SDO / MISO',gray);line(gray,(1080,483),(1055,483),w=2);nc(1055,483)
box(1215,255,225,164,ink,None,6);box(1227,267,201,140,'#234958',None,3)
mid(1328,333,'480 × 320',24,wh);mid(1328,360,'SPI   •   3.3 V',16,'#A9ECE3')
mid(1328,450,'No touch',16,gray);mid(1328,479,'SD pins unused',15,gray,'r')
for r,k in [(66,ink),(59,'#BACCD4'),(54,gray),(46,ink)]:dot(1326,669,k,r)
line(wh,(1326,627),(1326,644),w=4);mid(1326,678,'EC11',18,wh)
box(207,275,133,130,'#D6E4EC',gray,6)
for i in range(7):
 for x in [202,340]:box(x,286+17*i,5,7,gray)
mid(274,330,'ESP32',19);mid(274,355,'S3',19)
box(169,455,36,73,gray,ink,4);box(175,463,14,57,wh,None,4)
line(ink,(43,491),(168,491),w=7);mid(98,462,'PC   /   USB-C',16);mid(98,517,'data + power',14,gray,'r')
txt(225,487,'USB CDC',17);txt(225,511,'GPIO19 / 20',15,gray,'r')
txt(205,580,'3.3 V logic',16,v);txt(205,607,'EC11 inputs',15,gray,'r');txt(205,629,'INPUT_PULLUP',15,gray)
box(531,473,477,99,'#FFF5E7',None,6);txt(548,498,'* LED   /   jumper only after checking',17,gold)
for i,z in enumerate(['Connect to 3V3 only after checking current limiting','on the module and the regulator capacity. Otherwise','leave LED unconnected. Do not connect it to GPIO.']):txt(548,520+20*i,z,14,ink,'r')
line(p,(237,752),(237,820),(1540,820),w=4);dot(237,752,p);mid(237,740,'5V **',16,p)
txt(255,809,'+5 V **',16,p);txt(500,804,'** Verify USB 5 V and available current. Never tie separate 5 V supplies together.',16,p)
line(wh,(389,810),(389,830),w=11);line(d,(389,752),(389,930),(552,930));dot(389,752,d);mid(389,740,'GPIO5',16,d)
line(d,(389,930),(389,965));dot(389,930,d);box(380,965,18,58,wh,ink);line(g,(389,1023),(389,1090));dot(389,1090,g)
txt(410,987,'R1',16);txt(410,1010,'10 kΩ',16)
mid(467,921,'RGB DATA',14,d)
box(552,865,342,176,pale,ink,6)
for x,z in [(593,'14 VCC'),(675,'4 · /2OE'),(755,'10 · /3OE'),(842,'13 · /4OE')]:
 line(p,(x,820),(x,865));dot(x,820,p);dot(x,865,p,4);mid(x,887,z,14,p)
for x,z in [(592,'1 · /1OE'),(657,'7 GND'),(720,'5 · 2A'),(790,'9 · 3A'),(855,'12 · 4A')]:
 line(g,(x,1041),(x,1090));dot(x,1090,g);dot(x,1041,g,4);mid(x,1029,z,14,g)
pin(552,930,'2   1A',d);pin(894,930,'3   1Y',d,-1)
mid(725,925,'U1',16,ink);mid(725,950,'SN74AHCT125N',19,ink);mid(725,975,'DIP-14    /    3.3 → 5 V',14,gray)
for y,z in [(965,'6   2Y'),(987,'8   3Y'),(1009,'11  4Y')]:
 txt(882,y+4,z,13,gray,'b','right');line(gray,(894,y),(912,y),w=2);nc(912,y)
unit(1210,854,264,195,'D1    WS2812  4 × 4')
line(p,(1370,820),(1370,854));dot(1370,820,p);dot(1370,854,p);txt(1383,846,'+5 V',15,p)
line(g,(1370,1049),(1370,1090));dot(1370,1090,g);dot(1370,1049,g);txt(1383,1075,'GND',15,g)
pin(1210,930,'DIN',d);pin(1210,1007,'DOUT',gray);line(gray,(1210,1007),(1191,1007),w=2);nc(1191,1007)
for i in range(4):
 for j in range(4):
  x=1320+i*34;y=914+j*32;box(x,y,24,24,wh,gray,3,1.2);dot(x+12,y+12,['#F4A354','#B072B7','#4C9FAA','#50B297'][i],7)
for x in [962,1540]:
 line(p,(x,820),(x,978));dot(x,820,p);line(g,(x,989),(x,1090));dot(x,1090,g)
 for y in [978,989]:line(ink,(x-18,y),(x+18,y),w=3)
line(wh,(937,930),(990,930),w=11);line(d,(894,930),(1090,930));box(1090,921,58,18,wh,ink);line(d,(1148,930),(1210,930))
mid(1119,891,'R2   330 Ω',16);mid(1119,912,'near DIN',14,gray,'r')
txt(990,986,'C1   100 nF',16);txt(990,1009,'near U1',14,gray,'r');txt(990,1030,'pins 14 and 7',14,gray,'r')
txt(1511,973,'+',18,p);mid(1585,865,'C2',16);mid(1585,888,'1000 µF',15);mid(1585,910,'10 V',15);mid(1585,933,'optional',14,gray,'r')
txt(92,912,'U1   /   DIP-14',17);txt(92,937,'Top view',15,gray,'r')
box(246,854,65,194,ink,None,4);dot(278,854,wh,9);dot(256,867,wh,3)
for i in range(7):
 y=877+i*25
 for x,z,num in [(235,218,i+1),(311,339,14-i)]:
  box(x,y-4,11,8,gray);mid(z,y+5,str(num),14,ink)
line(ink,(32,1128),(1648,1128),w=1.5)
txt(43,1157,'ASSEMBLY',15,v);txt(140,1157,'Disconnect power before soldering. U1 needs 4.5–5.5 V. C1 and C2 are across the supply. Check current under load before enabling RGB.',15,ink,'r')
txt(1628,1157,'EC11   /   SPI   /   USB',15,gray,'b','right')
c.save()
