// ---------- Data classes for a picking plan (used by Module 5 and 6) ----------
// how much of one product is taken from one rack (result of the rack allocation rule)
class Alloc{
public:
 string productId;
 string rackId;
 int quantity;
 int left;
 double unitWeight;
 Alloc* next;
 Alloc(string p,string r,int q,double w){
  productId=p;
  rackId=r;
  quantity=q;
  left=q;
  unitWeight=w;
  next=NULL;
 }
};
// one stop inside a trip: collect some units of a product at a rack
class PlanStop{
public:
 string rackId;
 string locationId;
 string productId;
 int quantity;
 double unitWeight;
 bool collected;
 Route route;
 PlanStop* next;
 PlanStop(string r,string l,string p,int q,double w){
  rackId=r;
  locationId=l;
  productId=p;
  quantity=q;
  unitWeight=w;
  collected=false;
  next=NULL;
 }
};
// one trip: start -> racks -> packing station
class Trip{
public:
 string startLocation;
 string packingId;
 PlanStop* stops;
 Route toPacking;
 double weight;
 int distance;
 double battery;
 bool done;
 Trip* next;
 Trip(string start){
  startLocation=start;
  packingId="";
  stops=NULL;
  weight=0;
  distance=0;
  battery=0;
  done=false;
  next=NULL;
 }
 ~Trip(){
  while(stops!=NULL){
   PlanStop* t=stops;
   stops=stops->next;
   delete t;
  }
 }
 void addStop(PlanStop* s){
  if(stops==NULL){
   stops=s;
   return;
  }
  PlanStop* t=stops;
  while(t->next!=NULL){
   t=t->next;
  }
  t->next=s;
 }
};
// the full picking plan of one order
class Plan{
public:
 string robotId;
 Alloc* allocs;
 Trip* trips;
 int tripCount;
 int totalDistance;
 double totalBattery;
 double totalWeight;
 Plan(){
  robotId="";
  allocs=NULL;
  trips=NULL;
  tripCount=0;
  totalDistance=0;
  totalBattery=0;
  totalWeight=0;
 }
 ~Plan(){
  while(allocs!=NULL){
   Alloc* t=allocs;
   allocs=allocs->next;
   delete t;
  }
  while(trips!=NULL){
   Trip* t=trips;
   trips=trips->next;
   delete t;
  }
 }
 void addAlloc(Alloc* a){
  if(allocs==NULL){
   allocs=a;
   return;
  }
  Alloc* t=allocs;
  while(t->next!=NULL){
   t=t->next;
  }
  t->next=a;
 }
 void addTrip(Trip* t){
  if(trips==NULL){
   trips=t;
  }
  else{
   Trip* c=trips;
   while(c->next!=NULL){
    c=c->next;
   }
   c->next=t;
  }
  tripCount++;
 }
};
