// Intelligent Warehouse Robot and Automated Order Fulfillment System
// CL2001 Data Structures - Semester Project
#include "utils.h"
#include "queue.h"
#include "graph.h"
#include "inventory.h"
#include "plandata.h"
#include "robots.h"
#include "orders.h"
#include "planner.h"
#include "execute.h"
#include "charging.h"
#include "history.h"
// ask for a file name, empty answer means the default name
string askFile(string defaultName){
 string f=readLine("File name (Enter for "+defaultName+"): ");
 if(f==""){
  return defaultName;
 }
 return f;
}
// ---------- Module 1 menu ----------
void layoutMenu(){
 int choice=-1;
 while(choice!=0&&!inputClosed){
  showTitle("WAREHOUSE LAYOUT");
  cout<<"1. Load locations and pathways from files"<<endl;
  cout<<"2. Display all locations and connections"<<endl;
  cout<<"3. Add a location"<<endl;
  cout<<"4. Add a pathway"<<endl;
  cout<<"5. Remove a pathway"<<endl;
  cout<<"6. Block a pathway"<<endl;
  cout<<"7. Reopen a blocked pathway"<<endl;
  cout<<"8. Search location by ID"<<endl;
  cout<<"9. Are two locations connected? (BFS)"<<endl;
  cout<<"10. Shortest route between two locations (Dijkstra)"<<endl;
  cout<<"0. Back"<<endl;
  choice=readInt("Choice: ",0,10);
  if(choice==1){
   graph.loadLocations(askFile("locations.txt"));
   graph.loadPathways(askFile("pathways.txt"));
  }
  else if(choice==2){
   graph.showAll();
  }
  else if(choice==3){
   string id=readId("New location ID (like L20): ");
   string type=readId("Type (RACK / PACKING / CHARGING): ");
   string name=readLine("Name: ");
   if(graph.addLocation(id,type,name)){
    cout<<"Location added."<<endl;
   }
  }
  else if(choice==4){
   string a=readId("First location ID: ");
   string b=readId("Second location ID: ");
   int d=readInt("Distance: ",1,100000);
   if(graph.addPathway(a,b,d,false)){
    cout<<"Pathway added."<<endl;
   }
  }
  else if(choice==5){
   string a=readId("First location ID: ");
   string b=readId("Second location ID: ");
   if(graph.removePathway(a,b)){
    cout<<"Pathway removed from both lists."<<endl;
   }
   else{
    cout<<"No such pathway."<<endl;
   }
  }
  else if(choice==6){
   string a=readId("First location ID: ");
   string b=readId("Second location ID: ");
   int result=graph.setBlocked(a,b,true);
   if(result==0){
    cout<<"No such pathway."<<endl;
   }
   else if(result==2){
    cout<<"That pathway is already blocked."<<endl;
   }
   else{
    history.recordBlock(a,b);
    cout<<"Pathway blocked."<<endl;
   }
  }
  else if(choice==7){
   string a=readId("First location ID: ");
   string b=readId("Second location ID: ");
   int result=graph.setBlocked(a,b,false);
   if(result==0){
    cout<<"No such pathway."<<endl;
   }
   else if(result==2){
    cout<<"That pathway is not blocked."<<endl;
   }
   else{
    cout<<"Pathway reopened."<<endl;
   }
  }
  else if(choice==8){
   Location* l=graph.findLocation(readId("Location ID: "));
   if(l==NULL){
    cout<<"Location not found."<<endl;
   }
   else{
    cout<<l->id<<" ["<<l->type<<"] "<<l->name<<endl;
   }
  }
  else if(choice==9){
   string a=readId("From location ID: ");
   string b=readId("To location ID: ");
   if(graph.findLocation(a)==NULL||graph.findLocation(b)==NULL){
    cout<<"Both locations must exist."<<endl;
   }
   else if(graph.isConnected(a,b)){
    cout<<a<<" and "<<b<<" are connected."<<endl;
   }
   else{
    cout<<a<<" and "<<b<<" are NOT connected."<<endl;
   }
  }
  else if(choice==10){
   string a=readId("From location ID: ");
   string b=readId("To location ID: ");
   if(graph.findLocation(a)==NULL||graph.findLocation(b)==NULL){
    cout<<"Both locations must exist."<<endl;
   }
   else{
    Route r=graph.shortest(a,b);
    if(r.found){
     cout<<"Route: ";
     r.show();
     cout<<endl<<"Total distance: "<<r.distance<<endl;
    }
    else{
     cout<<"No route exists."<<endl;
    }
   }
  }
 }
}
// ---------- Module 2 menu ----------
void inventoryMenu(){
 int choice=-1;
 while(choice!=0&&!inputClosed){
  showTitle("PRODUCT INVENTORY");
  cout<<"1. Load products, racks and inventory from files"<<endl;
  cout<<"2. Insert a product"<<endl;
  cout<<"3. Delete a product"<<endl;
  cout<<"4. Search a product"<<endl;
  cout<<"5. Add a rack entry to a product"<<endl;
  cout<<"6. Update quantity in a rack (manual adjustment)"<<endl;
  cout<<"7. Remove a rack entry"<<endl;
  cout<<"8. Display racks of a product"<<endl;
  cout<<"9. Total stock of a product"<<endl;
  cout<<"10. Available stock of a product"<<endl;
  cout<<"11. Products below reorder level"<<endl;
  cout<<"12. Display all products"<<endl;
  cout<<"0. Back"<<endl;
  choice=readInt("Choice: ",0,12);
  if(choice==1){
   rackTable.load(askFile("racks.txt"));
   loadProducts(askFile("products.txt"));
   loadInventory(askFile("inventory.txt"));
  }
  else if(choice==2){
   string id=readId("Product ID (like P101): ");
   string name=readLine("Name: ");
   double w=readDouble("Unit weight in kg: ",0.1,1000);
   int r=readInt("Reorder level: ",0,100000);
   if(tree.insert(id,name,w,r)){
    cout<<"Product inserted."<<endl;
   }
  }
  else if(choice==3){
   if(tree.remove(readId("Product ID: "))){
    cout<<"Product deleted, tree stays balanced."<<endl;
   }
  }
  else if(choice==4){
   Product* p=tree.find(readId("Product ID: "));
   if(p==NULL){
    cout<<"Product not found."<<endl;
   }
   else{
    p->showRacks();
   }
  }
  else if(choice==5){
   string pid=readId("Product ID: ");
   string rid=readId("Rack ID: ");
   int q=readInt("Starting quantity: ",0,1000000);
   if(addRackEntry(pid,rid,q)){
    cout<<"Rack entry added."<<endl;
   }
  }
  else if(choice==6){
   Product* p=tree.find(readId("Product ID: "));
   if(p==NULL){
    cout<<"Product not found."<<endl;
   }
   else{
    string rid=readId("Rack ID: ");
    RackEntry* e=p->findRack(rid);
    if(e==NULL){
     cout<<"This product has no entry for that rack."<<endl;
    }
    else{
     cout<<"Current total "<<e->total<<", reserved "<<e->reserved<<endl;
     int q=readInt("New total quantity: ",0,1000000);
     if(q<e->reserved){
      cout<<"Rejected: new total cannot be lower than the reserved quantity."<<endl;
     }
     else{
      history.recordQuantity(p->id,rid,e->total,q);
      e->total=q;
      cout<<"Quantity updated."<<endl;
     }
    }
   }
  }
  else if(choice==7){
   Product* p=tree.find(readId("Product ID: "));
   if(p==NULL){
    cout<<"Product not found."<<endl;
   }
   else{
    string rid=readId("Rack ID: ");
    RackEntry* e=p->findRack(rid);
    if(e==NULL){
     cout<<"This product has no entry for that rack."<<endl;
    }
    else if(e->total!=0||e->reserved!=0){
     cout<<"Rejected: total and reserved quantity must both be 0."<<endl;
    }
    else{
     p->removeRack(rid);
     cout<<"Rack entry removed."<<endl;
    }
   }
  }
  else if(choice==8){
   Product* p=tree.find(readId("Product ID: "));
   if(p==NULL){
    cout<<"Product not found."<<endl;
   }
   else{
    p->showRacks();
   }
  }
  else if(choice==9){
   Product* p=tree.find(readId("Product ID: "));
   if(p==NULL){
    cout<<"Product not found."<<endl;
   }
   else{
    cout<<"Total stock of "<<p->id<<": "<<p->totalStock()<<endl;
   }
  }
  else if(choice==10){
   Product* p=tree.find(readId("Product ID: "));
   if(p==NULL){
    cout<<"Product not found."<<endl;
   }
   else{
    cout<<"Available stock of "<<p->id<<": "<<p->availableStock()<<endl;
   }
  }
  else if(choice==11){
   int found=0;
   tree.showLowStock(tree.root,found);
   if(found==0){
    cout<<"No product is below its reorder level."<<endl;
   }
  }
  else if(choice==12){
   tree.showAll();
  }
 }
}
// ---------- Module 3 menu ----------
void orderMenu(){
 int choice=-1;
 while(choice!=0&&!inputClosed){
  showTitle("CUSTOMER ORDERS");
  cout<<"1. Load orders from file"<<endl;
  cout<<"2. Add a new order"<<endl;
  cout<<"3. Add products to a pending order"<<endl;
  cout<<"4. Search an order"<<endl;
  cout<<"5. Enqueue pending orders"<<endl;
  cout<<"6. Display pending queue (front to rear)"<<endl;
  cout<<"7. View front order and queue size"<<endl;
  cout<<"8. Cancel an order"<<endl;
  cout<<"9. Remove cancelled orders from the queue"<<endl;
  cout<<"10. Display completed and pending orders"<<endl;
  cout<<"11. Display all orders"<<endl;
  cout<<"0. Back"<<endl;
  choice=readInt("Choice: ",0,11);
  if(choice==1){
   orders.load(askFile("orders.txt"));
  }
  else if(choice==2){
   orders.addNew();
  }
  else if(choice==3){
   orders.addProducts();
  }
  else if(choice==4){
   orders.search();
  }
  else if(choice==5){
   orders.enqueuePending();
  }
  else if(choice==6){
   orders.showQueue();
  }
  else if(choice==7){
   orders.peek();
  }
  else if(choice==8){
   orders.cancel();
  }
  else if(choice==9){
   orders.removeCancelledFromQueue();
  }
  else if(choice==10){
   orders.showCompletedAndPending();
  }
  else if(choice==11){
   orders.showAll();
  }
 }
}
// ---------- Module 4 menu ----------
void robotMenu(){
 int choice=-1;
 while(choice!=0&&!inputClosed){
  showTitle("ROBOT FLEET");
  cout<<"1. Load robots from file"<<endl;
  cout<<"2. Register a new robot"<<endl;
  cout<<"3. Search a robot"<<endl;
  cout<<"4. Display all robots"<<endl;
  cout<<"5. Display available robots"<<endl;
  cout<<"6. Update robot battery"<<endl;
  cout<<"7. Assign a robot to an order/task manually"<<endl;
  cout<<"8. Release a robot"<<endl;
  cout<<"9. Maintenance: mark unavailable / return to service"<<endl;
  cout<<"0. Back"<<endl;
  choice=readInt("Choice: ",0,9);
  if(choice==1){
   fleet.load(askFile("robots.txt"));
  }
  else if(choice==2){
   string id=readId("Robot ID (like RB10): ");
   cout<<"1. Picker  2. Carrier  3. HeavyDuty"<<endl;
   int t=readInt("Type: ",1,3);
   string type="PICKER";
   if(t==2){
    type="CARRIER";
   }
   if(t==3){
    type="HEAVYDUTY";
   }
   string loc=readId("Start location ID: ");
   double b=readDouble("Battery (0-100): ",0,100);
   double c=readDouble("Capacity in kg: ",1,1000);
   Robot* r=makeRobot(id,type,loc,b,c);
   if(r!=NULL&&fleet.add(r)){
    cout<<"Robot registered."<<endl;
   }
  }
  else if(choice==3){
   Robot* r=fleet.find(readId("Robot ID: "));
   if(r==NULL){
    cout<<"Robot not found."<<endl;
   }
   else{
    fleet.showHeader();
    fleet.showRow(r);
   }
  }
  else if(choice==4){
   fleet.showAll();
  }
  else if(choice==5){
   fleet.showAvailable();
  }
  else if(choice==6){
   Robot* r=fleet.find(readId("Robot ID: "));
   if(r==NULL){
    cout<<"Robot not found."<<endl;
   }
   else{
    r->battery=readDouble("New battery level (0-100): ",0,100);
    cout<<"Battery updated to "<<fmt1(r->battery)<<"%."<<endl;
   }
  }
  else if(choice==7){
   Robot* r=fleet.find(readId("Robot ID: "));
   if(r==NULL){
    cout<<"Robot not found."<<endl;
   }
   else if(r->status!="Available"||r->task!=""){
    cout<<"Robot already has an assignment or is not available. One active assignment only."<<endl;
   }
   else{
    string task=readId("Task ID (order or task ID): ");
    if(task==""){
     cout<<"Task ID cannot be empty."<<endl;
    }
    else{
     r->status="Assigned";
     r->task=task;
     cout<<"Robot assigned to "<<task<<"."<<endl;
    }
   }
  }
  else if(choice==8){
   Robot* r=fleet.find(readId("Robot ID: "));
   if(r==NULL){
    cout<<"Robot not found."<<endl;
   }
   else if(r->status!="Assigned"){
    cout<<"Robot has no active assignment."<<endl;
   }
   else if(orders.find(r->task)!=NULL&&orders.find(r->task)->plan!=NULL){
    cout<<"Robot is running an order plan. Finish the trips or cancel the assignment instead."<<endl;
   }
   else{
    fleet.releaseRobot(r);
   }
  }
  else if(choice==9){
   Robot* r=fleet.find(readId("Robot ID: "));
   if(r==NULL){
    cout<<"Robot not found."<<endl;
   }
   else if(r->status=="Available"){
    history.recordMaintenance(r->id,"Available");
    r->status="Unavailable";
    cout<<"Robot is now Unavailable (maintenance)."<<endl;
   }
   else if(r->status=="Unavailable"){
    history.recordMaintenance(r->id,"Unavailable");
    r->status="Available";
    cout<<"Robot returned to service (Available)."<<endl;
   }
   else{
    cout<<"Not allowed: robot is "<<r->status<<" (needs no active task and not charging/waiting)."<<endl;
   }
  }
 }
}
// ---------- Module 5 menu ----------
void planMenu(){
 int choice=-1;
 while(choice!=0&&!inputClosed){
  showTitle("ASSIGNMENT AND PICKING PLAN");
  cout<<"1. Plan and assign the next order from the queue"<<endl;
  cout<<"2. Show the plan of an assigned order"<<endl;
  cout<<"0. Back"<<endl;
  choice=readInt("Choice: ",0,2);
  if(choice==1){
   processNextOrder();
  }
  else if(choice==2){
   Order* o=orders.find(readId("Order ID: "));
   if(o==NULL||o->plan==NULL){
    cout<<"No assigned plan for that order."<<endl;
   }
   else{
    showPlan(o,o->plan);
   }
  }
 }
}
// ---------- Module 7 menu ----------
void chargingMenu(){
 int choice=-1;
 while(choice!=0&&!inputClosed){
  showTitle("BATTERY AND CHARGING");
  cout<<"1. Load charging stations from file"<<endl;
  cout<<"2. Display all charging stations"<<endl;
  cout<<"3. Robots requiring charging"<<endl;
  cout<<"4. Find a reachable station for a robot"<<endl;
  cout<<"5. Check if a station has a free slot"<<endl;
  cout<<"6. Start charging a robot (joins queue if full)"<<endl;
  cout<<"7. Complete charging of a robot"<<endl;
  cout<<"8. Update robot battery level"<<endl;
  cout<<"9. Remove a robot from the charging queue"<<endl;
  cout<<"0. Back"<<endl;
  choice=readInt("Choice: ",0,9);
  if(choice==1){
   stations.load(askFile("chargers.txt"));
  }
  else if(choice==2){
   stations.showAll();
  }
  else if(choice==3){
   stations.showNeedingCharge();
  }
  else if(choice==4){
   stations.findStationFor(readId("Robot ID: "));
  }
  else if(choice==5){
   stations.checkSlot(readId("Station ID: "));
  }
  else if(choice==6){
   stations.startCharging(readId("Robot ID: "));
  }
  else if(choice==7){
   stations.completeCharging(readId("Robot ID: "));
  }
  else if(choice==8){
   Robot* r=fleet.find(readId("Robot ID: "));
   if(r==NULL){
    cout<<"Robot not found."<<endl;
   }
   else{
    r->battery=readDouble("New battery level (0-100): ",0,100);
    cout<<"Battery updated to "<<fmt1(r->battery)<<"%."<<endl;
   }
  }
  else if(choice==9){
   stations.removeFromQueue(readId("Robot ID: "));
  }
 }
}
// ---------- Module 8 menu ----------
void historyMenu(){
 int choice=-1;
 while(choice!=0&&!inputClosed){
  showTitle("HISTORY AND UNDO");
  cout<<"1. Show most recent operation"<<endl;
  cout<<"2. Undo most recent operation"<<endl;
  cout<<"3. Discard the top entry"<<endl;
  cout<<"4. Show whole history"<<endl;
  cout<<"0. Back"<<endl;
  choice=readInt("Choice: ",0,4);
  if(choice==1){
   history.showTop();
  }
  else if(choice==2){
   history.undo();
  }
  else if(choice==3){
   if(history.top==NULL){
    cout<<"History is empty."<<endl;
   }
   else{
    history.pop();
    cout<<"Top entry discarded."<<endl;
   }
  }
  else if(choice==4){
   history.showAll();
  }
 }
}
int main(){
 cout<<"Loading data files..."<<endl;
 graph.loadLocations("locations.txt");
 graph.loadPathways("pathways.txt");
 rackTable.load("racks.txt");
 loadProducts("products.txt");
 loadInventory("inventory.txt");
 fleet.load("robots.txt");
 stations.load("chargers.txt");
 orders.load("orders.txt");
 int choice=-1;
 while(choice!=0&&!inputClosed){
  showTitle("WAREHOUSE ROBOT SYSTEM");
  cout<<"1. Warehouse layout"<<endl;
  cout<<"2. Product inventory"<<endl;
  cout<<"3. Customer orders"<<endl;
  cout<<"4. Robot fleet"<<endl;
  cout<<"5. Assign robot and make picking plan"<<endl;
  cout<<"6. Execute picking task"<<endl;
  cout<<"7. Battery and charging"<<endl;
  cout<<"8. History and undo"<<endl;
  cout<<"0. Exit"<<endl;
  choice=readInt("Choice: ",0,8);
  if(choice==1){
   layoutMenu();
  }
  else if(choice==2){
   inventoryMenu();
  }
  else if(choice==3){
   orderMenu();
  }
  else if(choice==4){
   robotMenu();
  }
  else if(choice==5){
   planMenu();
  }
  else if(choice==6){
   executeMenu();
  }
  else if(choice==7){
   chargingMenu();
  }
  else if(choice==8){
   historyMenu();
  }
 }
 cout<<"Goodbye."<<endl;
 return 0;
}
