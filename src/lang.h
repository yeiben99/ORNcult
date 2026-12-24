#pragma once
#include <string_view>
#include <unordered_map>
#include <array>
namespace lang {
using S=std::string_view;
constexpr int count=10;
struct Face {int width;uint16_t bits[12];};
struct Catalog {
 S code,title;
 std::unordered_map<S,S> strings;
 std::unordered_map<U,Face> font;
};
Catalog catalogs[count];
int index=0;
bool changed=false;
void load(){
 static constexpr B data[]={
 #embed "../i18n/local.bin"
 };
 if(!catalogs[0].code.empty())return;
 auto p=data;
 auto number=[&](){U n;memcpy(&n,p,4);p+=4;return n;};
 auto str=[&](){S s((const char*)p);p+=s.size()+1;return s;};
 for(auto& c:catalogs){
  c.code=str();c.title=str();
  for(U i=number();i;i--){auto key=str();c.strings.emplace(key,str());}
  for(U i=number();i;i--){auto& f=c.font[number()];f.width=*p++;memcpy(f.bits,p,24);p+=24;}
 }
}
bool asian(){return index==1||(index>=6&&index<=8);}
void select(S code){load();index=0;for(int i=0;i<count;i++)if(catalogs[i].code==code)index=i;}
void cycle(int dir){changed=true;index=(index+count+dir)%count;}
S get(S s){
 if(!index)return s;
 auto& d=catalogs[index].strings;
 auto i=d.find(s);
 return i==d.end()?s:i->second;
}
std::string tr(S key){return std::string(get(key));}
std::string dynamic(S s){
 if(!index)return std::string(s);
 S v=get(s);
 if(v!=s)return std::string(v);
 if(s.ends_with("?"))return dynamic(s.substr(0,s.size()-1))+"?";
 if(s.ends_with("% OF RANK 0"))return std::string(s.substr(0,s.find('%')))+tr("% OF RANK 0");
 if(s.starts_with("BASE ") && s.ends_with(" DESTROYED") && s.size()==16)
    return tr("BASE DESTROYED")+" "+s[5];
 for(S label:{"SATELLITES","SPARES","WEAPONS"})
    if(s.starts_with(label)&&s.substr(label.size()).starts_with(" -"))
        return tr(label)+std::string(s.substr(label.size()));
 for(S key:{"RESTART STAGE ","JUMP TO STAGE ","STAGE ","PICKED UP ","LOCKED ","RANK ","TOTAL ","SECTOR ","EVERY ","SERPENTS DEFEATED  /  ","FACTOR ","OR "}){
  if(!s.starts_with(key))continue;
  auto rest=s.substr(key.size());
  while(key.back()==' ')key.remove_suffix(1);
  if(key.ends_with("/"))key.remove_suffix(3);
  return tr(key)+" "+dynamic(rest);
 }
 if(s.size()>2 && s.front()>='0' && s.front()<='9'){
  auto i=s.find(' ');
  if(i!=S::npos){
   auto tail=s.substr(i+1);
   while(tail.starts_with(' '))tail.remove_prefix(1);
   return std::string(s.substr(0,i))+" "+dynamic(tail);
  }
 }
 return std::string(s);
}
U next(S& s){
 U c=B(s.front());s.remove_prefix(1);
 if(c<128)return c;
 int n=c<224?1:c<240?2:3;
 c&=127>>(n+1);
 while(n--&&!s.empty()){c=c*64+(B(s.front())&63);s.remove_prefix(1);}
 return c;
}
const Face& face(U c){
 auto& f=catalogs[index].font;auto it=f.find(c);return it==f.end()?f.at('?'):it->second;
}
int units(S s){int n=0;while(!s.empty())n+=face(next(s)).width;return n;}
std::vector<S> wrap(S text,int maxUnits){
 std::vector<S> out;
 while(!text.empty()){
  auto tail=text;size_t cut=0,space=0;int x=0;
  while(!tail.empty()){
   U c=next(tail);
   if(c=='\n')break;
   x+=face(c).width;
   if(x>maxUnits){if(space&&cut-space<24)cut=space;break;}
   cut=text.size()-tail.size();
   if(c==' '||c>=0x3000)space=cut;
  }
  if(!cut&&text.front()!='\n'){auto rest=text;next(rest);cut=text.size()-rest.size();}
  S line=text.substr(0,cut);
  while(!line.empty()&&line.back()==' ')line.remove_suffix(1);
  out.push_back(line);
  text.remove_prefix(cut);
  if(!text.empty()&&text.front()=='\n')text.remove_prefix(1);
  while(!text.empty()&&text.front()==' ')text.remove_prefix(1);
 }
 return out;
}

// Rasterize only from immutable glyphs. The same renderer serves the CRT,
// pause layer, cabinet and the two native text paths.
template<class Dot>void paint(S s,int x,int y,int w,int h,Dot put,bool center=false,int advance=0,bool prose=false){
 int total=units(s);if(!total||w<=0||h<=0)return;
 if(!advance&&!prose&&!asian())advance=(h*7+3)/6;
 int width=std::min(w,(total*(advance?advance:h)+5)/12);
 if(center)x+=(w-width)/2;
 int cursor=0;
 while(!s.empty()){
  U cp=next(s);auto& g=face(cp);int x0=cursor*width/total;
  cursor+=g.width;int span=cursor*width/total-x0;

  for(int j=0;j<h;j++){
   auto bits=g.bits[(2*j+1)*6/h];
   if(!bits)continue;
   for(int i=0;i<span;i++){
    int u=(2*i+1)*g.width/(2*span);
    // When fitting a longer label, keep one-pixel vertical strokes.
    int first=span<g.width?i*g.width/span:u;
    int last=span<g.width?(i+1)*g.width/span:u+1;
    if(bits&((0xffffu>>first)^(0xffffu>>last)))put(x+x0+i,y+j);
   }
  }
 }
}
template<class Dot>void label(S key,int x,int y,int scale,int step,Dot put,int maxWidth=0){
 auto s=dynamic(key);
 int h=(asian()?10:12)*scale;
 int w=maxWidth?maxWidth:std::max(2,int(key.size()))*step;
 paint(s,x,y-(h-scale*8)/2,w,h,put,false,step*2);
}
}

