#pragma once
#include <stdint.h>
#include <vector>
#include <deque>
#include <string>
#include <cassert>
int pins[20]={};
uint32_t t=0;
#define INPUT_PULLUP 2
#define LOW 0
void pinMode(int p,int m){assert(m==2);pins[p]=1;}
int digitalRead(int p){return pins[p];}
uint32_t millis(){return t;}
void delay(int i){t+=i;}
std::vector<std::string> events;
struct S{std::deque<unsigned char> in;void setRxBufferSize(unsigned n){assert(n==4096);}
int available(){return in.size();}int read(){if(in.empty())return -1;int ch=in.front();in.pop_front();return ch;}
void begin(int x){assert(x==115200);} void println(const char *s){events.push_back(s);}} Serial;
