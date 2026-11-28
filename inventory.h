// ---------- Module 2: product inventory (AVL tree + rack linked lists) ----------
// one reservation record: which order reserved how much
class Reservation{
public:
 string orderId;
 int quantity;
 Reservation* next;
 Reservation(string o,int q){
  orderId=o;
  quantity=q;
  next=NULL;
 }
};
// one rack that holds a product
class RackEntry{
public:
 string rackId;
 int total;
 int reserved;
 Reservation* reservations;
 RackEntry* next;
 RackEntry(string r,int t){
  rackId=r;
  total=t;
  reserved=0;
  reservations=NULL;
  next=NULL;
 }
 ~RackEntry(){
  while(reservations!=NULL){
   Reservation* t=reservations;
   reservations=reservations->next;
   delete t;
  }
 }
 int available(){
  return total-reserved;
 }
 // how much this order has reserved here
 int reservedFor(string orderId){
  for(Reservation* r=reservations;r!=NULL;r=r->next){
   if(r->orderId==orderId){
    return r->quantity;
   }
  }
  return 0;
 }
 // reserve quantity for an order (reserved total and records stay equal)
 void reserve(string orderId,int qty){
  for(Reservation* r=reservations;r!=NULL;r=r->next){
   if(r->orderId==orderId){
    r->quantity=r->quantity+qty;
    reserved=reserved+qty;
    return;
   }
  }
  Reservation* n=new Reservation(orderId,qty);
  if(reservations==NULL){
   reservations=n;
  }
  else{
   Reservation* t=reservations;
   while(t->next!=NULL){
    t=t->next;
   }
   t->next=n;
  }
  reserved=reserved+qty;
 }
 // take the collected quantity out of stock and out of the reservation
 bool collect(string orderId,int qty){
  Reservation* prev=NULL;
  Reservation* r=reservations;
  while(r!=NULL){
   if(r->orderId==orderId){
    if(r->quantity<qty||total<qty){
     return false;
    }
    r->quantity=r->quantity-qty;
    if(r->quantity==0){
     if(prev==NULL){
      reservations=r->next;
     }
     else{
      prev->next=r->next;
     }
     delete r;
    }
    reserved=reserved-qty;
    total=total-qty;
    return true;
   }
   prev=r;
   r=r->next;
  }
  return false;
 }
 // give back everything this order still has reserved here
 int releaseOrder(string orderId){
  Reservation* prev=NULL;
  Reservation* r=reservations;
  while(r!=NULL){
   if(r->orderId==orderId){
    int q=r->quantity;
    if(prev==NULL){
     reservations=r->next;
    }
    else{
     prev->next=r->next;
    }
    delete r;
    reserved=reserved-q;
    return q;
   }
   prev=r;
   r=r->next;
  }
  return 0;
 }
};
// one product = one node of the AVL tree
class Product{
public:
 string id;
 string name;
 double weight;
 int reorderLevel;
 RackEntry* racks;
 Product* left;
 Product* right;
 int height;
 Product(string i,string n,double w,int r){
  id=i;
  name=n;
  weight=w;
  reorderLevel=r;
  racks=NULL;
  left=NULL;
  right=NULL;
  height=1;
 }
 ~Product(){
  clearRacks();
 }
 void clearRacks(){
  while(racks!=NULL){
   RackEntry* t=racks;
   racks=racks->next;
   delete t;
  }
 }
 RackEntry* findRack(string rackId){
  for(RackEntry* e=racks;e!=NULL;e=e->next){
   if(e->rackId==rackId){
    return e;
   }
  }
  return NULL;
 }
 int rackCount(){
  int c=0;
  for(RackEntry* e=racks;e!=NULL;e=e->next){
   c++;
  }
  return c;
 }
 // add a rack entry at the end of the list
 void addRack(string rackId,int qty){
  RackEntry* n=new RackEntry(rackId,qty);
  if(racks==NULL){
   racks=n;
   return;
  }
  RackEntry* t=racks;
  while(t->next!=NULL){
   t=t->next;
  }
  t->next=n;
 }
 void removeRack(string rackId){
  RackEntry* prev=NULL;
  RackEntry* cur=racks;
  while(cur!=NULL){
   if(cur->rackId==rackId){
    if(prev==NULL){
     racks=cur->next;
    }
    else{
     prev->next=cur->next;
    }
    delete cur;
    return;
   }
   prev=cur;
   cur=cur->next;
  }
 }
 int totalStock(){
  int s=0;
  for(RackEntry* e=racks;e!=NULL;e=e->next){
   s=s+e->total;
  }
  return s;
 }
 int availableStock(){
  int s=0;
  for(RackEntry* e=racks;e!=NULL;e=e->next){
   s=s+e->available();
  }
  return s;
 }
 bool hasReservation(){
  for(RackEntry* e=racks;e!=NULL;e=e->next){
   if(e->reserved>0){
    return true;
   }
  }
  return false;
 }
 void showRacks(){
  cout<<id<<" - "<<name<<" (unit weight "<<fmt1(weight)<<" kg, reorder level "<<reorderLevel<<")"<<endl;
  if(racks==NULL){
   cout<<"    no racks hold this product"<<endl;
  }
  for(RackEntry* e=racks;e!=NULL;e=e->next){
   cout<<"    "<<e->rackId<<"  total "<<e->total<<"  reserved "<<e->reserved<<"  available "<<e->available()<<endl;
  }
 }
};
class ProductTree{
public:
 Product* root;
 ProductTree(){
  root=NULL;
 }
 ~ProductTree(){
  destroy(root);
 }
 void destroy(Product* n){
  if(n==NULL){
   return;
  }
  destroy(n->left);
  destroy(n->right);
  delete n;
 }
 int height(Product* n){
  if(n==NULL){
   return 0;
  }
  return n->height;
 }
 void updateHeight(Product* n){
  int l=height(n->left);
  int r=height(n->right);
  if(l>r){
   n->height=l+1;
  }
  else{
   n->height=r+1;
  }
 }
 int balanceOf(Product* n){
  return height(n->left)-height(n->right);
 }
 Product* rotateRight(Product* y){
  Product* x=y->left;
  y->left=x->right;
  x->right=y;
  updateHeight(y);
  updateHeight(x);
  return x;
 }
 Product* rotateLeft(Product* x){
  Product* y=x->right;
  x->right=y->left;
  y->left=x;
  updateHeight(x);
  updateHeight(y);
  return y;
 }
 // fix the height and rotate if the node is out of balance
 Product* balanceNode(Product* n){
  updateHeight(n);
  int b=balanceOf(n);
  if(b>1){
   if(balanceOf(n->left)<0){
    n->left=rotateLeft(n->left);
   }
   return rotateRight(n);
  }
  if(b<-1){
   if(balanceOf(n->right)>0){
    n->right=rotateRight(n->right);
   }
   return rotateLeft(n);
  }
  return n;
 }
 Product* find(string id){
  Product* cur=root;
  while(cur!=NULL){
   if(id==cur->id){
    return cur;
   }
   if(id<cur->id){
    cur=cur->left;
   }
   else{
    cur=cur->right;
   }
  }
  return NULL;
 }
 Product* insertNode(Product* n,Product* np){
  if(n==NULL){
   return np;
  }
  if(np->id<n->id){
   n->left=insertNode(n->left,np);
  }
  else{
   n->right=insertNode(n->right,np);
  }
  return balanceNode(n);
 }
 bool insert(string id,string name,double weight,int reorder){
  if(!validId(id,"P")){
   cout<<"Rejected: product ID must look like P101."<<endl;
   return false;
  }
  if(find(id)!=NULL){
   cout<<"Rejected: product "<<id<<" already exists."<<endl;
   return false;
  }
  if(weight<=0){
   cout<<"Rejected: unit weight must be greater than 0."<<endl;
   return false;
  }
  root=insertNode(root,new Product(id,name,weight,reorder));
  return true;
 }
 Product* removeNode(Product* n,string id){
  if(n==NULL){
   return NULL;
  }
  if(id<n->id){
   n->left=removeNode(n->left,id);
  }
  else if(id>n->id){
   n->right=removeNode(n->right,id);
  }
  else{
   // zero or one child: just replace the node with its child
   if(n->left==NULL||n->right==NULL){
    Product* child=n->left;
    if(child==NULL){
     child=n->right;
    }
    n->left=NULL;
    n->right=NULL;
    delete n;
    return child;
   }
   // two children: copy the smallest node of the right side into this node
   Product* s=n->right;
   while(s->left!=NULL){
    s=s->left;
   }
   n->clearRacks();
   n->id=s->id;
   n->name=s->name;
   n->weight=s->weight;
   n->reorderLevel=s->reorderLevel;
   n->racks=s->racks;
   s->racks=NULL;
   string successorId=s->id;
   n->right=removeNode(n->right,successorId);
  }
  return balanceNode(n);
 }
 // delete a product, not allowed when a rack holds a reservation for it
 bool remove(string id){
  Product* p=find(id);
  if(p==NULL){
   cout<<"Product not found."<<endl;
   return false;
  }
  if(p->hasReservation()){
   cout<<"Cannot delete: a rack holds a reservation for this product."<<endl;
   return false;
  }
  root=removeNode(root,id);
  return true;
 }
 void showInOrder(Product* n){
  if(n==NULL){
   return;
  }
  showInOrder(n->left);
  cout<<padRight(n->id,6)<<padRight(n->name,18)<<padRight(fmt1(n->weight)+" kg",10)<<"reorder "<<padRight(to_string(n->reorderLevel),5)<<"total "<<padRight(to_string(n->totalStock()),5)<<"available "<<n->availableStock()<<endl;
  showInOrder(n->right);
 }
 void showAll(){
  if(root==NULL){
   cout<<"No products."<<endl;
   return;
  }
  showInOrder(root);
 }
 // print products whose available stock is below the reorder level
 void showLowStock(Product* n,int& found){
  if(n==NULL){
   return;
  }
  showLowStock(n->left,found);
  if(n->availableStock()<n->reorderLevel){
   cout<<n->id<<" "<<n->name<<": available "<<n->availableStock()<<" < reorder level "<<n->reorderLevel<<endl;
   found++;
  }
  showLowStock(n->right,found);
 }
 // remove every reservation of one order from all racks of all products
 void releaseOrder(Product* n,string orderId){
  if(n==NULL){
   return;
  }
  releaseOrder(n->left,orderId);
  for(RackEntry* e=n->racks;e!=NULL;e=e->next){
   e->releaseOrder(orderId);
  }
  releaseOrder(n->right,orderId);
 }
 void releaseOrder(string orderId){
  releaseOrder(root,orderId);
 }
 // count nodes (used to show tree size)
 int countNodes(Product* n){
  if(n==NULL){
   return 0;
  }
  return 1+countNodes(n->left)+countNodes(n->right);
 }
};
ProductTree tree;
// load products: ID,NAME,UNITWEIGHT,REORDERLEVEL
void loadProducts(string file){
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
  string p[4];
  if(splitText(line,',',p,4)!=4||!isNumber(p[2])||!isInt(p[3])||toInt(p[3])<0){
   cout<<"Bad line skipped: "<<line<<endl;
   continue;
  }
  if(tree.insert(toUpper(p[0]),p[1],toDouble(p[2]),toInt(p[3]))){
   loaded++;
  }
 }
 cout<<loaded<<" products loaded from "<<file<<endl;
}
// add a rack entry to a product (rack must exist, no duplicate rack for the same product)
bool addRackEntry(string productId,string rackId,int qty){
 Product* p=tree.find(productId);
 if(p==NULL){
  cout<<"Product "<<productId<<" not found."<<endl;
  return false;
 }
 if(!rackTable.exists(rackId)){
  cout<<"Rack "<<rackId<<" does not exist in racks file."<<endl;
  return false;
 }
 if(p->findRack(rackId)!=NULL){
  cout<<"Product "<<productId<<" already has an entry for rack "<<rackId<<"."<<endl;
  return false;
 }
 if(qty<0){
  cout<<"Quantity cannot be negative."<<endl;
  return false;
 }
 p->addRack(rackId,qty);
 return true;
}
// load inventory: PRODUCTID,RACKID,QUANTITY
void loadInventory(string file){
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
  if(addRackEntry(toUpper(p[0]),toUpper(p[1]),toInt(p[2]))){
   loaded++;
  }
 }
 cout<<loaded<<" inventory lines loaded from "<<file<<endl;
}
