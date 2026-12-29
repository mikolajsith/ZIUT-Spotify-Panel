#pragma once
#define GFX_NOT_DEFINED -1
struct Arduino_DataBus{};struct Arduino_ESP32SPI:Arduino_DataBus{Arduino_ESP32SPI(int,...){}};
struct Arduino_GFX {
 int x=0,y=0,size=0,art=0,fills=0,catRows=0,smoke=0,caption=0;
 uint16_t backdrop=0;
 std::vector<std::string> labels;
 bool begin(int){return true;} void fillScreen(int color){fills++;backdrop=color;}
 void fillRect(int x,int y,int w,int h,int){assert(x>=0&&y>=0&&w>=0&&h>=0&&x+w<=480&&y+h<=320);}
 void setTextSize(int n){size=n;}void setTextColor(int){}void setCursor(int a,int b){x=a;y=b;}
 void print(const char* s){
  labels.push_back(s);
  if(labels.back()=="Waiting for Spotify"){
   int ink=(6*int(labels.back().size())-1)*size;
   assert(backdrop==0 && size==3 && y==274 && x==(480-ink)/2);
   ++caption;
  }
  while(*s)write(*s++);
 }
 void write(uint8_t){x+=size*6;assert(x<=480 && y+8*size<=320);}
 void draw16bitRGBBitmap(int x,int y,uint16_t *p,int w,int h){
  assert(x>=0 && y>=0 && w>0 && h>0 && w*h<=576 && x+w<=480 && y+h<=320);
  if(w==192 && h==3){assert(x==16 && y>=48 && y<=237);art++;return;}
  assert(backdrop==0);
  if(h==2){
   assert(x>=123 && x+w<=357 && y>=14 && y+h<=254 && w%2==0);
   for(int i=0;i<w;i+=2){
    assert(p[i]==p[i+1] && p[i]==p[i+w] && p[i]==p[i+w+1]);
    if(x+i>=337 && y<110)assert(!p[i]);
   }
   catRows++;
  }else{
   assert(w==36 && h==16 && x==337 && y>=30 && y+h<=110);smoke++;
  }
 }
};
struct Arduino_ILI9488_18bit:Arduino_GFX{Arduino_ILI9488_18bit(Arduino_DataBus*,int,int,bool){}};
