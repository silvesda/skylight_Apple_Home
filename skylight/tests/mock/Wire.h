struct FakeWire{
 int x=0,y=0;
 void begin(int,int,int){}
 void setTimeOut(int){}
 void beginTransmission(int){}
 int endTransmission(){return 0;}
 void write(int){}
 size_t requestFrom(uint8_t,size_t s){return s;}
 void readBytes(uint8_t *d,int n){memset(d,0,n);d[1]=1;d[3]=171-x;d[4]=y>>8;d[5]=y&255;}
}Wire;
