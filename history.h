// ---------- Module 8: operation history (stack) and undo ----------
// kinds of reversible operations
const int QUANTITY_UPDATE=1;
const int BLOCK_PATHWAY=2;
const int MAINTENANCE_CHANGE=3;
class HistoryEntry{
public:
 int kind;
 string first;
 string second;
 int oldQty;
 int newQty;
 string oldStatus;
 HistoryEntry* next;
 HistoryEntry(int k){
  kind=k;
  first="";
  second="";
  oldQty=0;
  newQty=0;
  oldStatus="";
  next=NULL;
 }
 void show(){
  if(kind==QUANTITY_UPDATE){
   cout<<"Quantity update: product "<<first<<", rack "<<second<<", old "<<oldQty<<", new "<<newQty<<endl;
  }
  else if(kind==BLOCK_PATHWAY){
   cout<<"Block pathway: "<<first<<" - "<<second<<" (old status "<<oldStatus<<")"<<endl;
  }
  else{
   cout<<"Maintenance change: robot "<<first<<" (old status "<<oldStatus<<")"<<endl;
  }
 }
};
class HistoryStack{
public:
 HistoryEntry* top;
 HistoryStack(){
  top=NULL;
 }
 ~HistoryStack(){
  while(top!=NULL){
   pop();
  }
 }
 void push(HistoryEntry* e){
  e->next=top;
  top=e;
 }
 void pop(){
  if(top==NULL){
   return;
  }
  HistoryEntry* t=top;
  top=top->next;
  delete t;
 }
 void recordQuantity(string productId,string rackId,int oldQty,int newQty){
  HistoryEntry* e=new HistoryEntry(QUANTITY_UPDATE);
  e->first=productId;
  e->second=rackId;
  e->oldQty=oldQty;
  e->newQty=newQty;
  push(e);
 }
 void recordBlock(string a,string b){
  HistoryEntry* e=new HistoryEntry(BLOCK_PATHWAY);
  e->first=a;
  e->second=b;
  e->oldStatus="OPEN";
  push(e);
 }
 void recordMaintenance(string robotId,string oldStatus){
  HistoryEntry* e=new HistoryEntry(MAINTENANCE_CHANGE);
  e->first=robotId;
  e->oldStatus=oldStatus;
  push(e);
 }
 void showTop(){
  if(top==NULL){
   cout<<"History is empty."<<endl;
   return;
  }
  cout<<"Most recent operation: ";
  top->show();
 }
 void showAll(){
  if(top==NULL){
   cout<<"History is empty."<<endl;
   return;
  }
  int n=1;
  for(HistoryEntry* e=top;e!=NULL;e=e->next){
   cout<<n<<". ";
   e->show();
   n++;
  }
 }
 // undo the most recent operation, if it breaks consistency it is rejected and stays on the stack
 void undo(){
  if(top==NULL){
   cout<<"Nothing to undo."<<endl;
   return;
  }
  if(top->kind==QUANTITY_UPDATE){
   Product* p=tree.find(top->first);
   if(p==NULL){
    cout<<"Undo rejected: product "<<top->first<<" no longer exists."<<endl;
    return;
   }
   RackEntry* e=p->findRack(top->second);
   if(e==NULL){
    cout<<"Undo rejected: rack entry "<<top->second<<" no longer exists for "<<top->first<<"."<<endl;
    return;
   }
   if(top->oldQty<e->reserved){
    cout<<"Undo rejected: restored quantity "<<top->oldQty<<" would be lower than the reserved quantity "<<e->reserved<<"."<<endl;
    return;
   }
   e->total=top->oldQty;
   cout<<"Undone: "<<top->first<<" at "<<top->second<<" restored to "<<top->oldQty<<"."<<endl;
  }
  else if(top->kind==BLOCK_PATHWAY){
   int result=graph.setBlocked(top->first,top->second,false);
   if(result==0){
    cout<<"Pathway no longer exists, nothing to reopen. Entry removed."<<endl;
   }
   else{
    cout<<"Undone: pathway "<<top->first<<" - "<<top->second<<" is OPEN again."<<endl;
   }
  }
  else{
   Robot* r=fleet.find(top->first);
   if(r==NULL){
    cout<<"Undo rejected: robot no longer exists."<<endl;
    return;
   }
   if(r->status=="Assigned"||r->status=="Charging"||r->status=="Waiting for Charging"){
    cout<<"Undo rejected: robot "<<r->id<<" is now "<<r->status<<"."<<endl;
    return;
   }
   r->status=top->oldStatus;
   cout<<"Undone: robot "<<r->id<<" status restored to "<<top->oldStatus<<"."<<endl;
  }
  pop();
 }
};
HistoryStack history;
