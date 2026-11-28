// one node of the queue, stores an ID (order ID, robot ID or location ID)
class QueueNode{
public:
 string id;
 QueueNode* next;
 QueueNode(string i){
  id=i;
  next=NULL;
 }
};
// simple linked list queue with a front and a rear pointer
class IdQueue{
public:
 QueueNode* front;
 QueueNode* rear;
 int size;
 IdQueue(){
  front=NULL;
  rear=NULL;
  size=0;
 }
 ~IdQueue(){
  while(front!=NULL){
   QueueNode* t=front;
   front=front->next;
   delete t;
  }
 }
 bool isEmpty(){
  return front==NULL;
 }
 // add at the rear
 void enqueue(string id){
  QueueNode* n=new QueueNode(id);
  if(rear==NULL){
   front=n;
   rear=n;
  }
  else{
   rear->next=n;
   rear=n;
  }
  size++;
 }
 // add at the front (used when an assignment is cancelled)
 void enqueueFront(string id){
  QueueNode* n=new QueueNode(id);
  n->next=front;
  front=n;
  if(rear==NULL){
   rear=n;
  }
  size++;
 }
 // remove from the front and give back its ID
 string dequeue(){
  if(front==NULL){
   return "";
  }
  QueueNode* t=front;
  string id=t->id;
  front=front->next;
  if(front==NULL){
   rear=NULL;
  }
  delete t;
  size--;
  return id;
 }
 // look at the front without removing
 string peek(){
  if(front==NULL){
   return "";
  }
  return front->id;
 }
 bool contains(string id){
  for(QueueNode* t=front;t!=NULL;t=t->next){
   if(t->id==id){
    return true;
   }
  }
  return false;
 }
 // remove an ID from anywhere in the queue (linear scan)
 bool removeId(string id){
  QueueNode* prev=NULL;
  QueueNode* cur=front;
  while(cur!=NULL){
   if(cur->id==id){
    if(prev==NULL){
     front=cur->next;
    }
    else{
     prev->next=cur->next;
    }
    if(cur==rear){
     rear=prev;
    }
    delete cur;
    size--;
    return true;
   }
   prev=cur;
   cur=cur->next;
  }
  return false;
 }
 void display(){
  cout<<"Front -> ";
  for(QueueNode* t=front;t!=NULL;t=t->next){
   cout<<t->id<<" -> ";
  }
  cout<<"NULL"<<endl;
 }
};
