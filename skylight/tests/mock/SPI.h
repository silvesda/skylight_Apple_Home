#define MSBFIRST 0
#define SPI_MODE0 0
struct SPISettings{SPISettings(int,int,int){}};
struct FakeSPI {
 std::vector<uint16_t> pixels;
 void begin(int,int,int,int){}
 void beginTransaction(SPISettings){pixels.clear();}
 void write(uint8_t){}
 void writeBytes(const uint8_t* a,size_t n){volatile unsigned x=a[n-1];(void)x;}
 void writePixels(uint16_t* a,size_t n){pixels.insert(pixels.end(),a,a+n/2);}
 void endTransaction(){}
} SPI;
