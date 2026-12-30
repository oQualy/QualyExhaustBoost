"""Regression for native identity metadata; no original audio required."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parent/'catalog'))
from build_granular_catalog import load_verified_waves,BANKS,ROAD_BANKS,MODEL_BANKS
table=load_verified_waves()
assert len(table)>=1700
banks=set()
for (sid,rate,digest),(owners,identities) in table.items():
    if owners:
        assert owners<=ROAD_BANKS
        assert {(b,'a') for b in owners}==identities
        assert all(BANKS[b][sid]=='a' for b in owners)
        banks.update(owners)
    if any(c not in ('a',) or b not in ROAD_BANKS for b,c in identities):
        assert not owners
expected={k for k,v in MODEL_BANKS.items() if any(int(b,16) in ROAD_BANKS for b in v['banks'])}
covered={k for k,v in MODEL_BANKS.items() if any(int(b,16) in banks for b in v['banks'])}
assert len(expected)==190 and covered==expected
print('PASS: native wave owners are exact road acceleration, conflicting engine/non-road waves blocked, 190/190 model graph coverage.')
