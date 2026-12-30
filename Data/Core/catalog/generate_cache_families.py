"""Generate metadata-only family identities from already supplied exact AWC waves.
Runtime still requires its independently collision-checked complete exhaust match.
No waveform or game archive is emitted."""
import hashlib, json, sys, zipfile, re
from pathlib import Path
from collections import defaultdict
from build_granular_catalog import load_verified_waves, all_mono_xma, BUS_BANKS
from scan_catalog import layout
from make_catalog import h,P
here=Path(__file__).resolve().parent
families={int(b,16):f for b,f in re.findall(r'\{0x([\da-f]+)u,Family::(\w+)\}',(here.parent/'dsp/engine_family_table.hpp').read_text())}
verified=load_verified_waves()
known=defaultdict(set);excluded=set()
for archive in sys.argv[2:]:
 with zipfile.ZipFile(archive) as z:
  for name in z.namelist():
   if not name.lower().endswith('.awc'):continue
   b=z.read(name)
   try: streams,_=layout(b,0)
   except Exception:continue
   for sid,o,n,rate in all_mono_xma(b,0,streams):
    hit=verified.get((sid,rate,hashlib.sha256(b[o:o+n]).hexdigest()))
    if hit is None:continue
    ids=hit[1]
    # Exclude known non-exhaust and known bus assets; unknown classes cannot
    # contribute a family. The existing runtime catalog independently rejects
    # overlaps even with waves not present in this extraction.
    family={families.get(bank,'Unknown') for bank,kind in ids}
    bad=any(kind!='a' or bank is None or bank in BUS_BANKS for bank,kind in ids)
    for q in range(o,o+n,P):
     raw=b[q:q+P]
     if len(set(raw))<16:continue
     k=h(raw)
     if bad:excluded.add(k)
     else:known[k].update(family)
rows={}
for key,fs in known.items():
 if key in excluded:continue
 if 'F6' in fs:rows[key]='F6'
 elif len(fs)==1 and 'Unknown' not in fs:rows[key]=next(iter(fs))
out=Path(sys.argv[1])
out.write_text('#pragma once\n#include "engine_family_table.hpp"\n#include <algorithm>\n#include <cstdint>\n#include <iterator>\nnamespace CacheFamilies {\nusing F=EngineFamily::Family;\nstruct Entry { uint64_t key; F family; };\ninline constexpr Entry entries[]={\n'+''.join(f' {{0x{k:016x}ull,F::{v}}},\n' for k,v in sorted(rows.items()))+'};\ninline F find(uint64_t key) noexcept {auto p=std::lower_bound(std::begin(entries),std::end(entries),key,[](auto e,uint64_t k){return e.key<k;});return p!=std::end(entries)&&p->key==key?p->family:F::Unknown;}\n}\n')
print(len(rows),'verified acceleration packet family identities,',sum(v=='F6' for v in rows.values()),'Boxer-preservation keys')
