// Included inside namespace panel. No credentials in the QR or USB output.
static void drawApp(){
  const auto &v=mobile::screen;
  roundBox(6,3,70,32,9,CARD);label(41,18,Back,MINT);
  label(124,18,AppTitle);
  if(v.confirm){
    label(86,66,NoAccess,0xfbaa);
    label(86,99,Device1);label(86,120,Device2);
    label(86,155,Device3,MUTED);label(86,176,Device4,MUTED);
    roundBox(6,205,160,49,12,0xfbaa);label(86,229,TurnOff,INK);
    roundBox(6,264,160,49,12,CARD);label(86,288,Abort,MINT);
    return;
  }
  if(v.ready && v.enabled){
    int n=v.side;
    if(n>0){
      roundBox(4,40,164,164,6,0xffff);
      for(int y=0;y<n;y++){
        int y0=122-2*n+y*4;
        if(y0+4<=lineY||y0>=lineY+STRIP)continue;
        for(int x=0;x<n;x++)if((v.row[y]>>x)&1)
          roundBox(86-2*n+x*4,y0,4,4,0,0);
      }
    }else label(86,120,WebSetup,MUTED);
    int len=strlen(v.address);
    int x=86-4*(len-1);
    for(int i=0;i<len;i++,x+=8){
      char c=v.address[i];
      if(c=='.')roundBox(x-1,219,2,2,0,0xffff);
      else label(x,216,*digitsS[c==':'?10:c-'0']);
    }
    label(86,246,LocalURL,MINT);
  }else{
    label(86,119,v.failed?WebFail:WaitWiFi,0xfe08);
    label(86,148,v.failed?PairAgain:WebSetup,MUTED);
  }
  roundBox(6,271,160,43,12,CARD);
  label(86,292,v.enabled?WebOff:Back,v.enabled?0xfbaa:MINT);
}
