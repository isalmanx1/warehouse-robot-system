// ---------- Module 7: battery and charging ----------
class ChargingStation{
public:
 string id;
 string locationId;
 int slots;
 string* slotRobots;
 IdQueue waiting;
 ChargingStation* next;
 ChargingStation(string i,string l,int s){
  id=i;
  locationId=l;
  slots=s;
  slotRobots=new string[s];
  next=NULL;
 }
 ~ChargingStation(){
  delete[] slotRobots;
 }
 int freeSlots(){
  int c=0;
  for(int i=0;i<slots;i++){
   if(slotRobots[i]==""){
    c++;
   }
  }
  return c;
 }
 // put a robot in the first free slot
 bool putInSlot(string robotId){
  for(int i=0;i<slots;i++){
   if(slotRobots[i]==""){
    slotRobots[i]=robotId;
    return true;
   }
  }
  return false;
 }
 bool removeFromSlot(string robotId){
  for(int i=0;i<slots;i++){
   if(slotRobots[i]==robotId){
    slotRobots[i]="";
    return true;
   }
  }
  return false;
 }
};
class ChargingManager{
public:
 ChargingStation* head;
 ChargingManager(){
  head=NULL;
 }
 ~ChargingManager(){
  while(head!=NULL){
   ChargingStation* t=head;
   head=head->next;
   delete t;
  }
 }
 ChargingStation* find(string id){
  for(ChargingStation* s=head;s!=NULL;s=s->next){
   if(s->id==id){
    return s;
   }
  }
  return NULL;
 }
 // load stations: ID,LOCATION,SLOTS
 void load(string file){
  ifstream f(file.c_str());
  if(!f){
   cout<<"Cannot open "<<file<<endl;
   return;
  }
  string line;
  int loaded=0;
  while(getline(f,line)){
   line=trim(line);
   if(line==""||line[0]=='#'){
    continue;
   }
   string p[3];
   if(splitText(line,',',p,3)!=3||!isInt(p[2])){
    cout<<"Bad line skipped: "<<line<<endl;
    continue;
   }
   string sid=toUpper(p[0]);
   string lid=toUpper(p[1]);
   int slots=toInt(p[2]);
   Location* l=graph.findLocation(lid);
   if(!validId(sid,"C")||find(sid)!=NULL||l==NULL||l->type!="CHARGING"||slots<=0||slots>50){
    cout<<"Rejected charging station line: "<<line<<endl;
    continue;
   }
   ChargingStation* n=new ChargingStation(sid,lid,slots);
   if(head==NULL){
    head=n;
   }
   else{
    ChargingStation* t=head;
    while(t->next!=NULL){
     t=t->next;
    }
    t->next=n;
   }
   loaded++;
  }
  cout<<loaded<<" charging stations loaded from "<<file<<endl;
 }
 void showAll(){
  if(head==NULL){
   cout<<"No charging stations."<<endl;
   return;
  }
  for(ChargingStation* s=head;s!=NULL;s=s->next){
   cout<<s->id<<" at "<<s->locationId<<" | slots "<<s->slots<<" | free "<<s->freeSlots()<<endl;
   cout<<"    charging now: ";
   int c=0;
   for(int i=0;i<s->slots;i++){
    if(s->slotRobots[i]!=""){
     cout<<s->slotRobots[i]<<" ";
     c++;
    }
   }
   if(c==0){
    cout<<"none";
   }
   cout<<endl<<"    waiting queue: ";
   s->waiting.display();
  }
 }
 // robots with battery below 20% that are Available or Waiting for Charging
 void showNeedingCharge(){
  int c=0;
  for(Robot* r=fleet.head;r!=NULL;r=r->next){
   if(r->battery<20){
    if(c==0){
     fleet.showHeader();
    }
    fleet.showRow(r);
    c++;
   }
  }
  if(c==0){
   cout<<"No robot has battery below 20%."<<endl;
  }
 }
 // find the station for a robot, hasFree tells if it has a free slot
 // rule: nearest reachable station with a free slot, else nearest reachable station (join its queue)
 ChargingStation* chooseStation(Robot* r,bool& hasFree){
  ChargingStation* best=NULL;
  int bestDist=INF;
  hasFree=false;
  // pass 1: stations with a free slot, pass 2: any station
  for(int pass=1;pass<=2;pass++){
   for(ChargingStation* s=head;s!=NULL;s=s->next){
    if(pass==1&&s->freeSlots()==0){
     continue;
    }
    int d=distanceBetween(r->location,s->locationId);
    if(d<0){
     continue;
    }
    // robot needs enough battery for the trip to the station
    if(r->battery<legBattery(d,r->rate(),0,r->capacity)){
     continue;
    }
    if(best==NULL||d<bestDist||(d==bestDist&&s->id<best->id)){
     best=s;
     bestDist=d;
    }
   }
   if(best!=NULL){
    if(pass==1){
     hasFree=true;
    }
    return best;
   }
  }
  return NULL;
 }
 // start charging a robot at a station
 void startAtStation(Robot* r,ChargingStation* s){
  s->putInSlot(r->id);
  r->status="Charging";
  r->location=s->locationId;
  cout<<"Robot "<<r->id<<" is now Charging at "<<s->id<<" ("<<s->locationId<<")."<<endl;
 }
 // find which station queue a robot is waiting in
 ChargingStation* stationOfQueue(string robotId){
  for(ChargingStation* s=head;s!=NULL;s=s->next){
   if(s->waiting.contains(robotId)){
    return s;
   }
  }
  return NULL;
 }
 ChargingStation* stationOfSlot(string robotId){
  for(ChargingStation* s=head;s!=NULL;s=s->next){
   for(int i=0;i<s->slots;i++){
    if(s->slotRobots[i]==robotId){
     return s;
    }
   }
  }
  return NULL;
 }
 // menu option: find a station for a robot without starting anything
 void findStationFor(string robotId){
  Robot* r=fleet.find(robotId);
  if(r==NULL){
   cout<<"Robot not found."<<endl;
   return;
  }
  bool hasFree=false;
  ChargingStation* s=chooseStation(r,hasFree);
  if(s==NULL){
   cout<<"Robot "<<robotId<<" cannot reach any charging station. Handle it manually (set it Unavailable)."<<endl;
   return;
  }
  cout<<"Chosen station: "<<s->id<<" at "<<s->locationId<<", distance "<<distanceBetween(r->location,s->locationId)<<".";
  if(hasFree){
   cout<<" It has a free slot."<<endl;
  }
  else{
   cout<<" No free slot, the robot would join the queue."<<endl;
  }
 }
 // menu option: check free slot of a station
 void checkSlot(string stationId){
  ChargingStation* s=find(stationId);
  if(s==NULL){
   cout<<"Station not found."<<endl;
   return;
  }
  if(s->freeSlots()>0){
   cout<<s->id<<" has "<<s->freeSlots()<<" free slot(s)."<<endl;
  }
  else{
   cout<<s->id<<" has no free slot."<<endl;
  }
 }
 // start charging an eligible robot (battery below 20%, Available or Waiting)
 void startCharging(string robotId){
  Robot* r=fleet.find(robotId);
  if(r==NULL){
   cout<<"Robot not found."<<endl;
   return;
  }
  if(r->status!="Available"&&r->status!="Waiting for Charging"){
   cout<<"Robot is "<<r->status<<". Only Available or Waiting for Charging robots can be charged."<<endl;
   return;
  }
  if(r->battery>=20){
   cout<<"Battery is "<<fmt1(r->battery)<<"%, charging is only for robots below 20%."<<endl;
   return;
  }
  if(stationOfQueue(robotId)!=NULL){
   cout<<"Robot is already waiting in a queue."<<endl;
   return;
  }
  bool hasFree=false;
  ChargingStation* s=chooseStation(r,hasFree);
  if(s==NULL){
   cout<<"Robot "<<robotId<<" cannot reach any charging station. Handle it manually (set it Unavailable)."<<endl;
   return;
  }
  if(hasFree){
   startAtStation(r,s);
  }
  else{
   addToQueue(r,s);
  }
 }
 void addToQueue(Robot* r,ChargingStation* s){
  s->waiting.enqueue(r->id);
  r->status="Waiting for Charging";
  cout<<"No free slot. Robot "<<r->id<<" is waiting in the queue of "<<s->id<<"."<<endl;
 }
 // finish charging: battery 100%, free the slot, then start the next robot in the queue
 void completeCharging(string robotId){
  Robot* r=fleet.find(robotId);
  if(r==NULL){
   cout<<"Robot not found."<<endl;
   return;
  }
  ChargingStation* s=stationOfSlot(robotId);
  if(r->status!="Charging"||s==NULL){
   cout<<"Robot is not charging."<<endl;
   return;
  }
  s->removeFromSlot(robotId);
  r->battery=100;
  r->status="Available";
  cout<<"Robot "<<robotId<<" fully charged (100%) and Available at "<<s->locationId<<"."<<endl;
  if(!s->waiting.isEmpty()){
   Robot* nextRobot=fleet.find(s->waiting.dequeue());
   if(nextRobot!=NULL){
    startAtStation(nextRobot,s);
   }
  }
 }
 // take a robot out of the waiting queue, status goes back to Available
 void removeFromQueue(string robotId){
  Robot* r=fleet.find(robotId);
  ChargingStation* s=stationOfQueue(robotId);
  if(r==NULL||s==NULL){
   cout<<"That robot is not in any charging queue."<<endl;
   return;
  }
  s->waiting.removeId(robotId);
  r->status="Available";
  cout<<"Robot "<<robotId<<" removed from the queue of "<<s->id<<" and is Available."<<endl;
 }
};
ChargingManager stations;
