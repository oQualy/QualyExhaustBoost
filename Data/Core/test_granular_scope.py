import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parent/'catalog'))
from build_granular_catalog import add_granular_scope
elegy=0xd17325ba;coquette=0x85298ef1
r={1:({elegy},32000)}
g={i:'a' for i in range(1,8)};g[7]='i'
p={elegy:{'a':{1,2,4,5,6,7}},coquette:{'a':{3,4}},0:{'a':{5}}}
added=add_granular_scope(r,g,p,{6})
assert added=={2:({elegy},32000),3:({coquette},32000),4:({elegy,coquette},32000)}
assert r[1]==({elegy},32000) and 5 not in r and 6 not in r and 7 not in r
print('PASS: distinct Elegy/Coquette granules, shared valid owners, preserves explicit exclusions and idle, original road entries.')
