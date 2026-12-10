#pragma once
#include <map>
#include <set>
#include <stdexcept>
namespace group_shifter {
using IDs=std::set<int>; using Mapping=std::map<int,int>;
enum class Mode { Move, Insert, Shift };
inline Mapping plan(Mode mode, const IDs& used, int a, int b, int delta, int limit, const char** error = nullptr, IDs* blockers = nullptr) {
 auto fail = [error](const char* message) -> Mapping {
  if (!error) throw std::invalid_argument(message);
  *error = message;
  return {};
 };
 if (error) *error = nullptr;
 if (blockers) blockers->clear();
 if(limit<1 || a<1 || a>limit || (mode!=Mode::Insert && (b<1 || b>limit))) return fail("Invalid group ID");
 if(mode==Mode::Insert && delta<=0) return fail("Invalid insertion size");
 if(mode==Mode::Shift && a>b) return fail("Invalid range");
 if(mode==Mode::Move && !used.count(a)) return fail("Source group unused");
 Mapping result; IDs destinations; IDs collisions;
 for(int id:used) {
  if(id==0) continue;
  if(id<1 || id>limit) return fail("Invalid existing group");
  long long next=id;
  if(mode==Mode::Move) { if(id==a) next=b; else if(a<b && id>a && id<=b) --next; else if(a>b && id>=b && id<a) ++next; }
  if(mode==Mode::Insert && id>=a) next+=delta;
  if(mode==Mode::Shift && id>=a && id<=b) next+=delta;
  if(next<1 || next>limit) return fail("Group limit exceeded");
  if(!destinations.insert(static_cast<int>(next)).second) {
   if (!blockers) return fail("Destination collision");
   collisions.insert(static_cast<int>(next));
  }
  if(next!=id) result[id]=static_cast<int>(next);
 }
 if (!collisions.empty()) {
  blockers->swap(collisions);
  return fail("Destination collision");
 }
 return result;
}
inline int remap(int original, const Mapping& mapping) { auto it=mapping.find(original); return it==mapping.end()?original:it->second; }
}


