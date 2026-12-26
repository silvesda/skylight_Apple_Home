// Included inside namespace panel after the drawing primitives.
static uint8_t screen=0; // light, edit, preview, daytime split
static int draftStart=0;
static day::Profile draftProfile,chosenProfile,originalProfile;
static bool draftDaily=false;
static uint32_t viewCode=0, draftCode=0;
static const Label* const stageLabels[]={&PlanOpen,&Warm,&List4,&List1,&List2,&List3,&List2,&List1,&List4,&List5,&LightsOut};
static const uint16_t colors[]={0x9d77,0xfe0c,0xfcd3,0x4e7f,0xa79f,0xff06,0xa79f,0x4e7f,0xfcd3,0xfaeb,0x9d77};
static void showTime(int cx,int cy,int minute,uint16_t color,bool big=false){
  minute=(minute+1440)%1440;
  const int d[]={minute/600,minute/60%10,10,minute%60/10,minute%10};
  const int posS[]={-17,-8,0,8,17},posB[]={-42,-22,0,22,42};
  for(int i=0;i<5;i++)
    label(cx+(big?posB[i]:posS[i]),cy,*(big?digitsB:digitsS)[d[i]],color);
}
static void clockLabel(int cx,int cy){
  if(!day::plan.storageOK)label(cx,cy,ErrSave,0xfbaa);
  else if(day::plan.localMinute<0)label(cx,cy,TimeMissing,0xfe08);
  else showTime(cx,cy,day::plan.localMinute,MUTED);
}
static void drawPlan(){
  roundBox(6,3,70,32,9,CARD);
  if(screen==1){
    label(41,18,Back,MINT);clockLabel(122,18);
    label(86,47,StartTitle,MUTED);
    for(int i=0;i<2;i++){
      int x=6+82*i;
      roundBox(x,59,77,35,10,CARD);label(x+38,76,Up,MINT);
      roundBox(x,130,77,35,10,CARD);label(x+38,146,Dn,MINT);
    }
    showTime(86,111,draftStart,0xffff,true);
    label(27,181,DawnTimes,MUTED);showTime(72,181,draftStart+30,0xffff);
    label(105,181,Dotline,MUTED);showTime(139,181,draftStart+draftProfile.evening()/60,0xffff);
    label(25,200,Finish,MUTED);showTime(72,200,draftStart+draftProfile.end()/60,0xffff);
    roundBox(6,215,159,41,11,CARD);
    label(44,235,Daily,0xffff);
    roundBox(97,221,60,29,14,draftDaily?MINT:BG);
    label(127,235,draftDaily?PlanOn:PlanOff,draftDaily?INK:MUTED);
    roundBox(6,264,65,48,11,CARD);label(38,288,Details,MINT);
    roundBox(76,264,90,48,11,MINT);label(121,288,Save,INK);
  }else if(screen==2){
    label(41,18,BackPlan,MINT);
    roundBox(83,3,83,32,9,CARD);label(124,18,Centre,MINT);
    for(int i=1;i<=day::FINISH;i++){
      int y=48+(i-1)*17;
      roundBox(8,y-4,8,8,4,colors[i]);label(62,y,*stageLabels[i],0xffff);
      showTime(138,y,draftStart+day::offset(i,draftProfile)/60,colors[i]);
    }
    roundBox(6,215,160,45,11,0xfe0c);label(86,237,Rise,INK);
    roundBox(6,267,160,45,11,0xb59f);label(86,289,Sleep,INK);
  }else{
    label(41,18,Closing,MINT);label(122,18,Allocation,MUTED);
    const Label *names[]={&Bright,&List4,&List1,&List2,&List3};
    for(int i=0;i<5;i++){
      int y=60+i*44;
      roundBox(6,y-19,35,38,9,CARD);roundBox(131,y-19,35,38,9,CARD);
      label(23,y,Dn,MINT);label(148,y,Up,MINT);
      label(86,y-9,*names[i],MUTED);
      int value=i==0?chosenProfile.total()*30:chosenProfile.q[i-1]*(i==4?30:15);
      showTime(86,y+9,value,0xffff);
    }
    roundBox(6,267,160,45,11,MINT);label(86,289,Apply,INK);
  }
}
static void planTap(sky::Radio &r,int x,int y){
  wake();
  if(!screen){
    draftStart=day::plan.s.start;draftProfile=originalProfile=day::plan.s.profile;draftDaily=day::plan.s.enabled;screen=1;return;
  }
  if(y<38 && x<81){screen--;return;}
  if(screen==3){
    if(y>=38&&y<258&&(x<50||x>122))chosenProfile.adjust((y-38)/44-1,x<50?-1:1);
    if(y>=267&&y<=312){draftProfile=chosenProfile;screen=2;}
    return;
  }
  if(screen==2){
    if(y<=38 && x>=81){chosenProfile=draftProfile;screen=3;return;}
    if(y>=215 && y<312 && (y<260 || y>=267)){
      day::plan.action(r,y<260?11:12,millis());screen=0;
    }
    return;
  }
  int delta=x<86?60:5;
  if(y>=57&&y<=96)draftStart=(draftStart+delta)%1440;
  if(y>=128&&y<=167)draftStart=(draftStart-delta+1440)%1440;
  if(y>=213&&y<=257)draftDaily=!draftDaily;
  if(y>=263&&y<=316){
    if(x<74)screen=2;
    else{
      if(!draftDaily && day::plan.s.enabled)r.discardAuto();
      // A start-only edit must preserve durations changed in the web app.
      day::plan.configure(draftStart,draftDaily,draftProfile==originalProfile?day::plan.s.profile:draftProfile);screen=0;
    }
  }
}
