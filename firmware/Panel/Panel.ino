// ZIUT EC11 v3.1 | Windows app v3, protocol EC11/3
// Spotify35: ESP32-S3 native USB CDC. Enable outputs after checking power.
#define USE_LCD 1
#define USE_RGB 1
#include <Arduino.h>
#include <cstring>
#include <cstdlib>
#include <cstdio>
#if USE_LCD
#include <Arduino_GFX_Library.h>
Arduino_DataBus *bus = new Arduino_ESP32SPI(9,10,12,11,GFX_NOT_DEFINED);
Arduino_GFX *lcd = new Arduino_ILI9488_18bit(bus,8,1,false);
bool displayReady=false;
#endif
#if USE_RGB
#include <Adafruit_NeoPixel.h>
Adafruit_NeoPixel matrix(16,5,NEO_GRB+NEO_KHZ800);
#endif
static uint16_t bg=0;
static unsigned expected=0;
static char rx[280];
static unsigned used=0;
static uint32_t heard=0;
static bool idle=false;
static int lastProgress=-1, lastPlay=-1;
static uint32_t ledColor=0;
static uint16_t pixels[192*3];
static void glow(uint32_t value){
 if(value==ledColor)return;
 ledColor=value;
#if USE_RGB
 matrix.fill(matrix.Color(((value>>16)&255)*12/255,((value>>8)&255)*12/255,(value&255)*12/255),0,16);
 matrix.show();
#endif
}
static bool statsMode=false, awaitingMusic=false;
static int volumePct=-1;
static bool muted=false;
static int readings[7]={-1,-1,-1,-1,-1,-1,0};
static uint32_t lastStats=0,lastVol=0;
static void labelAt(int x,int y,int size,unsigned ink,const char* s){
#if USE_LCD
 if(!displayReady)return;
 lcd->setTextSize(size);lcd->setTextColor(ink);lcd->setCursor(x,y);lcd->print(s);
#endif
}
#if USE_LCD
// Standby art, 117 x 120 logical pixels. Each row has start, end (exclusive),
// then runs: 3 high bits = length minus one, 5 low bits = RGB565 palette index.
// Constants live in flash. Reuse the album row buffer, never a full screen.
static const uint16_t catPalette[]={
 0x0000,0x9d1f,0xa53f,0x5a92,0x1043,0x0822,0x1885,0x2928,
 0x62f4,0x89cc,0x3147,0x28a5,0x7bf9,0x3169,0xde9c,0x94bd,
 0x51eb,0xd310,0x2907,0x318b,0xd2f0,0x20e6,0xff9e,0xff5e,
 0x93b4,0xbaa8,0xfd25,0xfe08,0xb557,0xf164,0xfd40,
};
static const uint8_t catRuns[]={
 88,90,33,87,90,1,2,3,37,91,1,2,1,2,224,224,224,224,224,96,66,4,5,2,
 37,91,2,6,5,0,34,224,224,224,224,192,6,7,1,2,8,5,9,5,2,36,91,33,
 101,7,33,224,224,224,224,128,1,34,32,10,9,34,36,89,1,37,41,11,37,12,1,13,
 224,224,224,224,0,13,2,1,13,0,5,4,9,14,35,89,2,1,5,137,5,32,15,34,
 224,224,224,128,5,2,1,96,16,41,14,35,93,2,4,0,169,32,37,2,1,224,224,224,
 64,3,1,2,5,32,5,0,73,14,64,2,35,93,2,0,5,169,11,96,34,224,224,32,
 66,96,3,33,5,64,37,73,2,6,0,34,34,93,5,2,5,233,5,0,37,0,34,224,
 160,65,2,5,96,33,8,160,137,98,34,93,37,0,81,169,32,37,0,2,15,224,96,1,
 34,18,7,96,15,2,19,128,37,105,17,41,0,2,34,93,5,0,10,49,20,17,137,37,
 32,37,2,12,224,2,65,21,50,5,64,66,5,128,5,105,84,9,5,2,33,93,19,1,
 0,17,20,17,20,17,20,105,11,5,32,5,32,1,3,5,128,33,34,7,82,15,2,33,
 40,224,73,116,9,5,2,33,93,19,2,5,17,52,17,52,17,137,160,2,8,96,65,0,
 3,39,18,0,2,1,2,1,0,5,128,37,73,148,9,0,2,33,93,19,21,16,49,84,
 81,105,5,160,19,1,32,33,4,5,7,18,71,18,71,2,79,64,5,0,73,17,20,17,
 84,0,1,2,33,92,19,21,17,20,17,52,177,73,192,2,65,36,50,39,18,103,50,7,
 3,79,32,37,0,37,0,5,0,52,0,1,33,92,19,21,17,180,145,11,9,5,160,5,
 2,1,21,4,82,39,18,167,18,7,18,8,12,15,18,7,0,37,0,6,16,84,0,1,
 33,92,19,18,180,17,11,10,11,32,5,0,5,128,5,0,4,21,50,5,6,7,18,7,
 18,167,4,21,50,7,3,8,3,0,5,0,10,148,0,1,32,92,5,2,18,17,148,101,
 0,165,32,69,146,5,0,7,50,7,50,103,0,5,0,5,0,5,72,0,9,148,0,1,
 32,92,4,15,0,17,180,81,52,0,165,0,39,178,32,7,18,21,6,167,32,5,0,37,
 0,69,10,9,52,9,0,1,32,92,5,15,5,180,81,9,37,32,5,32,4,242,82,5,
 82,0,7,50,39,19,5,224,32,5,52,9,5,1,32,92,5,12,5,17,212,0,197,242,
 146,5,0,50,5,0,21,18,39,13,6,5,224,5,0,52,10,34,32,91,5,15,5,17,
 116,17,6,5,0,37,0,38,50,7,242,114,7,0,5,18,64,103,19,5,32,37,0,5,
 0,5,64,17,5,2,32,91,4,15,0,17,116,4,197,0,37,7,242,146,37,0,5,64,
 18,39,13,0,37,6,99,5,0,69,0,2,32,91,4,12,5,17,116,0,41,133,0,5,
 7,242,178,21,96,5,0,5,39,19,5,0,5,163,133,1,32,91,5,15,5,148,17,20,
 0,165,242,242,18,37,32,5,32,5,6,19,0,5,16,227,5,0,13,2,32,91,4,34,
 5,17,116,5,32,37,32,7,242,242,18,101,7,32,5,0,13,5,227,67,0,19,2,32,
 93,5,34,5,17,52,9,0,69,0,4,242,13,147,39,229,39,4,0,37,19,131,16,0,
 4,5,4,18,7,18,2,1,4,33,93,19,2,5,10,20,101,0,5,39,178,3,8,227,
 3,8,3,0,101,21,39,18,37,67,7,0,37,18,53,82,16,51,2,33,94,19,2,5,
 11,20,69,32,4,39,82,39,13,227,163,6,36,5,4,71,4,5,3,69,0,7,117,82,
 13,51,15,1,33,95,19,1,32,5,96,5,6,7,178,227,3,232,3,0,5,39,6,18,
 0,3,0,69,21,18,85,114,16,51,34,33,96,13,2,160,37,7,146,21,227,35,0,5,
 0,5,0,69,0,37,7,18,22,18,21,18,5,0,146,117,50,6,4,0,5,2,1,33,
 98,7,1,160,5,103,6,5,19,35,7,5,0,6,21,82,21,18,21,82,133,0,50,54,
 18,21,5,50,21,50,53,4,160,69,0,2,15,32,99,5,2,15,128,5,18,7,82,5,
 18,13,4,5,0,5,6,242,18,149,4,37,50,22,23,53,0,21,70,128,5,0,10,0,
 68,0,37,3,15,32,100,3,2,6,5,96,6,7,18,6,4,37,32,37,0,4,242,18,
 181,38,5,50,22,23,24,21,5,128,25,58,11,32,25,0,4,53,2,3,8,3,2,15,
 32,100,34,6,128,39,18,0,229,21,242,50,36,5,96,5,21,6,22,55,21,5,32,121,
 58,10,32,26,0,4,53,162,30,96,16,34,37,64,69,0,229,224,192,22,0,57,0,53,
 22,119,5,4,32,250,0,4,21,82,1,29,97,2,1,128,37,0,69,4,117,4,37,0,
 5,32,26,153,122,32,4,26,0,5,53,22,151,14,5,64,59,90,0,6,53,50,21,7,
 1,28,98,2,1,5,0,5,64,37,0,67,18,85,18,21,18,69,32,154,27,90,27,10,
 11,26,32,5,21,247,55,37,128,5,53,146,33,27,98,33,37,0,69,0,37,67,117,82,
 21,38,37,64,26,27,26,59,90,27,26,32,6,53,22,215,46,22,165,21,18,53,50,5,
 39,1,26,99,66,15,2,15,1,69,99,21,82,21,18,21,50,117,4,37,0,26,187,32,
 37,53,22,87,105,52,5,55,22,149,50,85,37,7,19,2,31,100,1,4,0,5,99,82,
 21,50,245,117,32,101,0,5,0,85,119,4,9,49,52,5,28,87,8,85,13,56,214,14,
 2,30,97,2,1,5,4,131,18,53,50,245,149,6,197,85,28,215,5,41,5,151,85,6,
 36,5,0,5,32,15,29,97,34,4,5,227,35,245,245,245,247,55,32,215,6,21,70,5,
 96,1,29,98,34,5,227,35,37,149,102,28,182,149,18,22,247,87,5,247,21,151,69,0,
 2,28,98,2,1,0,7,195,7,69,4,53,18,4,22,60,56,16,18,85,18,117,36,14,
 247,119,5,247,21,18,69,0,88,28,2,28,90,2,8,131,0,133,0,5,85,23,13,53,
 18,181,6,150,14,247,183,0,3,215,50,5,28,84,2,3,8,3,8,5,0,37,128,5,
 53,18,6,21,18,149,23,22,55,21,38,85,247,119,69,0,5,0,55,27,116,34,53,32,
 5,224,37,0,85,18,53,18,55,22,18,85,18,21,18,55,22,247,55,32,119,14,32,25,
 154,25,246,246,182,11,29,30,27,117,2,96,4,15,224,5,64,5,0,21,6,55,18,21,
 18,53,18,85,23,22,21,24,247,0,4,247,0,186,25,246,246,150,25,29,26,29,26,32,
 116,1,15,0,37,96,69,64,5,23,22,37,18,117,50,55,39,6,247,0,22,247,23,0,
 217,28,238,238,110,28,11,29,30,32,85,2,4,0,37,128,5,96,14,36,37,117,18,55,
 13,7,21,7,247,247,119,37,31,88,1,2,47,1,2,15,37,192,4,0,5,32,53,18,
 21,22,6,114,247,247,87,22,96,7,1,31,87,12,96,66,0,5,0,5,224,64,14,22,
 6,21,82,22,247,247,55,0,5,0,5,0,21,2,38,86,98,0,5,32,5,160,5,14,
 16,18,53,18,21,119,56,247,87,22,37,64,15,1,41,84,65,2,5,0,5,128,5,14,
 32,37,21,87,88,87,56,183,37,0,37,15,1,43,84,13,33,37,128,37,0,69,6,18,
 53,16,24,60,88,22,87,18,5,0,69,32,1,2,43,81,1,2,192,5,0,69,0,133,
 16,248,69,32,5,32,8,42,82,2,15,0,69,96,3,88,37,32,5,0,5,16,248,5,
 0,5,24,3,0,5,0,7,2,41,83,1,34,1,2,0,5,128,5,184,11,10,6,0,
 248,6,88,36,21,18,7,33,43,84,2,1,8,5,32,37,32,5,0,5,248,248,87,4,
 5,4,82,7,1,2,42,84,66,128,165,87,248,88,14,151,5,6,50,71,2,41,85,66,
 96,37,21,18,37,22,215,184,28,247,21,50,7,12,13,15,18,41,85,34,160,50,21,5,
 10,87,22,183,14,56,215,22,87,4,39,8,34,13,40,83,1,2,37,64,4,114,6,55,
 60,16,22,183,28,22,215,0,8,14,23,22,5,7,13,2,40,84,2,32,1,0,5,0,
 6,7,114,32,37,22,247,247,23,5,0,5,23,32,13,19,2,40,84,1,0,2,1,69,
 146,5,4,69,247,247,55,69,0,69,19,2,42,84,1,2,32,39,114,5,21,18,6,5,
 55,6,247,119,11,87,5,128,19,2,42,84,2,1,8,50,39,178,6,5,23,3,6,247,
 151,6,55,64,69,0,2,41,82,65,8,82,7,210,5,24,5,247,183,4,14,23,96,5,
 1,41,83,34,15,8,114,39,146,5,32,247,183,4,5,23,0,5,64,34,17,83,147,12,
 66,1,224,128,2,33,5,8,50,7,242,4,32,119,4,247,23,4,0,5,64,37,34,13,
 83,5,77,162,15,82,39,8,19,224,21,1,15,37,3,8,18,0,5,50,7,178,5,87,
 28,16,247,23,4,5,0,69,6,19,15,2,12,83,3,12,98,111,19,114,7,18,8,15,
 5,192,1,2,5,32,5,8,19,5,32,5,6,178,5,0,23,24,4,183,22,28,23,28,
 5,0,5,4,6,18,7,8,0,2,11,84,14,1,66,35,242,18,39,18,16,2,1,15,
 96,15,1,13,101,21,8,7,6,5,32,5,7,114,21,5,23,0,16,183,22,28,23,24,
 5,0,21,7,18,7,18,8,5,34,10,84,98,6,7,242,114,7,18,39,18,128,34,0,
 5,96,40,18,7,0,69,6,114,0,37,215,22,5,22,0,5,7,114,7,8,32,2,7,
 84,1,32,33,15,7,242,210,7,50,3,19,64,33,4,37,0,37,0,5,8,18,39,5,
 0,69,114,37,215,22,37,0,178,40,0,5,2,6,85,2,1,0,34,1,210,5,242,114,
 35,64,1,2,37,0,101,0,8,114,5,0,37,0,82,5,0,215,22,0,5,210,8,0,
 37,1,7,5,85,34,32,33,178,7,32,242,50,7,18,7,3,64,33,0,197,40,114,5,
 32,37,50,37,55,22,87,32,5,242,8,96,13,4,85,66,0,34,7,146,5,32,5,21,
 18,69,50,39,114,3,64,1,229,37,8,114,21,18,69,0,18,37,23,22,4,87,0,5,
 0,210,3,8,5,64,19,4,85,66,0,1,15,146,37,224,5,21,71,18,39,3,64,1,
 5,0,197,0,8,210,6,37,0,37,55,0,87,0,5,242,3,8,0,5,32,1,4,85,
 66,33,114,7,224,128,18,71,18,3,16,32,33,229,0,5,40,210,6,0,37,0,23,5,
 0,22,55,0,5,210,7,16,8,32,5,0,12,4,89,1,34,1,146,7,5,224,128,39,
 18,7,3,19,32,2,175,37,0,37,3,8,242,18,37,64,24,55,32,5,210,40,0,5,
 64,12,98,2,92,1,0,66,178,224,128,37,39,18,7,3,32,2,1,207,0,69,40,242,
 50,69,0,24,23,0,37,242,40,5,0,69,0,69,13,66,2,94,34,1,34,7,114,0,
 5,128,37,160,18,7,18,71,0,2,1,2,21,39,18,13,72,69,3,8,242,82,32,88,
 69,242,40,69,0,37,0,5,4,39,66,3,2,95,98,7,82,7,18,128,37,35,37,64,
 5,7,50,7,5,0,7,1,2,18,39,18,39,0,5,40,37,72,242,50,37,88,0,5,
 242,18,40,32,133,167,34,1,2,96,1,34,1,7,18,7,18,7,4,5,0,5,35,5,
 67,128,21,50,21,32,5,2,3,18,135,18,7,101,0,5,19,8,242,82,5,56,37,7,
 242,40,19,133,21,231,16,2,15,2,96,1,2,35,71,50,5,32,163,5,32,5,0,69,
 96,4,15,21,7,18,199,0,5,0,37,19,8,242,50,21,0,56,37,242,18,8,3,101,
 32,231,71,1,2,95,34,167,18,0,37,163,224,96,1,12,231,39,18,101,13,8,242,82,
 5,56,37,242,18,8,3,133,45,231,12,1,2,95,34,167,64,195,32,37,192,34,50,199,
 18,71,69,19,40,242,50,0,13,24,37,242,18,8,19,0,69,77,7,13,199,15,2,96,
 34,167,37,227,224,32,34,6,21,7,18,231,39,69,0,5,8,242,50,5,0,24,5,0,
 242,18,8,19,0,5,0,5,7,45,231,39,1,0,97,13,32,1,103,50,5,6,227,3,
 0,6,192,1,5,11,50,71,50,7,18,103,0,101,8,242,50,32,28,5,7,242,18,8,
 19,5,0,37,45,7,13,5,231,2,1,0,97,34,0,1,199,163,0,67,5,8,224,2,
 19,50,103,32,71,18,7,18,69,0,8,3,242,18,37,0,5,242,18,40,21,32,5,109,
 32,231,7,1,0,97,34,0,2,199,131,5,0,67,0,8,192,2,1,7,50,71,0,5,
 0,71,50,7,69,0,8,3,242,21,101,242,18,8,5,0,37,39,45,4,0,4,231,7,
 1,0,98,2,1,2,1,199,99,32,5,18,67,8,192,2,12,114,7,133,39,82,5,64,
 8,3,210,21,18,101,242,18,8,5,32,5,13,71,5,231,71,2,1,0,98,1,2,3,
 2,3,167,67,69,0,7,35,19,40,128,34,114,7,0,133,7,146,69,0,3,21,114,21,
 82,101,18,53,178,8,69,0,7,45,37,18,231,71,1,0,98,34,67,18,167,35,0,37,
 18,21,35,7,8,44,64,33,7,82,7,0,5,0,101,0,5,114,0,69,3,18,53,82,
 85,101,18,21,210,8,5,0,5,71,21,32,231,103,2,1,98,2,99,167,19,3,32,5,
 7,50,3,7,21,8,12,64,2,1,114,0,165,0,5,0,114,5,32,5,8,149,18,85,
 0,69,18,53,178,8,5,32,71,5,32,167,5,0,103,2,1,98,2,3,19,35,199,64,
 5,18,71,18,7,18,44,0,15,1,114,21,229,37,0,114,0,5,0,4,117,82,85,37,
 0,18,21,18,117,50,8,5,32,7,13,96,167,0,37,71,2,1,98,2,1,21,67,167,
 96,5,18,71,50,7,44,1,19,114,21,197,0,69,0,82,0,37,4,11,85,22,55,53,
 18,69,18,149,50,40,5,0,5,6,5,96,135,128,7,34,2,97,2,8,4,35,5,135,
 5,96,5,103,50,21,12,1,6,5,82,21,229,101,82,5,0,5,4,11,85,22,87,21,
 28,37,0,18,149,19,55,5,0,165,0,135,4,5,64,37,2,2,97,34,32,5,32,103,
 5,128,135,82,3,5,0,82,21,32,229,37,0,50,0,5,0,5,14,7,18,3,183,69,
 18,53,7,23,18,22,55,197,32,18,103,4,5,96,5,2,3,97,1,2,5,96,103,160,
 71,114,5,0,5,18,21,50,32,229,37,0,5,18,21,5,0,5,14,18,28,215,69,18,
 53,183,0,133,32,135,13,160,5,2,4,97,2,15,96,5,71,128,37,39,114,5,32,18,
 5,50,0,229,69,0,5,18,21,37,0,28,247,23,69,22,6,21,183,229,135,192,33,2,
 96,2,32,2,5,128,18,7,192,5,114,6,37,0,18,32,50,229,133,0,21,69,28,247,
 23,69,22,247,0,5,0,37,0,5,0,103,160,37,1,2,96,34,1,2,15,0,5,96,
 5,224,5,0,50,128,4,0,5,21,5,64,229,37,21,0,5,0,28,247,23,69,22,247,
 37,32,37,0,7,18,39,5,192,34,3,95,2,47,1,15,224,224,192,5,32,6,32,197,
 0,229,0,22,247,69,22,247,128,5,4,39,21,6,160,5,33,3,94,2,224,224,224,192,
 37,0,168,37,0,69,0,69,22,247,0,37,22,247,37,32,5,0,7,18,7,224,2,1,
 4,92,2,12,5,224,224,224,96,37,0,5,0,3,104,0,229,22,247,23,37,22,247,37,
 32,5,18,39,160,69,5,94,2,224,224,224,96,119,5,0,37,21,72,229,22,247,23,37,
 22,119,110,0,5,64,39,37,32,37,183,5,96,33,37,224,224,192,22,215,5,0,37,72,
 0,165,28,16,51,77,87,37,22,87,7,13,19,45,5,64,5,64,37,0,247,55,6,97,
 2,1,224,224,192,10,247,55,5,32,5,21,18,133,0,5,16,151,24,28,23,37,22,55,
 24,22,183,5,0,5,96,16,28,247,87,7,97,2,1,0,37,224,224,64,247,119,37,0,
 197,247,87,0,5,22,247,87,32,69,0,56,247,5,55,8,98,1,34,4,69,224,192,87,
 4,119,22,151,5,0,133,0,24,247,119,5,247,151,6,5,0,5,56,14,119,5,119,5,
 55,10,98,98,0,133,224,32,55,5,119,28,10,151,16,133,32,55,22,151,22,119,37,151,
 22,119,28,55,0,5,120,151,5,87,5,55,13,98,34,1,2,1,2,33,5,224,55,4,
 119,5,183,28,165,87,6,119,22,5,119,37,151,14,28,87,16,24,23,37,152,119,5,87,
 5,55,19,98,1,224,32,55,4,119,5,151,88,101,0,55,0,22,119,5,151,37,183,0,
 28,55,16,0,23,5,0,184,87,5,87,5,55,29,97,5,24,23,4,119,5,119,99,69,
 0,5,55,0,22,119,5,151,4,0,183,5,24,55,13,0,23,0,5,32,16,88,87,5,
 87,0,22,31,81,22,4,28,86,5,118,224,0,55,0,22,119,5,151,37,4,54,87,0,
 24,55,16,0,22,5,52,79,23,0,10,119,5,24,87,160,87,4,24,55,37,
};
constexpr int catW=117,catH=120,catX=(480-2*catW)/2,catY=14;
constexpr int smokeX=catX+2*107, smokeBottom=catY+2*48;
constexpr int smokeW=36, stripH=16, smokeH=80;
static_assert(4*catW<=int(sizeof(pixels)/sizeof(*pixels)), "cat row too large");
static_assert(smokeW*stripH<=int(sizeof(pixels)/sizeof(*pixels)), "strip too large");
static uint16_t catOffset=0;
static uint8_t catRow=0, smokePhase=0, smokeStrip=0;
static uint32_t lastSmoke=0;

static void waitingScreen(){
 if(!displayReady)return;
 lcd->fillScreen(0);
 static const char msg[]="Waiting for Spotify";
 constexpr int size=3, inkWidth=(6*(sizeof(msg)-1)-1)*size;
 labelAt((480-inkWidth)/2,274,size,0x67f2,msg);
 catOffset=0;catRow=0;smokePhase=0;smokeStrip=0;
 lastSmoke=millis()-130;
}

static void drawCatRow(){
 int first=catRuns[catOffset++],end=catRuns[catOffset++];
 int width=(end-first)*2;
 int col=0;
 while(col<width){
  uint8_t code=catRuns[catOffset++];
  uint16_t color=catPalette[code&31];
  for(int n=1+(code>>5);n>0;n--){pixels[col++]=color;pixels[col++]=color;}
 }
 if(width){
  memcpy(pixels+width,pixels,width*sizeof(*pixels));
  lcd->draw16bitRGBBitmap(catX+2*first,catY+2*catRow,pixels,width,2);
 }
 ++catRow;
}

// One small strip per pass so the encoder and USB stay responsive.
// The strip is entirely in the black area just above the ember.
static void drawSmokeStrip(){
 static const int8_t wave[32]={0,2,4,6,7,8,9,10,10,10,9,8,7,6,4,2,
                             0,-2,-4,-6,-7,-8,-9,-10,-10,-10,-9,-8,-7,-6,-4,-2};
 static const uint16_t haze[]={0,0x1083,0x18e5,0x2947,0x39ca,0x524c,0x6310,0x7bb3,0x94b7,0xb5bc};
 memset(pixels,0,smokeW*stripH*sizeof(*pixels));
 int base=smokeStrip*stripH;
 for(int y=0;y<stripH;y+=2){
  int rise=(base+y)/2;
  int phase=(rise+32-smokePhase)&31;
  int drift=wave[phase]*(rise+9)/90+wave[(2*phase+5)&31]/6;
  int x=8+drift+rise/14;
  int level=9-rise/5+wave[(phase+11)&31]/6;
  if(level>9)level=9;
  for(int j=-1;j<=1;j++){
   int strength=level-(j==0?0:(j<0?4:3));
   if(strength<=0)continue;
   int at=(stripH-y-2)*smokeW+2*(x+j);
   pixels[at]=pixels[at+1]=pixels[at+smokeW]=pixels[at+smokeW+1]=haze[strength];
  }
 }
 lcd->draw16bitRGBBitmap(smokeX,smokeBottom-base-stripH,pixels,smokeW,stripH);
 if(++smokeStrip==smokeH/stripH){
  smokeStrip=0;
  lcd->fillRect(smokeX+16,smokeBottom+2,2,2,(smokePhase&8)?0xff88:0xfd60);
  smokePhase=(smokePhase+1)&31;
 }
}
static void waitingTick(){
 if(!displayReady || !idle || statsMode || awaitingMusic || Serial.available())return;
 if(catRow<catH){drawCatRow();return;}
 if(!smokeStrip){
  const uint32_t now=millis();
  if(now-lastSmoke<130)return;
  lastSmoke=now;
 }
 drawSmokeStrip();
}
#endif

static void drawVolume(){
#if USE_LCD
 if(!displayReady || (!statsMode && (idle || awaitingMusic)))return;
 uint16_t base=statsMode?0x0863:bg;
 lcd->fillRect(218,252,258,28,base);
 uint16_t col=muted?0xfae8:0x67f2;
 labelAt(224,258,2,col,muted?"MUTE":"VOL");
 lcd->fillRect(280,262,119,8,0x4208);
 if(volumePct>0)lcd->fillRect(280,262,(119*volumePct+50)/100,8,col);
 char text[12]="--";
 if(volumePct>=0)snprintf(text,sizeof(text),"%d%%",volumePct);
 labelAt(411,258,2,0xffff,text);
#endif
}
static void meter(int i,int v){
#if USE_LCD
 if(!displayReady || !statsMode || i<0 || i>=6)return;
 int x=(i%2)?252:16, y=40+69*(i/2);
 const char* names[]={"CPU TEMP","GPU TEMP","CPU FAN","GPU FAN","CPU LOAD","RAM"};
 const char *name=(i==2 && !readings[6])?"FAN / SYS":names[i];
 lcd->fillRect(x,y,212,61,0x10e5);
 labelAt(x+10,y+6,2,0x67f2,name);
 char s[20]="--";
 if(v>=0)snprintf(s,sizeof(s),"%d%s",v,i<2?" C":i<4?" RPM":"%");
 labelAt(x+10,y+29,3,v<0?0x8c71:0xffff,s);
#endif
}
static void statsScreen(){
#if USE_LCD
 if(!displayReady)return;
 lcd->fillScreen(0x0863);
 labelAt(16,10,2,0xffff,"PC MONITOR");
 labelAt(270,12,1,0xbdf7,"5 s  /  back to Spotify");
 for(int i=0;i<6;i++)meter(i,readings[i]);
 labelAt(16,258,2,0x67f2,"SPOTIFY");
 labelAt(16,293,1,0xbdf7,"--  unavailable  |  temperatures and RPM from LibreHardwareMonitor");
 drawVolume();
#endif
}
static void setView(bool pc){
 statsMode=pc;
 if(pc){statsScreen();Serial.println("VIEW PC");}
 else{
  // Request a full redraw from the host instead of keeping a framebuffer.
  awaitingMusic=!idle;lastPlay=lastProgress=-1;
#if USE_LCD
  if(idle)waitingScreen();
  // During a track keep the PC image until the host sends T or I.
#endif
  Serial.println("VIEW MUSIC");
 }
}
static void updateStats(int *v){
 bool rename=readings[6]!=v[6];readings[6]=v[6];
 for(int i=0;i<6;i++){
  if(readings[i]!=v[i] || (i==2 && rename)){
   readings[i]=v[i];meter(i,v[i]);
  }
 }
}
static bool parseFields(char* s,int* vals,int count){
 for(int i=0;i<count;i++){
  char *end=nullptr;
  if(!*s)return false;
  long v=strtol(s,&end,10);
  if(end==s||v< -1||v>99999)return false;
  vals[i]=(int)v;
  if(i==count-1)return *end==0;
  if(*end!='|')return false;
  s=end+1;
 }
 return false;
}

static void standby(){
 glow(0);
 if(idle && !awaitingMusic)return;
 awaitingMusic=false;idle=true; lastPlay=lastProgress=-1;
 if(statsMode)return;
#if USE_LCD
 waitingScreen();
#endif
}
static int digit16(char a){
 if(a>='0'&&a<='9')return a-'0';
 if(a>='A'&&a<='F')return a-'A'+10;
 return -1;
}
static void packet(char *p,unsigned n){
 if(!n)return;
 if(!strcmp(p,"?EC11")){standby();Serial.println("EC11/3");Serial.println(statsMode?"VIEW PC":"VIEW MUSIC");return;}
 if(*p=='V'){
  int v[2];
  if(!parseFields(p+1,v,2)||v[0]>100||v[1]<0||v[1]>1)return;
  lastVol=millis();
  if(volumePct!=v[0]||muted!=(bool)v[1]){
   volumePct=v[0];muted=v[1];drawVolume();
  }
  return;
 }
 if(*p=='M'){
  int v[7];
  if(!parseFields(p+1,v,7)||v[0]>200||v[1]>200||v[4]>100||v[5]>100||v[6]<0||v[6]>1)return;
  lastStats=millis();updateStats(v);return;
 }
 if(!strcmp(p,"I")){standby();return;}
 if(*p=='T' && n>=8){
  uint32_t c=0;
  for(int i=1;i<=6;i++){int d=digit16(p[i]);if(d<0)return;c=(c<<4)|d;}
  p+=6;
  bg=((((c>>16)&255)*40/100>>3)<<11)|((((c>>8)&255)*40/100>>2)<<5)|((c&255)*40/100>>3);
  expected=0;
  char *split=strchr(p+1,'|'); if(!split)return;
  *split++=0;idle=false;awaitingMusic=false;heard=millis();lastPlay=lastProgress=-1;
#if USE_LCD
  if(displayReady && !statsMode){
  lcd->fillScreen(bg);lcd->fillRect(16,48,192,192,0x1082);
  lcd->setTextColor(0x67f2);lcd->setTextSize(2);lcd->setCursor(228,54);lcd->print("SPOTIFY");
  lcd->setTextColor(0xffff);lcd->setTextSize(3);
  for(unsigned i=0;p[i+1] && i<39;i++){
   if(i%13==0)lcd->setCursor(228,90+32*(i/13));
   lcd->write((uint8_t)p[i+1]);
  }
  lcd->setTextColor(0xbdf7);lcd->setTextSize(2);
  for(unsigned i=0;split[i]&&i<38;i++){
   if(i%19==0)lcd->setCursor(228,196+22*(i/19));
   lcd->write((uint8_t)split[i]);
  }
  drawVolume();
  }
#endif
  Serial.println("TITLE");
 }else if(*p=='A'  && n==259 && !idle){
  for(unsigned i=1;i<n;i++)if(digit16(p[i])<0)return;
  unsigned row=digit16(p[1])*16+digit16(p[2]); if(row>=64)return;
  heard=millis();
  if(row==0)expected=0;
  if(row!=expected)return;
  for(unsigned i=0;i<64;i++){
   uint16_t px=0;
   for(int j=0;j<4;j++)px=(px<<4)|digit16(p[3+4*i+j]);
   for(int j=0;j<3;j++)pixels[3*i+j]=px;
  }
  memcpy(pixels+192,pixels,384);memcpy(pixels+384,pixels,384);
#if USE_LCD
  if(displayReady && !statsMode && !awaitingMusic)lcd->draw16bitRGBBitmap(16,48+3*row,pixels,192,3);
#endif
  if(++expected==64)Serial.println("ART");else if(expected%8==0)Serial.println("BLOCK");
 }else if(*p=='S'  && n==12 && !idle){
  if(p[1]!='0'&&p[1]!='1')return;
  int progress=0;
  for(int i=2;i<6;i++){if(p[i]<'0'||p[i]>'9')return;progress=progress*10+p[i]-'0';}
  if(progress>1000)return;
  for(int i=6;i<12;i++)if(digit16(p[i])<0)return;
  int play=p[1]-'0';heard=millis();glow(play?strtoul(p+6,nullptr,16):0);
#if USE_LCD
  if(!displayReady || statsMode || awaitingMusic)return;
  if(play!=lastPlay){
   lcd->fillRect(16,257,192,22,bg);lcd->setTextSize(2);
   lcd->setCursor(16,258);lcd->setTextColor(0x67f2);lcd->print(play?"PLAY":"PAUSED");
  }
  if(lastProgress!=progress){
   lcd->fillRect(16,289,448,5,0x2104);
   if(progress>=3)lcd->fillRect(16,289,448*progress/1000,5,0x67f2);
  }
#endif
  lastPlay=play;lastProgress=progress;
 }
}
constexpr int pinA=6, pinB=7;
constexpr int stepsPerEvent=4; // try 2 if one event takes two detents
constexpr int keyPin=4;
int lastAB=0, ticks=0;
bool held=false, sampled=false, turned=false;
uint32_t changedAt=0, downAt=0, lastReport=0;
int readAB(){return 2*digitalRead(pinA)+digitalRead(pinB);}
void setup(){
 Serial.setRxBufferSize(4096);Serial.begin(115200);
 pinMode(pinA,INPUT_PULLUP);pinMode(pinB,INPUT_PULLUP);
 pinMode(keyPin,INPUT_PULLUP);
 lastAB=readAB();
#if USE_RGB
 matrix.begin();matrix.clear();matrix.show();
#endif
#if USE_LCD
 displayReady=lcd->begin(10000000);
#endif
 standby();Serial.println("BOOT");
}
void loop(){
 const uint32_t now=millis();
 static const int8_t delta[]={0,1,-1,0, -1,0,0,1, 1,0,0,-1, 0,-1,1,0};
 int ab=readAB();
 if((ab^lastAB)==3)ticks=0;
 else ticks+=delta[4*lastAB+ab];
 lastAB=ab;
 bool raw=digitalRead(keyPin)==LOW;
 if(raw!=sampled){sampled=raw;changedAt=now;}
 if(sampled!=held && now-changedAt>=25){
  held=sampled;
  if(held){downAt=changedAt;turned=false;}
  else {
   if(!turned){
    if(changedAt-downAt>=5000)setView(!statsMode);
    else Serial.println(changedAt-downAt>=700?"MUTE":"PLAY_PAUSE");
   }
   ticks=0;
  }
 }
 if((ticks>=stepsPerEvent || ticks<=-stepsPerEvent) && (held || !sampled)){
  if(held){
   if(!turned)Serial.println(ticks>0?"PREV":"NEXT");
   turned=true;
  }else Serial.println(ticks>0?"VOL -":"VOL +");
  ticks=0;
 }
 if(held && sampled && !turned && now-downAt>=5000){
  turned=true; ticks=0; setView(!statsMode);
 }
 if(now-lastStats>6500){
  int empty[7]={-1,-1,-1,-1,-1,-1,0};
  updateStats(empty);lastStats=now;
 }
 if(now-lastVol>5000 && volumePct!=-1){
  volumePct=-1;muted=false;drawVolume();
 }
 for(unsigned i=0;i<512 && Serial.available();i++){
  int a=Serial.read(); if(a<0)break;
  if(a=='\n'){
   if(used<sizeof(rx)){rx[used]=0;packet(rx,used);}
   used=0;
  }else if(a!='\r' && used<sizeof(rx))rx[used++]=(char)a;
 }
 if(!idle && millis()-heard>10000){standby();Serial.println("BOOT");}
 if(idle && ledColor && millis()-heard>10000)glow(0);
#if USE_LCD
 waitingTick();
#endif
 delay(1);
}
