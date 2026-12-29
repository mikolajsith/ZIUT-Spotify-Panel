#include "Panel.ino"
#include <iostream>
#include <algorithm>
void feed(std::string s){
 for(char ch:s+"\r\n")Serial.in.push_back(ch);
 while(Serial.available())loop();
}
void k(int v){pins[4]=v;loop();t+=25;loop();}
void left(){for(int a:{2,0,1,3}){pins[6]=a/2;pins[7]=a%2;loop();}}
void right(){for(int a:{1,0,2,3}){pins[6]=a/2;pins[7]=a%2;loop();}}
bool label(std::string s){return std::find(lcd->labels.begin(),lcd->labels.end(),s)!=lcd->labels.end();}
void cover(){
 feed("TFFAA00"+std::string(78,'t')+"|"+std::string(78,'a'));assert(events.back()=="TITLE");
 for(int i=0;i<64;i++){char a[4];snprintf(a,4,"A%02X",i);feed(a+std::string(256,'F'));}
 assert(events.back()=="ART"&&expected==64);
 feed("S10500FFAA00");assert(ledColor==0xffaa00);
}
void runTicks(int n){while(n-->0)loop();}
void checkWaiting(){
 assert(lcd->caption==1 && lcd->art==0);
 int start=lcd->fills;
 runTicks(125);
 assert(catRow==catH && catOffset==sizeof(catRuns));
 assert(lcd->catRows==120 && lcd->smoke==5 && smokePhase==1);
 for(int i=0;i<32;++i){
  t=lastSmoke+129;loop();assert(smokeStrip==0);
  runTicks(5);assert(smokeStrip==0);
  feed("I");
 }
 assert(smokePhase==1 && lcd->smoke==165 && lcd->fills==start && lcd->caption==1);
 feed("V35|0");assert(lcd->labels.back()=="Waiting for Spotify");
 t+=150;loop();assert(smokeStrip==1);
 int s=lcd->smoke;
 feed("TFF0022Test|Demo");runTicks(300);assert(!idle && lcd->smoke==s);
 feed("S00010FF0022");runTicks(300);assert(!idle && !ledColor && lcd->smoke==s);
 t=heard+10001;loop();assert(idle && catRow==1 && lcd->caption==2);
 runTicks(5);assert(catRow==6);
 feed("TFF0022Test|Demo");runTicks(300);
 assert(catRow==6 && !idle && lcd->smoke==s);
 feed("I");runTicks(125);assert(catRow==catH && lcd->smoke==s+5);
 k(0);t+=5010;loop();k(1);assert(statsMode);
 s=lcd->smoke;start=lcd->fills;
 feed("I");runTicks(700);assert(lcd->fills==start && lcd->smoke==s);
 k(0);t+=5010;loop();k(1);assert(!statsMode && idle && !awaitingMusic);
 feed("I");runTicks(130);assert(lcd->fills==start+1 && lcd->smoke==s+5);
 t=UINT32_MAX-55;runTicks(5);s=lcd->smoke;
 runTicks(124);assert(lcd->smoke==s);runTicks(6);assert(lcd->smoke==s+5);
 std::cout<<"OK cat, centered caption, full smoke cycle, interrupted redraw, pause, timeout, PC return, clock rollover\n";
}
int main(){
 setup();assert(idle);feed("?EC11");assert(events[1]=="EC11/3"&&events[2]=="VIEW MUSIC");
 checkWaiting();
 events.clear();left();right();k(0);k(1);k(0);t+=750;k(1);k(0);left();left();k(1);k(0);right();t+=5200;loop();k(1);
 assert((events==std::vector<std::string>{"VOL -","VOL +","PLAY_PAUSE","MUTE","PREV","NEXT"}));assert(!statsMode);
 events.clear();cover();assert(lcd->art==64&&lastProgress==500);
 feed("V100|0");assert(volumePct==100&&!muted&&label("100%"));
 feed("V72|1");assert(volumePct==72&&muted&&label("MUTE"));
 feed("V102|0");feed("V-2|0");feed("V-1|7");feed("Vxyz|0");assert(volumePct==72&&muted);
 feed("V0|0");assert(volumePct==0&&!muted);
 events.clear();
 k(0);t=downAt+4999;loop(); assert(statsMode==false);loop();assert(statsMode);t+=700;loop();k(1);
 assert(events.size()==1&&events.back()=="VIEW PC");
 int old=lcd->fills;feed("I");assert(statsMode&&idle&&lcd->fills==old);
 feed("M68|55|1420|900|23|65|1");assert(label("68 C")&&label("1420 RPM")&&label("65%")&&label("CPU FAN"));
 feed("M68|55|1420|900|23|65|0");assert(label("FAN / SYS"));
 feed("M30|2|1");assert(readings[0]==68);
 feed("V32|0");assert(label("32%"));cover();assert(lcd->art==64&&lcd->fills==old);
 t+=6700;loop();assert(readings[0]==-1&&volumePct==-1);
 feed("S10600FFAA00");events.clear();k(0);t+=5010;loop();k(1);assert(!statsMode&&events.size()==1&&events.back()=="VIEW MUSIC");
 cover();assert(lcd->art==128&&lastProgress==500);
 feed("S00000FFAA00");assert(!ledColor);
 feed(std::string(500,'A'));feed("V42|0");assert(volumePct==42);
 feed("V-1|0");assert(volumePct==-1);
 feed("I");k(0);t+=5000;k(1);assert(statsMode);feed("?EC11");assert(events.back()=="VIEW PC");
 feed("TFF0022Nazwa|Wykonawca");
 feed("A00"+std::string(256,'0'));
 k(0);t+=5000;loop();k(1);assert(!statsMode);
 for(int i=1;i<64;i++){char a[4];snprintf(a,4,"A%02X",i);feed(a+std::string(256,'0'));}
 assert(events.back()=="ART"&&expected==64);
 feed("I");assert(idle);
 t=UINT32_MAX-4000; k(0); t+=5100;loop();k(1);assert(statsMode);
 std::cout<<"OK gestures, 5s toggle, no mute, display bounds, cover ACK, PC and standby, volume, timeout, malformed frames\n";
}
