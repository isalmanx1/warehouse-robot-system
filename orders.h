// ---------- Module 3: customer orders ----------
// one product line of an order
class OrderItem{
public:
 string productId;
 int quantity;
 int delivered;
 OrderItem* next;
 OrderItem(string p,int q){
  productId=p;
  quantity=q;
  delivered=0;
  next=NULL;
 }
};
class Order{
public:
 string id;
 string customerId;
 string status;
 string robotId;
 OrderItem* items;
 Plan* plan;
 Order* next;
 Order(string i,string c){
  id=i;
  customerId=c;
  status="Pending";
  robotId="";
  items=NULL;
  plan=NULL;
  next=NULL;
 }
 ~Order(){
  while(items!=NULL){
   OrderItem* t=items;
   items=items->next;
   delete t;
  }
  delete plan;
 }
 OrderItem* findItem(string productId){
  for(OrderItem* it=items;it!=NULL;it=it->next){
   if(it->productId==productId){
    return it;
   }
  }
  return NULL;
 }
 // add a product, if it is already in the order the quantities are merged
 void addItem(string productId,int qty){
  OrderItem* it=findItem(productId);
  if(it!=NULL){
   it->quantity=it->quantity+qty;
   return;
  }
  OrderItem* n=new OrderItem(productId,qty);
  if(items==NULL){
   items=n;
   return;
  }
  OrderItem* t=items;
  while(t->next!=NULL){
   t=t->next;
  }
  t->next=n;
 }
 // true when every item is fully delivered
 bool allDelivered(){
  for(OrderItem* it=items;it!=NULL;it=it->next){
   if(it->delivered<it->quantity){
    return false;
   }
  }
  return true;
 }
 bool anyDelivered(){
  for(OrderItem* it=items;it!=NULL;it=it->next){
   if(it->delivered>0){
    return true;
   }
  }
  return false;
 }
 void show(){
  cout<<id<<" | customer "<<customerId<<" | status: "<<status;
  if(robotId!=""){
   cout<<" | robot "<<robotId;
  }
  cout<<endl;
  for(OrderItem* it=items;it!=NULL;it=it->next){
   cout<<"     "<<it->productId<<" x "<<it->quantity<<" (delivered "<<it->delivered<<")"<<endl;
  }
 }
};
// the first come first served queue of pending orders (holds order IDs)
IdQueue orderQueue;
class OrderManager{
public:
 Order* head;
 Order* tail;
 OrderManager(){
  head=NULL;
  tail=NULL;
 }
 ~OrderManager(){
  while(head!=NULL){
   Order* t=head;
   head=head->next;
   delete t;
  }
 }
 Order* find(string id){
  for(Order* o=head;o!=NULL;o=o->next){
   if(o->id==id){
    return o;
   }
  }
  return NULL;
 }
 // add an order to the main list and to the rear of the queue
 void addToList(Order* o){
  if(head==NULL){
   head=o;
   tail=o;
  }
  else{
   tail->next=o;
   tail=o;
  }
  orderQueue.enqueue(o->id);
 }
 // load orders: ORDERID,CUSTOMERID,P01:5;P02:3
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
   if(splitText(line,',',p,3)!=3){
    cout<<"Bad line skipped: "<<line<<endl;
    continue;
   }
   string oid=toUpper(p[0]);
   string cid=toUpper(p[1]);
   if(!validId(oid,"O")||!validId(cid,"CU")){
    cout<<"Rejected order line (bad order or customer ID): "<<line<<endl;
    continue;
   }
   if(find(oid)!=NULL){
    cout<<"Rejected order "<<oid<<": duplicate order ID."<<endl;
    continue;
   }
   Order* o=new Order(oid,cid);
   string parts[30];
   int n=splitText(p[2],';',parts,30);
   bool ok=(n>0&&n<=30);
   for(int i=0;i<n&&ok;i++){
    string pq[2];
    if(splitText(parts[i],':',pq,2)!=2||!isInt(pq[1])||toInt(pq[1])<=0||tree.find(toUpper(pq[0]))==NULL){
     ok=false;
    }
    else{
     o->addItem(toUpper(pq[0]),toInt(pq[1]));
    }
   }
   if(!ok||o->items==NULL){
    cout<<"Rejected order "<<oid<<": unknown product or bad quantity."<<endl;
    delete o;
    continue;
   }
   addToList(o);
   loaded++;
  }
  cout<<loaded<<" orders loaded from "<<file<<endl;
 }
 // create a new order by asking the user
 void addNew(){
  string id=readId("New order ID (like O201): ");
  if(!validId(id,"O")){
   cout<<"Order ID must look like O101."<<endl;
   return;
  }
  if(find(id)!=NULL){
   cout<<"Order ID already exists."<<endl;
   return;
  }
  string cust=readId("Customer ID (like CU12): ");
  if(!validId(cust,"CU")){
   cout<<"Customer ID must look like CU12."<<endl;
   return;
  }
  Order* o=new Order(id,cust);
  readItemsInto(o);
  if(o->items==NULL){
   cout<<"An order needs at least one product, order not created."<<endl;
   delete o;
   return;
  }
  addToList(o);
  cout<<"Order "<<id<<" created and added to the rear of the queue."<<endl;
 }
 // keep asking for products until the user types 0
 void readItemsInto(Order* o){
  while(!inputClosed){
   string pid=readId("Product ID (0 to finish): ");
   if(pid==""||pid=="0"){
    break;
   }
   if(tree.find(pid)==NULL){
    cout<<"Product not found in the inventory tree."<<endl;
    continue;
   }
   int q=readInt("Quantity: ",1,100000);
   o->addItem(pid,q);
  }
 }
 // add more products to an existing pending order
 void addProducts(){
  string id=readId("Order ID: ");
  Order* o=find(id);
  if(o==NULL){
   cout<<"Order not found."<<endl;
   return;
  }
  if(o->status!="Pending"){
   cout<<"Items can only be added to a Pending order."<<endl;
   return;
  }
  readItemsInto(o);
  o->show();
 }
 void search(){
  Order* o=find(readId("Order ID: "));
  if(o==NULL){
   cout<<"Order not found."<<endl;
   return;
  }
  o->show();
 }
 // put every Pending order that is not in the queue at the rear
 void enqueuePending(){
  int c=0;
  for(Order* o=head;o!=NULL;o=o->next){
   if(o->status=="Pending"&&!orderQueue.contains(o->id)){
    orderQueue.enqueue(o->id);
    c++;
   }
  }
  cout<<c<<" pending order(s) added to the queue."<<endl;
 }
 // show the queue from front to rear without removing anything
 void showQueue(){
  if(orderQueue.isEmpty()){
   cout<<"The order queue is empty."<<endl;
   return;
  }
  int pos=1;
  for(QueueNode* q=orderQueue.front;q!=NULL;q=q->next){
   cout<<"Position "<<pos<<": ";
   find(q->id)->show();
   pos++;
  }
 }
 void peek(){
  if(orderQueue.isEmpty()){
   cout<<"The order queue is empty."<<endl;
   return;
  }
  cout<<"Front order: ";
  find(orderQueue.peek())->show();
  cout<<"Queue size: "<<orderQueue.size<<endl;
 }
 // cancel an order, Pending / Reserved / Assigned (before any trip) are allowed
 void cancel(){
  string id=readId("Order ID to cancel: ");
  Order* o=find(id);
  if(o==NULL){
   cout<<"Order not found."<<endl;
   return;
  }
  if(o->status=="Pending"){
   orderQueue.removeId(id);
   o->status="Cancelled";
   cout<<"Pending order cancelled and removed from the queue."<<endl;
   return;
  }
  if(o->status=="Reserved"||o->status=="Assigned"){
   if(o->anyDelivered()){
    cout<<"A trip already started, use Cancel Assignment in the execution menu."<<endl;
    return;
   }
   tree.releaseOrder(id);
   fleet.freeRobot(o->robotId);
   delete o->plan;
   o->plan=NULL;
   o->robotId="";
   o->status="Cancelled";
   cout<<"Order cancelled, reservations released and robot freed."<<endl;
   return;
  }
  cout<<"An order with status "<<o->status<<" cannot be cancelled."<<endl;
 }
 // remove anything from the queue that is not Pending any more
 void removeCancelledFromQueue(){
  int removed=0;
  bool again=true;
  while(again){
   again=false;
   for(QueueNode* q=orderQueue.front;q!=NULL;q=q->next){
    Order* o=find(q->id);
    if(o==NULL||o->status!="Pending"){
     string id=q->id;
     orderQueue.removeId(id);
     removed++;
     again=true;
     break;
    }
   }
  }
  cout<<removed<<" order(s) removed from the queue."<<endl;
 }
 void showAll(){
  if(head==NULL){
   cout<<"No orders."<<endl;
   return;
  }
  for(Order* o=head;o!=NULL;o=o->next){
   o->show();
  }
 }
 void showCompletedAndPending(){
  cout<<"--- Completed orders ---"<<endl;
  int c=0;
  for(Order* o=head;o!=NULL;o=o->next){
   if(o->status=="Completed"){
    o->show();
    c++;
   }
  }
  if(c==0){
   cout<<"none"<<endl;
  }
  cout<<"--- Pending orders ---"<<endl;
  c=0;
  for(Order* o=head;o!=NULL;o=o->next){
   if(o->status=="Pending"){
    o->show();
    c++;
   }
  }
  if(c==0){
   cout<<"none"<<endl;
  }
 }
};
OrderManager orders;
