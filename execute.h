// ---------- Module 6: execute picking task ----------
// first trip that is not finished yet
Trip* nextTrip(Plan* plan){
 for(Trip* t=plan->trips;t!=NULL;t=t->next){
  if(!t->done){
   return t;
  }
 }
 return NULL;
}
// validate first, change nothing: routes, location, capacity, battery, stock
bool checkTrip(Order* o,Trip* t,Robot* r,string& reason){
 for(PlanStop* s=t->stops;s!=NULL;s=s->next){
  if(!graph.routeIsOpen(s->route)){
   reason="a pathway on the route to rack "+s->rackId+" is blocked or missing. Recalculate the route.";
   return false;
  }
 }
 if(!graph.routeIsOpen(t->toPacking)){
  reason="a pathway on the route to the packing station is blocked or missing. Recalculate the route.";
  return false;
 }
 if(r->location!=t->startLocation){
  reason="robot is at "+r->location+" but the trip starts at "+t->startLocation+".";
  return false;
 }
 if(t->weight>r->capacity+0.000001){
  reason="trip weight is more than the robot capacity.";
  return false;
 }
 if(r->battery<t->battery+10){
  reason="battery "+fmt1(r->battery)+"% is not enough for "+fmt1(t->battery)+"% + 10% reserve.";
  return false;
 }
 for(PlanStop* s=t->stops;s!=NULL;s=s->next){
  if(s->collected){
   reason="a stop was already collected (no double deduction).";
   return false;
  }
  Product* p=tree.find(s->productId);
  RackEntry* e=NULL;
  if(p!=NULL){
   e=p->findRack(s->rackId);
  }
  if(e==NULL||e->total<s->quantity||e->reservedFor(o->id)<s->quantity){
   reason="stock or reservation for "+s->productId+" at "+s->rackId+" is not enough.";
   return false;
  }
 }
 return true;
}
// run the next trip: collect, deliver, update order and robot
void executeTrip(Order* o){
 Plan* plan=o->plan;
 Robot* r=fleet.find(plan->robotId);
 Trip* t=nextTrip(plan);
 if(t==NULL){
  cout<<"No trip left to execute."<<endl;
  return;
 }
 string reason="";
 if(!checkTrip(o,t,r,reason)){
  cout<<"Trip cannot run: "<<reason<<endl;
  cout<<"Nothing was changed."<<endl;
  return;
 }
 // all checks passed, now apply the changes
 for(PlanStop* s=t->stops;s!=NULL;s=s->next){
  tree.find(s->productId)->findRack(s->rackId)->collect(o->id,s->quantity);
  s->collected=true;
  OrderItem* it=o->findItem(s->productId);
  it->delivered=it->delivered+s->quantity;
  cout<<"Collected "<<s->productId<<": "<<s->quantity<<" units at "<<s->rackId<<endl;
 }
 r->battery=r->battery-t->battery;
 if(r->battery<0){
  r->battery=0;
 }
 r->location=t->packingId;
 t->done=true;
 cout<<"Delivered "<<fmt1(t->weight)<<" kg to packing station "<<t->packingId<<". Robot battery now "<<fmt1(r->battery)<<"%."<<endl;
 // order status
 if(o->allDelivered()){
  o->status="Completed";
 }
 else{
  o->status="Partially Fulfilled";
 }
 // release the robot after the last trip
 if(nextTrip(plan)==NULL){
  fleet.releaseRobot(r);
  delete o->plan;
  o->plan=NULL;
  o->robotId="";
  cout<<"Order "<<o->id<<" final status: "<<o->status<<endl;
 }
 else{
  cout<<"Order "<<o->id<<" status: "<<o->status<<". More trips are waiting."<<endl;
 }
}
// run Dijkstra again between the same stops of every unfinished trip
bool recalculateRoutes(Order* o){
 Plan* plan=o->plan;
 Robot* r=fleet.find(plan->robotId);
 // build new routes in a temporary way first so nothing is lost if one fails
 for(Trip* t=plan->trips;t!=NULL;t=t->next){
  if(t->done){
   continue;
  }
  string current=t->startLocation;
  for(PlanStop* s=t->stops;s!=NULL;s=s->next){
   Route check=graph.shortest(current,s->locationId);
   if(!check.found){
    cout<<"Rack "<<s->rackId<<" ("<<s->locationId<<") is now unreachable from "<<current<<"."<<endl;
    cout<<"Use Cancel Assignment so the order can be planned again."<<endl;
    return false;
   }
   current=s->locationId;
  }
  Route back=graph.shortest(current,t->packingId);
  if(!back.found){
   cout<<"Packing station "<<t->packingId<<" is now unreachable from "<<current<<"."<<endl;
   cout<<"Use Cancel Assignment so the order can be planned again."<<endl;
   return false;
  }
 }
 // everything is reachable, store the new routes
 int oldDistance=plan->totalDistance;
 for(Trip* t=plan->trips;t!=NULL;t=t->next){
  if(t->done){
   continue;
  }
  string current=t->startLocation;
  for(PlanStop* s=t->stops;s!=NULL;s=s->next){
   s->route=graph.shortest(current,s->locationId);
   current=s->locationId;
  }
  t->toPacking=graph.shortest(current,t->packingId);
 }
 computePlanTotals(plan,r);
 cout<<"Routes recalculated. Total distance was "<<oldDistance<<", now "<<plan->totalDistance<<"."<<endl;
 return true;
}
// give back the stock that was not collected, free the robot and put the order at the front of the queue
void cancelAssignment(Order* o){
 tree.releaseOrder(o->id);
 fleet.freeRobot(o->robotId);
 delete o->plan;
 o->plan=NULL;
 o->robotId="";
 o->status="Pending";
 orderQueue.enqueueFront(o->id);
 cout<<"Assignment cancelled. Uncollected reservations released, robot freed, "<<o->id<<" is back at the front of the queue."<<endl;
}
// menu to run an assigned order
void executeMenu(){
 string id=readId("Order ID to execute: ");
 Order* o=orders.find(id);
 if(o==NULL){
  cout<<"Order not found."<<endl;
  return;
 }
 if(o->plan==NULL){
  cout<<"This order has no assigned plan (status "<<o->status<<")."<<endl;
  return;
 }
 int choice=-1;
 while(choice!=0&&!inputClosed&&o->plan!=NULL){
  showTitle("EXECUTE PICKING TASK");
  showPlan(o,o->plan);
  cout<<endl<<"1. Execute Trip"<<endl<<"2. Recalculate Route"<<endl<<"3. Cancel Assignment"<<endl<<"4. Assign but not execute now"<<endl;
  choice=readInt("Choice: ",1,4);
  if(choice==1){
   executeTrip(o);
  }
  else if(choice==2){
   recalculateRoutes(o);
  }
  else if(choice==3){
   if(askYesNo("Really cancel the assignment?")){
    cancelAssignment(o);
   }
  }
  else{
   choice=0;
  }
 }
}
