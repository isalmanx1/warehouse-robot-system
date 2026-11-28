// ---------- Module 4: robot fleet ----------
// base class for all robots
class Robot{
public:
 string id;
 string location;
 double battery;
 double capacity;
 string status;
 string task;
 Robot* next;
 Robot(string i,string loc,double b,double c){
  id=i;
  location=loc;
  battery=b;
  capacity=c;
  status="Available";
  task="";
  next=NULL;
 }
 virtual ~Robot(){
 }
 // battery used per distance unit
 virtual double rate()=0;
 virtual string typeName()=0;
 // is the capacity allowed for this robot type
 virtual bool capacityOk()=0;
 // type eligibility rule for an order
 virtual bool canHandle(double heaviestUnit,double orderWeight)=0;
};
class Picker:public Robot{
public:
 Picker(string i,string loc,double b,double c):Robot(i,loc,b,c){
 }
 double rate(){
  return 0.20;
 }
 string typeName(){
  return "Picker";
 }
 bool capacityOk(){
  return capacity>0&&capacity<=15;
 }
 // picker cannot carry a product heavier than 5 kg
 bool canHandle(double heaviestUnit,double orderWeight){
  return heaviestUnit<=5;
 }
};
class Carrier:public Robot{
public:
 Carrier(string i,string loc,double b,double c):Robot(i,loc,b,c){
 }
 double rate(){
  return 0.25;
 }
 string typeName(){
  return "Carrier";
 }
 bool capacityOk(){
  return capacity>=15&&capacity<=30;
 }
 // no restriction
 bool canHandle(double heaviestUnit,double orderWeight){
  return true;
 }
};
class HeavyDuty:public Robot{
public:
 HeavyDuty(string i,string loc,double b,double c):Robot(i,loc,b,c){
 }
 double rate(){
  return 0.35;
 }
 string typeName(){
  return "HeavyDuty";
 }
 bool capacityOk(){
  return capacity>0&&capacity<=60;
 }
 // only for orders above 15 kg or with a unit heavier than 10 kg
 bool canHandle(double heaviestUnit,double orderWeight){
  return orderWeight>15||heaviestUnit>10;
 }
};
// battery used by one leg of a trip
double legBattery(int distance,double rate,double carried,double capacity){
 return distance*rate*(1+0.5*carried/capacity);
}
// build a robot of the right type, returns NULL if type or capacity is wrong
Robot* makeRobot(string id,string type,string loc,double battery,double capacity){
 Robot* r=NULL;
 type=toUpper(type);
 if(type=="PICKER"){
  r=new Picker(id,loc,battery,capacity);
 }
 else if(type=="CARRIER"){
  r=new Carrier(id,loc,battery,capacity);
 }
 else if(type=="HEAVYDUTY"||type=="HEAVY-DUTY"){
  r=new HeavyDuty(id,loc,battery,capacity);
 }
 else{
  cout<<"Rejected robot "<<id<<": unknown type "<<type<<endl;
  return NULL;
 }
 if(!r->capacityOk()){
  cout<<"Rejected robot "<<id<<": capacity "<<fmt1(capacity)<<" kg is not allowed for a "<<r->typeName()<<"."<<endl;
  delete r;
  return NULL;
 }
 return r;
}
class RobotList{
public:
 Robot* head;
 RobotList(){
  head=NULL;
 }
 ~RobotList(){
  while(head!=NULL){
   Robot* t=head;
   head=head->next;
   delete t;
  }
 }
 Robot* find(string id){
  for(Robot* r=head;r!=NULL;r=r->next){
   if(r->id==id){
    return r;
   }
  }
  return NULL;
 }
 // add a robot: ID must be new and the location must exist
 bool add(Robot* r){
  if(!validId(r->id,"RB")){
   cout<<"Rejected robot "<<r->id<<": ID must look like RB01."<<endl;
   delete r;
   return false;
  }
  if(find(r->id)!=NULL){
   cout<<"Rejected robot "<<r->id<<": duplicate ID."<<endl;
   delete r;
   return false;
  }
  if(graph.findLocation(r->location)==NULL){
   cout<<"Rejected robot "<<r->id<<": location "<<r->location<<" does not exist."<<endl;
   delete r;
   return false;
  }
  if(r->battery<0||r->battery>100){
   cout<<"Rejected robot "<<r->id<<": battery must be 0 to 100."<<endl;
   delete r;
   return false;
  }
  if(head==NULL){
   head=r;
  }
  else{
   Robot* t=head;
   while(t->next!=NULL){
    t=t->next;
   }
   t->next=r;
  }
  return true;
 }
 void showRow(Robot* r){
  string t=r->task;
  if(t==""){
   t="-";
  }
  cout<<padRight(r->id,6)<<padRight(r->typeName(),11)<<padRight(r->location,6)<<padRight(fmt1(r->battery)+"%",9)<<padRight(fmt1(r->capacity)+" kg",9)<<padRight(r->status,22)<<t<<endl;
 }
 void showHeader(){
  cout<<padRight("ID",6)<<padRight("Type",11)<<padRight("Loc",6)<<padRight("Battery",9)<<padRight("Cap",9)<<padRight("Status",22)<<"Task"<<endl;
 }
 void showAll(){
  if(head==NULL){
   cout<<"No robots."<<endl;
   return;
  }
  showHeader();
  for(Robot* r=head;r!=NULL;r=r->next){
   showRow(r);
  }
 }
 void showAvailable(){
  int c=0;
  for(Robot* r=head;r!=NULL;r=r->next){
   if(r->status=="Available"){
    if(c==0){
     showHeader();
    }
    showRow(r);
    c++;
   }
  }
  if(c==0){
   cout<<"No robot is available."<<endl;
  }
 }
 // free a robot after its task (quiet version)
 void freeRobot(string robotId){
  Robot* r=find(robotId);
  if(r!=NULL){
   r->status="Available";
   r->task="";
  }
 }
 // release a robot after the task is finished and warn if the battery is low
 void releaseRobot(Robot* r){
  r->status="Available";
  r->task="";
  cout<<"Robot "<<r->id<<" released and is Available again."<<endl;
  if(r->battery<20){
   cout<<"Warning: battery is "<<fmt1(r->battery)<<"% (below 20%), robot needs charging."<<endl;
  }
 }
 // load robots: ID,TYPE,LOCATION,BATTERY,CAPACITY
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
   string p[5];
   if(splitText(line,',',p,5)!=5||!isNumber(p[3])||!isNumber(p[4])){
    cout<<"Bad line skipped: "<<line<<endl;
    continue;
   }
   Robot* r=makeRobot(toUpper(p[0]),p[1],toUpper(p[2]),toDouble(p[3]),toDouble(p[4]));
   if(r!=NULL&&add(r)){
    loaded++;
   }
  }
  cout<<loaded<<" robots loaded from "<<file<<endl;
 }
};
RobotList fleet;
