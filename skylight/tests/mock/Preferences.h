#pragma once
struct Preferences{
 static inline uint8_t s[8]={};
 static inline unsigned next=1;
 bool begin(const char*,bool){return true;}
 unsigned putUShort(const char*,unsigned short){return 2;}
 unsigned getUShort(const char*,unsigned short){return 0;}
 unsigned getUInt(const char*,unsigned){return next;}
 unsigned putUInt(const char*,unsigned n){next=n;return 4;}
 size_t getBytesLength(const char*){return s[0]?8:0;}
 size_t putBytes(const char*,void* a,size_t n){memcpy(s,a,n);return n;}
 size_t getBytes(const char*,void* a,size_t n){memcpy(a,s,n);return n;}
};
