const demo=(()=>{
 const sample={release:5,profile:[4,4,8,8],active:[4,4,8,8],signal:-52,last:7,sync:2,resume:1,power:1,mode:4,linked:1,home:3,clock:1085,start:390,enabled:1,energy:2,storage:1,kind:1,stage:8,hold:0,age:41700,cycle:2,bed:0,next:-1,tomorrow:0,change:1140,pending:0};
 let s={...sample};
 function stop(){
  Object.assign(s,{stage:0,age:0,hold:0,kind:0,change:-1,tomorrow:+(s.start<=s.clock),next:s.enabled?s.start:-1});
 }
 function phase(st){
  const list=offsets(s.active);
  s.stage=st;s.age=list[st-1]*60;s.mode=sceneKeys[st];s.power=1;s.hold=0;s.next=-1;
  s.change=(s.clock+list[st]-list[st-1])%1440;
 }
 return {
  action(command){
   const v=Number(command.split(' ')[1]);
   if(command.startsWith('D ')){
     const data=command.split(' ')[2],on=+data[0],profile=data.slice(1).match(/../g).map(Number);
     if(s.enabled&&!on)stop();
     Object.assign(s,{start:v,enabled:on,profile});
     if(!s.kind)stop();
   }else if(command.startsWith('K ')){
    if(v===11){s.kind=2;s.active=s.profile.slice();phase(1)}
    else if(v===12){stop();if(s.power){s.active=s.profile.slice();s.kind=3;phase(9)}}
    else if(v===9){stop();s.power=0}
    else if(v===6){
     if(!s.kind){s.kind=1;s.active=s.profile.slice();s.age=((s.clock-s.start+1440)%1440)*60}
     const age=s.age,step=offsets(s.active).filter(x=>x*60<=age).length;
     phase(step);s.age=age;s.change=(s.clock+offsets(s.active)[step]-Math.floor(age/60))%1440;
    }else{
     if(s.kind)s.hold=s.stage;
     if(v<=6)s.mode=v;
     if(v<=6||v===10)s.power=1;
    }
   }
   s.resume=+(s.kind>0||!!s.enabled&&(s.clock-s.start+1440)%1440<offsets(s.profile)[9]);
   return {...s};
  },
  reset(){s={...sample}},
  wait(){s={...sample,mode:1};stop()},
  jump(){
   if(!s.kind){s.clock=s.start;s.kind=s.enabled?1:2;s.active=s.profile.slice();phase(1);return}
   s.clock=s.change;
   if(s.stage===9){s.power=0;stop()}else phase(s.stage+1);
  }
 };
})();
