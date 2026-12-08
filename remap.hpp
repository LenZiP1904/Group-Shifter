#pragma once
#include <map>
#include <set>
#include <stdexcept>
namespace group_shifter {
using IDs=std::set<int>; using Mapping=std::map<int,int>;
enum class Mode { Move, Insert, Shift };
inline Mapping plan(Mode mode, const IDs& used, int a, int b, int delta, int limit) {
 if(limit<1 || a<1 || a>limit || (mode!=Mode::Insert && (b<1 || b>limit))) throw std::invalid_argument("Invalid group ID");
 if(mode==Mode::Insert && delta<=0) throw std::invalid_argument("Invalid insertion size");
 if(mode==Mode::Shift && a>b) throw std::invalid_argument("Invalid range");
 if(mode==Mode::Move && !used.count(a)) throw std::invalid_argument("Source group unused");
 Mapping result; IDs destinations;
 for(int id:used) {
  if(id==0) continue;
  if(id<1 || id>limit) throw std::invalid_argument("Invalid existing group");
  long long next=id;
  if(mode==Mode::Move) { if(id==a) next=b; else if(a<b && id>a && id<=b) --next; else if(a>b && id>=b && id<a) ++next; }
  if(mode==Mode::Insert && id>=a) next+=delta;
  if(mode==Mode::Shift && id>=a && id<=b) next+=delta;
  if(next<1 || next>limit) throw std::invalid_argument("Group limit exceeded");
  if(!destinations.insert(static_cast<int>(next)).second) throw std::invalid_argument("Destination collision");
  if(next!=id) result[id]=static_cast<int>(next);
 }
 return result;
}
inline int remap(int original, const Mapping& mapping) { auto it=mapping.find(original); return it==mapping.end()?original:it->second; }
}
