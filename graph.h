// ---------- Module 1: warehouse layout (graph with adjacency list) ----------
// a route is a list of location IDs with the total distance
class Route{
public:
 string* stops;
 int count;
 int distance;
 bool found;
 Route(){
  stops=NULL;
  count=0;
  distance=0;
  found=false;
 }
 Route(const Route& other){
  copyFrom(other);
 }
 Route& operator=(const Route& other){
  if(this!=&other){
   delete[] stops;
   copyFrom(other);
  }
  return *this;
 }
 ~Route(){
  delete[] stops;
 }
 // copy the data of another route
 void copyFrom(const Route& other){
  count=other.count;
  distance=other.distance;
  found=other.found;
  stops=NULL;
  if(count>0){
   stops=new string[count];
   for(int i=0;i<count;i++){
    stops[i]=other.stops[i];
   }
  }
 }
 void show(){
  if(!found){
   cout<<"No route";
   return;
  }
  for(int i=0;i<count;i++){
   cout<<stops[i];
   if(i<count-1){
    cout<<" -> ";
   }
  }
 }
};
// one pathway end, stored in the adjacency list of a location
class Edge{
public:
 string to;
 int distance;
 bool blocked;
 Edge* next;
 Edge(string t,int d){
  to=t;
  distance=d;
  blocked=false;
  next=NULL;
 }
};
// one location (graph node)
class Location{
public:
 string id;
 string type;
 string name;
 Edge* edges;
 Location* next;
 // temporary values used by BFS and Dijkstra
 bool visited;
 int dist;
 int hops;
 Location* prev;
 bool done;
 Location(string i,string t,string n){
  id=i;
  type=t;
  name=n;
  edges=NULL;
  next=NULL;
  visited=false;
  dist=INF;
  hops=INF;
  prev=NULL;
  done=false;
 }
 ~Location(){
  while(edges!=NULL){
   Edge* t=edges;
   edges=edges->next;
   delete t;
  }
 }
};
class Graph{
public:
 Location* head;
 Location* tail;
 int count;
 Graph(){
  head=NULL;
  tail=NULL;
  count=0;
 }
 ~Graph(){
  while(head!=NULL){
   Location* t=head;
   head=head->next;
   delete t;
  }
 }
 Location* findLocation(string id){
  for(Location* p=head;p!=NULL;p=p->next){
   if(p->id==id){
    return p;
   }
  }
  return NULL;
 }
 bool validType(string t){
  return t=="RACK"||t=="PACKING"||t=="CHARGING";
 }
 // add a new location, ID must be new and type must be valid
 bool addLocation(string id,string type,string name){
  if(!validId(id,"L")){
   cout<<"Rejected: location ID must look like L01."<<endl;
   return false;
  }
  if(!validType(type)){
   cout<<"Rejected: type must be RACK, PACKING or CHARGING."<<endl;
   return false;
  }
  if(findLocation(id)!=NULL){
   cout<<"Rejected: location "<<id<<" already exists."<<endl;
   return false;
  }
  Location* n=new Location(id,type,name);
  if(tail==NULL){
   head=n;
   tail=n;
  }
  else{
   tail->next=n;
   tail=n;
  }
  count++;
  return true;
 }
 // find the edge that goes from location a to location b
 Edge* findEdge(string a,string b){
  Location* la=findLocation(a);
  if(la==NULL){
   return NULL;
  }
  for(Edge* e=la->edges;e!=NULL;e=e->next){
   if(e->to==b){
    return e;
   }
  }
  return NULL;
 }
 // add the edge at the end of the list of one location
 void addEdgeTo(Location* from,string to,int d,bool blocked){
  Edge* e=new Edge(to,d);
  e->blocked=blocked;
  if(from->edges==NULL){
   from->edges=e;
  }
  else{
   Edge* t=from->edges;
   while(t->next!=NULL){
    t=t->next;
   }
   t->next=e;
  }
 }
 // add pathway in both directions (undirected graph)
 bool addPathway(string a,string b,int d,bool blocked){
  Location* la=findLocation(a);
  Location* lb=findLocation(b);
  if(la==NULL||lb==NULL){
   cout<<"Rejected: both locations must exist."<<endl;
   return false;
  }
  if(a==b){
   cout<<"Rejected: a pathway needs two different locations."<<endl;
   return false;
  }
  if(d<=0){
   cout<<"Rejected: distance must be greater than 0."<<endl;
   return false;
  }
  if(findEdge(a,b)!=NULL){
   cout<<"Rejected: pathway "<<a<<"-"<<b<<" already exists."<<endl;
   return false;
  }
  addEdgeTo(la,b,d,blocked);
  addEdgeTo(lb,a,d,blocked);
  return true;
 }
 // delete one edge from the list of a location
 void removeEdgeFrom(Location* from,string to){
  Edge* prev=NULL;
  Edge* cur=from->edges;
  while(cur!=NULL){
   if(cur->to==to){
    if(prev==NULL){
     from->edges=cur->next;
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
 // remove the pathway from both adjacency lists
 bool removePathway(string a,string b){
  if(findEdge(a,b)==NULL){
   return false;
  }
  removeEdgeFrom(findLocation(a),b);
  removeEdgeFrom(findLocation(b),a);
  return true;
 }
 // block or reopen a pathway, returns 0 = not found, 1 = changed, 2 = was already in that state
 int setBlocked(string a,string b,bool blocked){
  Edge* e1=findEdge(a,b);
  Edge* e2=findEdge(b,a);
  if(e1==NULL||e2==NULL){
   return 0;
  }
  if(e1->blocked==blocked){
   return 2;
  }
  e1->blocked=blocked;
  e2->blocked=blocked;
  return 1;
 }
 // BFS: are the two locations connected using only OPEN pathways?
 bool isConnected(string a,string b){
  Location* s=findLocation(a);
  Location* t=findLocation(b);
  if(s==NULL||t==NULL){
   return false;
  }
  for(Location* p=head;p!=NULL;p=p->next){
   p->visited=false;
  }
  IdQueue q;
  s->visited=true;
  q.enqueue(a);
  while(!q.isEmpty()){
   string id=q.dequeue();
   if(id==b){
    return true;
   }
   Location* cur=findLocation(id);
   for(Edge* e=cur->edges;e!=NULL;e=e->next){
    if(e->blocked){
     continue;
    }
    Location* nb=findLocation(e->to);
    if(!nb->visited){
     nb->visited=true;
     q.enqueue(nb->id);
    }
   }
  }
  return false;
 }
 // Dijkstra: shortest route using only OPEN pathways
 // tie rule: same distance -> fewer locations; still tied -> the one found first (earlier in the location list) is kept
 Route shortest(string from,string to){
  Route r;
  Location* s=findLocation(from);
  Location* t=findLocation(to);
  if(s==NULL||t==NULL){
   return r;
  }
  for(Location* p=head;p!=NULL;p=p->next){
   p->dist=INF;
   p->hops=INF;
   p->prev=NULL;
   p->done=false;
  }
  s->dist=0;
  s->hops=1;
  while(true){
   // pick the unfinished location with the smallest distance
   Location* cur=NULL;
   for(Location* p=head;p!=NULL;p=p->next){
    if(!p->done&&p->dist<INF){
     if(cur==NULL||p->dist<cur->dist||(p->dist==cur->dist&&p->hops<cur->hops)){
      cur=p;
     }
    }
   }
   if(cur==NULL){
    break;
   }
   cur->done=true;
   if(cur==t){
    break;
   }
   for(Edge* e=cur->edges;e!=NULL;e=e->next){
    if(e->blocked){
     continue;
    }
    Location* nb=findLocation(e->to);
    if(nb->done){
     continue;
    }
    int newDist=cur->dist+e->distance;
    int newHops=cur->hops+1;
    if(newDist<nb->dist||(newDist==nb->dist&&newHops<nb->hops)){
     nb->dist=newDist;
     nb->hops=newHops;
     nb->prev=cur;
    }
   }
  }
  if(t->dist>=INF){
   return r;
  }
  // build the list of stops by walking back from the target
  int n=0;
  for(Location* p=t;p!=NULL;p=p->prev){
   n++;
  }
  r.stops=new string[n];
  r.count=n;
  r.distance=t->dist;
  r.found=true;
  int i=n-1;
  for(Location* p=t;p!=NULL;p=p->prev){
   r.stops[i]=p->id;
   i--;
  }
  return r;
 }
 // true if every pathway of the route still exists and is OPEN
 bool routeIsOpen(Route& r){
  if(!r.found){
   return false;
  }
  for(int i=0;i<r.count-1;i++){
   Edge* e=findEdge(r.stops[i],r.stops[i+1]);
   if(e==NULL||e->blocked){
    return false;
   }
  }
  return true;
 }
 void showAll(){
  if(head==NULL){
   cout<<"No locations loaded."<<endl;
   return;
  }
  for(Location* p=head;p!=NULL;p=p->next){
   cout<<p->id<<" ["<<p->type<<"] "<<p->name<<endl;
   if(p->edges==NULL){
    cout<<"    (no pathways)"<<endl;
   }
   for(Edge* e=p->edges;e!=NULL;e=e->next){
    cout<<"    -> "<<e->to<<" (distance "<<e->distance<<")";
    if(e->blocked){
     cout<<"  ** BLOCKED **";
    }
    cout<<endl;
   }
  }
 }
 // load locations: ID,TYPE,NAME
 void loadLocations(string file){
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
   if(addLocation(toUpper(p[0]),toUpper(p[1]),p[2])){
    loaded++;
   }
  }
  cout<<loaded<<" locations loaded from "<<file<<endl;
 }
 // load pathways: LOC1,LOC2,DISTANCE,STATUS
 void loadPathways(string file){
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
   if(splitText(line,',',p,4)!=4||!isInt(p[2])){
    cout<<"Bad line skipped: "<<line<<endl;
    continue;
   }
   string status=toUpper(p[3]);
   if(status!="OPEN"&&status!="BLOCKED"){
    cout<<"Bad status skipped: "<<line<<endl;
    continue;
   }
   if(addPathway(toUpper(p[0]),toUpper(p[1]),toInt(p[2]),status=="BLOCKED")){
    loaded++;
   }
  }
  cout<<loaded<<" pathways loaded from "<<file<<endl;
 }
};
Graph graph;
// one rack and the location where it is installed
class RackInfo{
public:
 string rackId;
 string locationId;
 RackInfo* next;
 RackInfo(string r,string l){
  rackId=r;
  locationId=l;
  next=NULL;
 }
};
// list of all racks loaded from racks.txt
class RackTable{
public:
 RackInfo* head;
 RackTable(){
  head=NULL;
 }
 ~RackTable(){
  while(head!=NULL){
   RackInfo* t=head;
   head=head->next;
   delete t;
  }
 }
 // location of a rack, empty text if the rack does not exist
 string locationOf(string rackId){
  for(RackInfo* p=head;p!=NULL;p=p->next){
   if(p->rackId==rackId){
    return p->locationId;
   }
  }
  return "";
 }
 bool exists(string rackId){
  return locationOf(rackId)!="";
 }
 bool add(string rackId,string locId){
  if(!validId(rackId,"RK")){
   cout<<"Rejected rack "<<rackId<<": ID must look like RK01."<<endl;
   return false;
  }
  if(exists(rackId)){
   cout<<"Rejected rack "<<rackId<<": duplicate."<<endl;
   return false;
  }
  Location* l=graph.findLocation(locId);
  if(l==NULL||l->type!="RACK"){
   cout<<"Rejected rack "<<rackId<<": "<<locId<<" is not a RACK location."<<endl;
   return false;
  }
  RackInfo* n=new RackInfo(rackId,locId);
  if(head==NULL){
   head=n;
  }
  else{
   RackInfo* t=head;
   while(t->next!=NULL){
    t=t->next;
   }
   t->next=n;
  }
  return true;
 }
 // load racks: RACKID,LOCATIONID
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
   string p[2];
   if(splitText(line,',',p,2)!=2){
    cout<<"Bad line skipped: "<<line<<endl;
    continue;
   }
   if(add(toUpper(p[0]),toUpper(p[1]))){
    loaded++;
   }
  }
  cout<<loaded<<" racks loaded from "<<file<<endl;
 }
};
RackTable rackTable;
