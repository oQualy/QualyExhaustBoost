#include "dsp/graph_scope.hpp"
#include <cassert>
#include <cstdio>
int main(){
 using namespace GraphScope;
 Table t;
 Binding a{0x100,0x200,1,0x111,100,3,0x4001,false,false};
 Binding b{0x300,0x400,2,0x222,100,3,0x8001,false,false};
 t.observe(0,a);t.observe(1,b);
 assert(t.find(0,a.full,a.entries,a.count,150).entity==1);
 assert(t.find(1,b.full,b.entries,b.count,150).entity==2);
 assert(!t.find(1,a.full,b.entries,b.count,150).entity);
 assert(!t.find(0,a.full,b.entries,a.count,150).entity);
 assert(!t.find(0,a.full,a.entries,a.count,900).entity);
 a.direct=true;a.seen=160;t.observe(0,a);
 assert(!t.find(0,a.full,a.entries,a.count,161).entity);
 assert(t.find(1,b.full,b.entries,b.count,161).entity==2);
 a.direct=false;a.seen=170;t.observe(0,a);
 assert(t.find(0,a.full,a.entries,a.count,171).entity==1);
 a.entity=3;a.seen=180;t.observe(0,a);
 assert(!t.find(0,a.full,a.entries,a.count,181).entity);
 a.token++;a.seen=190;t.observe(0,a);
 assert(t.find(0,a.full,a.entries,a.count,191).entity==3);
 puts("PASS: concurrent vehicle map owners, exact generation and map identity, independent direct/graph route, stale and ambiguous bindings rejected.");
}
