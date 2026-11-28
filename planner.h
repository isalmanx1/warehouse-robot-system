// ---------- Module 5: robot assignment and picking plan ----------
// distance between two locations, -1 if there is no route
int distanceBetween(string from,string to){
 Route r=graph.shortest(from,to);
 if(r.found){
  return r.distance;
 }
 return -1;
}
// rack tie-break: nearer first, then bigger available quantity, then smaller rack ID
bool isBetterRack(int i,int best,int* dist,int* avail,string* ids){
 if(best==-1){
  return true;
 }
 if(dist[i]!=dist[best]){
  return dist[i]<dist[best];
 }
 if(avail[i]!=avail[best]){
  return avail[i]>avail[best];
 }
 return ids[i]<ids[best];
}
// Module 2 rack allocation rule, reference location = the robot's current location
// returns how many units could be allocated (it can be less than needed)
int allocateProduct(Product* p,int needed,string reference,Plan* plan){
 int n=p->rackCount();
 if(n==0){
  return 0;
 }
 int* avail=new int[n];
 int* dist=new int[n];
 string* ids=new string[n];
 int i=0;
 for(RackEntry* e=p->racks;e!=NULL;e=e->next){
  ids[i]=e->rackId;
  avail[i]=e->available();
  dist[i]=distanceBetween(reference,rackTable.locationOf(e->rackId));
  i++;
 }
 int remaining=needed;
 int got=0;
 while(remaining>0){
  int best=-1;
  // step 1: nearest rack that can give everything that is left
  for(i=0;i<n;i++){
   if(avail[i]>=remaining&&dist[i]>=0&&isBetterRack(i,best,dist,avail,ids)){
    best=i;
   }
  }
  // step 2: otherwise nearest rack with any stock, take all of it
  if(best==-1){
   for(i=0;i<n;i++){
    if(avail[i]>0&&dist[i]>=0&&isBetterRack(i,best,dist,avail,ids)){
     best=i;
    }
   }
  }
  if(best==-1){
   break;
  }
  int take=avail[best];
  if(take>remaining){
   take=remaining;
  }
  plan->addAlloc(new Alloc(p->id,ids[best],take,p->weight));
  avail[best]=avail[best]-take;
  remaining=remaining-take;
  got=got+take;
 }
 delete[] avail;
 delete[] dist;
 delete[] ids;
 return got;
}
// nearest packing station from a location (tie: smaller location ID)
bool nearestPacking(string from,string& packingId,Route& route){
 bool found=false;
 for(Location* l=graph.head;l!=NULL;l=l->next){
  if(l->type!="PACKING"){
   continue;
  }
  Route r=graph.shortest(from,l->id);
  if(!r.found){
   continue;
  }
  if(!found||r.distance<route.distance||(r.distance==route.distance&&l->id<packingId)){
   found=true;
   packingId=l->id;
   route=r;
  }
 }
 return found;
}
// calculate distance, weight and battery of one trip leg by leg
void computeTripNumbers(Trip* t,Robot* r){
 double carried=0;
 t->distance=0;
 t->battery=0;
 for(PlanStop* s=t->stops;s!=NULL;s=s->next){
  t->distance=t->distance+s->route.distance;
  t->battery=t->battery+legBattery(s->route.distance,r->rate(),carried,r->capacity);
  carried=carried+s->quantity*s->unitWeight;
 }
 t->distance=t->distance+t->toPacking.distance;
 t->battery=t->battery+legBattery(t->toPacking.distance,r->rate(),carried,r->capacity);
 t->weight=carried;
}
void computePlanTotals(Plan* plan,Robot* r){
 plan->totalDistance=0;
 plan->totalBattery=0;
 plan->totalWeight=0;
 for(Trip* t=plan->trips;t!=NULL;t=t->next){
  computeTripNumbers(t,r);
  plan->totalDistance=plan->totalDistance+t->distance;
  plan->totalBattery=plan->totalBattery+t->battery;
  plan->totalWeight=plan->totalWeight+t->weight;
 }
}
// finish a trip by sending the robot to the nearest packing station
bool closeTrip(Trip* t,string& current){
 string packing;
 Route route;
 if(!nearestPacking(current,packing,route)){
  return false;
 }
 t->packingId=packing;
 t->toPacking=route;
 current=packing;
 return true;
}
// build a plan for one robot with the nearest-reachable-rack heuristic
// code: 0 = ok, 1 = stock problem, 2 = robot type not eligible, 3 = capacity problem, 4 = route problem
Plan* buildPlan(Order* o,Robot* r,bool partial,int& code){
 code=0;
 Plan* plan=new Plan();
 plan->robotId=r->id;
 double orderWeight=0;
 double heaviest=0;
 // step 1: allocate stock to racks for every item
 for(OrderItem* it=o->items;it!=NULL;it=it->next){
  int remaining=it->quantity-it->delivered;
  if(remaining<=0){
   continue;
  }
  Product* p=tree.find(it->productId);
  if(p==NULL){
   code=1;
   delete plan;
   return NULL;
  }
  int got=allocateProduct(p,remaining,r->location,plan);
  if(got<remaining&&!partial){
   code=1;
   delete plan;
   return NULL;
  }
  if(got>0){
   orderWeight=orderWeight+got*p->weight;
   if(p->weight>heaviest){
    heaviest=p->weight;
   }
  }
 }
 if(plan->allocs==NULL){
  code=1;
  delete plan;
  return NULL;
 }
 // eligibility and capacity checks
 if(!r->canHandle(heaviest,orderWeight)){
  code=2;
  delete plan;
  return NULL;
 }
 if(r->capacity<heaviest){
  code=3;
  delete plan;
  return NULL;
 }
 // step 2 and 3: visit the nearest rack with planned collection and fill trips
 string current=r->location;
 Trip* trip=NULL;
 double loaded=0;
 while(true){
  string bestRack="";
  string bestLoc="";
  int bestDist=INF;
  for(Alloc* a=plan->allocs;a!=NULL;a=a->next){
   if(a->left<=0){
    continue;
   }
   string loc=rackTable.locationOf(a->rackId);
   int d=distanceBetween(current,loc);
   if(d<0){
    continue;
   }
   if(d<bestDist||(d==bestDist&&a->rackId<bestRack)){
    bestDist=d;
    bestRack=a->rackId;
    bestLoc=loc;
   }
  }
  if(bestRack==""){
   break;
  }
  // collect everything planned at this rack
  for(Alloc* a=plan->allocs;a!=NULL;a=a->next){
   if(a->rackId!=bestRack){
    continue;
   }
   while(a->left>0){
    // how many whole units still fit in the current trip
    int units=0;
    while(units<a->left&&loaded+a->unitWeight*(units+1)<=r->capacity+0.000001){
     units++;
    }
    if(units==0){
     if(trip==NULL){
      code=3;
      delete plan;
      return NULL;
     }
     // trip is full: go to the packing station and start a new trip from there
     if(!closeTrip(trip,current)){
      code=4;
      delete plan;
      return NULL;
     }
     trip=NULL;
     loaded=0;
     continue;
    }
    if(trip==NULL){
     trip=new Trip(current);
     plan->addTrip(trip);
    }
    PlanStop* s=new PlanStop(bestRack,bestLoc,a->productId,units,a->unitWeight);
    s->route=graph.shortest(current,bestLoc);
    trip->addStop(s);
    loaded=loaded+units*a->unitWeight;
    current=bestLoc;
    a->left=a->left-units;
   }
  }
 }
 // if some planned stock is unreachable the plan fails
 for(Alloc* a=plan->allocs;a!=NULL;a=a->next){
  if(a->left>0){
   code=4;
   delete plan;
   return NULL;
  }
 }
 // step 4: after the last pickup go to the nearest packing station
 if(trip!=NULL){
  if(!closeTrip(trip,current)){
   code=4;
   delete plan;
   return NULL;
  }
 }
 computePlanTotals(plan,r);
 return plan;
}
// try every available robot and keep the best plan
// order of choice: fewest trips, smallest distance, smallest robot ID
Plan* chooseBestPlan(Order* o,bool partial,string& reason){
 Plan* best=NULL;
 bool anyAvailable=false;
 bool stockFail=false;
 bool typeFail=false;
 bool capFail=false;
 bool batteryFail=false;
 bool routeFail=false;
 for(Robot* r=fleet.head;r!=NULL;r=r->next){
  if(r->status!="Available"){
   continue;
  }
  anyAvailable=true;
  int code=0;
  Plan* p=buildPlan(o,r,partial,code);
  if(p==NULL){
   if(code==1){
    stockFail=true;
   }
   if(code==2){
    typeFail=true;
   }
   if(code==3){
    capFail=true;
   }
   if(code==4){
    routeFail=true;
   }
   continue;
  }
  // battery must cover the plan plus the 10% safety reserve
  if(r->battery<p->totalBattery+10){
   batteryFail=true;
   delete p;
   continue;
  }
  bool better=false;
  if(best==NULL){
   better=true;
  }
  else if(p->tripCount<best->tripCount){
   better=true;
  }
  else if(p->tripCount==best->tripCount&&p->totalDistance<best->totalDistance){
   better=true;
  }
  else if(p->tripCount==best->tripCount&&p->totalDistance==best->totalDistance&&p->robotId<best->robotId){
   better=true;
  }
  if(better){
   delete best;
   best=p;
  }
  else{
   delete p;
  }
 }
 if(best==NULL){
  if(!anyAvailable){
   reason="No robot is Available.";
  }
  else if(batteryFail){
   reason="Battery: no robot has enough battery (plan consumption + 10% reserve). Charge a robot from the Charging menu.";
  }
  else if(capFail){
   reason="Capacity: no available robot can carry the heaviest single unit.";
  }
  else if(typeFail){
   reason="Eligibility: no available robot type is allowed for this order.";
  }
  else if(routeFail){
   reason="Route: the racks or a packing station cannot be reached (blocked pathways).";
  }
  else if(stockFail){
   reason="Stock: the stock cannot be reached by any available robot.";
  }
 }
 return best;
}
// print a plan: robot, trips, routes, distance, weight and battery
void showPlan(Order* o,Plan* plan){
 Robot* r=fleet.find(plan->robotId);
 showTitle("PICKING PLAN");
 cout<<"Order ID: "<<o->id<<endl;
 cout<<"Assigned Robot: "<<plan->robotId<<" ("<<r->typeName()<<", battery "<<fmt1(r->battery)<<"%, capacity "<<fmt1(r->capacity)<<" kg)"<<endl;
 int n=1;
 for(Trip* t=plan->trips;t!=NULL;t=t->next){
  cout<<endl<<"Trip "<<n;
  if(t->done){
   cout<<" (DONE)";
  }
  cout<<":"<<endl;
  cout<<"Start: "<<t->startLocation<<endl;
  for(PlanStop* s=t->stops;s!=NULL;s=s->next){
   cout<<"Visit Rack "<<s->rackId<<" ("<<s->locationId<<")";
   if(s->collected){
    cout<<" [collected]";
   }
   cout<<endl;
   cout<<"   Route: ";
   s->route.show();
   cout<<"  ["<<s->route.distance<<" units]"<<endl;
   cout<<"   Collect "<<s->productId<<": "<<s->quantity<<" units"<<endl;
  }
  cout<<"Destination: Packing Station "<<t->packingId<<endl;
  cout<<"   Route: ";
  t->toPacking.show();
  cout<<"  ["<<t->toPacking.distance<<" units]"<<endl;
  cout<<"Total Distance: "<<t->distance<<" units"<<endl;
  cout<<"Total Weight: "<<fmt1(t->weight)<<" kg"<<endl;
  cout<<"Estimated Battery Consumption: "<<fmt1(t->battery)<<"%"<<endl;
  n++;
 }
 cout<<endl<<"Plan total: "<<plan->tripCount<<" trip(s), "<<plan->totalDistance<<" units, "<<fmt1(plan->totalBattery)<<"% battery, "<<fmt1(plan->totalWeight)<<" kg"<<endl;
}
// reserve all stock of the plan (all or nothing) and assign the robot
bool confirmAssignment(Order* o,Plan* plan){
 // first check that every allocation can still be reserved
 for(Alloc* a=plan->allocs;a!=NULL;a=a->next){
  Product* p=tree.find(a->productId);
  RackEntry* e=NULL;
  if(p!=NULL){
   e=p->findRack(a->rackId);
  }
  if(e==NULL||e->available()<a->quantity){
   cout<<"Reservation failed for "<<a->productId<<" at "<<a->rackId<<". Nothing was reserved."<<endl;
   return false;
  }
 }
 // now reserve everything
 for(Alloc* a=plan->allocs;a!=NULL;a=a->next){
  tree.find(a->productId)->findRack(a->rackId)->reserve(o->id,a->quantity);
 }
 o->status="Reserved";
 Robot* r=fleet.find(plan->robotId);
 r->status="Assigned";
 r->task=o->id;
 o->robotId=r->id;
 o->plan=plan;
 o->status="Assigned";
 orderQueue.removeId(o->id);
 return true;
}
// take the oldest eligible pending order, plan it and assign a robot
void processNextOrder(){
 if(orderQueue.isEmpty()){
  cout<<"The order queue is empty."<<endl;
  return;
 }
 QueueNode* q=orderQueue.front;
 while(q!=NULL){
  Order* o=orders.find(q->id);
  q=q->next;
  if(o==NULL||o->status!="Pending"){
   continue;
  }
  cout<<endl<<"Checking order "<<o->id<<"..."<<endl;
  // check stock for every item
  bool shortage=false;
  for(OrderItem* it=o->items;it!=NULL;it=it->next){
   int remaining=it->quantity-it->delivered;
   Product* p=tree.find(it->productId);
   int avail=0;
   if(p!=NULL){
    avail=p->availableStock();
   }
   if(avail<remaining){
    cout<<"Shortage: "<<it->productId<<" needs "<<remaining<<" but only "<<avail<<" available."<<endl;
    shortage=true;
   }
  }
  bool partial=false;
  if(shortage){
   if(!askYesNo("Reserve only the available quantity for "+o->id+"?")){
    cout<<o->id<<" stays Pending in its queue position. Trying next order."<<endl;
    continue;
   }
   partial=true;
  }
  string reason="";
  Plan* plan=chooseBestPlan(o,partial,reason);
  if(plan==NULL){
   cout<<"Cannot plan "<<o->id<<": "<<reason<<endl;
   cout<<o->id<<" keeps its queue position. Trying next order."<<endl;
   continue;
  }
  showPlan(o,plan);
  if(!askYesNo("Confirm this plan and reserve the stock?")){
   cout<<"Plan discarded. Nothing was reserved."<<endl;
   delete plan;
   return;
  }
  if(confirmAssignment(o,plan)){
   cout<<"Order "<<o->id<<" is Assigned to robot "<<plan->robotId<<". Use the Execute menu to run the trips."<<endl;
  }
  else{
   delete plan;
  }
  return;
 }
 cout<<"No order in the queue could be planned right now."<<endl;
}
