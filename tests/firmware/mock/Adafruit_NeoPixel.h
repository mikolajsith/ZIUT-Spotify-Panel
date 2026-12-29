#define NEO_GRB 0
#define NEO_KHZ800 0
struct Adafruit_NeoPixel {
 uint32_t last;
 Adafruit_NeoPixel(int n,int pin,int){assert(n==16 && pin==5);}
 void begin(){}
 void show(){}
 void clear(){last=0;}
 uint32_t Color(int r,int g,int b){assert(r<=12 && g<=12 && b<=12);return (r<<16)|(g<<8)|b;}
 void fill(uint32_t c,int a,int n){assert(a==0&&n==16);last=c;}
};
