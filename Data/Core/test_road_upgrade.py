import install as q
from pathlib import Path
header=b'QUALY_ROAD_V1\nmodel 0000000000000001 00000001\nmodel 0000000000000002 00000002\n'
old=header+b'0000000000000001 00000001 32000\n0000000000000002 00000001 32000\n0000000000000003 00000002 32000\n'
new=header+b'0000000000000001 00000002 32000\n'
out=q.merge_road_catalog(old,new,['0000000000000002'])
assert b'0000000000000001 00000001 32000' not in out
assert b'0000000000000001 00000002 32000' in out
assert b'0000000000000002 00000001 32000' not in out
assert b'0000000000000003 00000002 32000' in out
print('PASS: corrected owner replaces stale owner; known collisions removed; unaffected old packet retained.')
