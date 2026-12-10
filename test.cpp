#include "remap.hpp"
#include <cassert>
using namespace group_shifter;
int main(){
 IDs ids; for(int i=1;i<=50;++i) ids.insert(i);
 auto m=plan(Mode::Move,ids,40,20,0,9999); assert(m.size()==21 && remap(40,m)==20 && remap(20,m)==21 && remap(39,m)==40 && remap(41,m)==41);
 m=plan(Mode::Move,ids,2,5,0,9999); assert(remap(2,m)==5 && remap(5,m)==4);
 m=plan(Mode::Insert,ids,3,0,2,9999); assert(remap(3,m)==5 && remap(50,m)==52 && remap(0,m)==0);
 m=plan(Mode::Shift,{10,11,12},10,12,20,9999); assert(remap(10,m)==30);
 m=plan(Mode::Shift,{10,11,12},10,12,1,9999); assert(remap(12,m)==13);
 try { plan(Mode::Shift,{10,11,30},10,11,20,9999); assert(false); } catch(const std::invalid_argument&) {}
 try { plan(Mode::Insert,{9999},1,0,1,9999); assert(false); } catch(const std::invalid_argument&) {}
 const char* error = nullptr;
 IDs blockers;
 m = plan(Mode::Shift, {10,11,12,13,14,15,16,17}, 10, 15, 2, 9999, &error, &blockers);
 assert(error && m.empty() && (blockers == IDs{16,17}));
 m = plan(Mode::Shift, {8,9,10,11,12}, 10, 12, -2, 9999, &error, &blockers);
 assert(error && m.empty() && (blockers == IDs{8,9}));
 m = plan(Mode::Shift, {10,11,12}, 10, 12, 1, 9999, &error, &blockers);
 assert(!error && blockers.empty() && remap(12,m)==13);
}

