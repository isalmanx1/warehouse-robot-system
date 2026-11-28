#include <iostream>
#include <string>
#include <fstream>
using namespace std;
// very big number used as "infinity" for distances
const int INF=1000000000;
// becomes true when keyboard input ends, so loops can stop safely
bool inputClosed=false;
// remove spaces and line endings from both sides of a string
string trim(string s){
 int start=0;
 int end=(int)s.length()-1;
 while(start<=end&&(s[start]==' '||s[start]=='\t'||s[start]=='\r'||s[start]=='\n')){
  start++;
 }
 while(end>=start&&(s[end]==' '||s[end]=='\t'||s[end]=='\r'||s[end]=='\n')){
  end--;
 }
 return s.substr(start,end-start+1);
}
// true if the string has only digits
bool isDigits(string s){
 if(s.length()==0){
  return false;
 }
 for(int i=0;i<(int)s.length();i++){
  if(s[i]<'0'||s[i]>'9'){
   return false;
  }
 }
 return true;
}
// true if the string is a whole number (can start with -)
bool isInt(string s){
 if(s.length()==0){
  return false;
 }
 if(s[0]=='-'){
  s=s.substr(1);
 }
 if(s.length()>9){
  return false;
 }
 return isDigits(s);
}
// convert a valid whole number string to int
int toInt(string s){
 int sign=1;
 int start=0;
 if(s[0]=='-'){
  sign=-1;
  start=1;
 }
 int value=0;
 for(int i=start;i<(int)s.length();i++){
  value=value*10+(s[i]-'0');
 }
 return value*sign;
}
// true if the string is a positive decimal number like 12 or 12.5
bool isNumber(string s){
 if(s.length()==0){
  return false;
 }
 int dots=0;
 int digits=0;
 for(int i=0;i<(int)s.length();i++){
  if(s[i]=='.'){
   dots++;
  }
  else if(s[i]>='0'&&s[i]<='9'){
   digits++;
  }
  else{
   return false;
  }
 }
 return dots<=1&&digits>0&&s.length()<12;
}
// convert a valid decimal string to double
double toDouble(string s){
 double value=0;
 double place=0.1;
 bool afterDot=false;
 for(int i=0;i<(int)s.length();i++){
  if(s[i]=='.'){
   afterDot=true;
  }
  else if(!afterDot){
   value=value*10+(s[i]-'0');
  }
  else{
   value=value+(s[i]-'0')*place;
   place=place/10;
  }
 }
 return value;
}
// make all letters capital so IDs are not case sensitive
string toUpper(string s){
 for(int i=0;i<(int)s.length();i++){
  if(s[i]>='a'&&s[i]<='z'){
   s[i]=s[i]-32;
  }
 }
 return s;
}
// add spaces on the right so table columns line up
string padRight(string s,int width){
 while((int)s.length()<width){
  s=s+" ";
 }
 return s;
}
// show a number with exactly one digit after the point
string fmt1(double x){
 string sign="";
 if(x<0){
  sign="-";
  x=-x;
 }
 int scaled=(int)(x*10+0.5);
 return sign+to_string(scaled/10)+"."+to_string(scaled%10);
}
// read one line from the keyboard
string readLine(string prompt){
 cout<<prompt;
 string s;
 if(!getline(cin,s)){
  inputClosed=true;
  return "";
 }
 return trim(s);
}
// read a line and make it capital (used for IDs)
string readId(string prompt){
 return toUpper(readLine(prompt));
}
// keep asking until the user types a whole number inside the range
int readInt(string prompt,int low,int high){
 while(true){
  string s=readLine(prompt);
  if(inputClosed){
   return low;
  }
  if(isInt(s)){
   int v=toInt(s);
   if(v>=low&&v<=high){
    return v;
   }
  }
  cout<<"Invalid input. Enter a whole number from "<<low<<" to "<<high<<"."<<endl;
 }
}
// keep asking until the user types a decimal number inside the range
double readDouble(string prompt,double low,double high){
 while(true){
  string s=readLine(prompt);
  if(inputClosed){
   return low;
  }
  if(isNumber(s)){
   double v=toDouble(s);
   if(v>=low&&v<=high){
    return v;
   }
  }
  cout<<"Invalid input. Enter a number from "<<fmt1(low)<<" to "<<fmt1(high)<<"."<<endl;
 }
}
// ask a yes/no question
bool askYesNo(string prompt){
 while(true){
  string s=toUpper(readLine(prompt+" (y/n): "));
  if(inputClosed){
   return false;
  }
  if(s=="Y"||s=="YES"){
   return true;
  }
  if(s=="N"||s=="NO"){
   return false;
  }
  cout<<"Please type y or n."<<endl;
 }
}
// split a line at a separator character, returns how many parts were found
int splitText(string line,char sep,string parts[],int maxParts){
 int count=0;
 string current="";
 for(int i=0;i<(int)line.length();i++){
  if(line[i]==sep){
   if(count<maxParts){
    parts[count]=trim(current);
   }
   count++;
   current="";
  }
  else{
   current=current+line[i];
  }
 }
 if(count<maxParts){
  parts[count]=trim(current);
 }
 count++;
 return count;
}
// check ID format: prefix followed by only digits (example L01, RK04)
bool validId(string s,string prefix){
 if(s.length()<=prefix.length()){
  return false;
 }
 if(s.substr(0,prefix.length())!=prefix){
  return false;
 }
 return isDigits(s.substr(prefix.length()));
}
// print a title box
void showTitle(string title){
 cout<<endl<<"====================================="<<endl;
 cout<<" "<<title<<endl;
 cout<<"====================================="<<endl;
}
