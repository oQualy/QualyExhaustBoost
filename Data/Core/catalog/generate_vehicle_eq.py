"""Compile model-level design targets from verified game model IDs and measured waves.
Real inspirations are community design comparisons, not confirmed in-game engines.
Unknown/mixed vehicle engines use class + measured calibration without a cylinder claim.
No audio data exported.
"""
import json, math, statistics, collections
from pathlib import Path
root=Path(__file__).resolve().parent
models=json.loads((root/'model_banks.json').read_text())
classes=json.loads((root/'model_classes.json').read_text())
measured=json.loads((root.parent/'audio-calibration.json').read_text())
# family: low delta, low-mid delta, high delta, presence at low/high rpm, peak Hz
families={
 'preserved':(0,0,0,0,0,1350),
 'excluded':(0,0,0,0,0,1350),
 'flat6':(.5,-.8,.4,.7,2.5,1120),
 'flat6_classic':(.8,-.4,.2,.6,2.1,950),
 'inline6':(.4,-.5,.3,.6,2.1,1350),
 'flat4_or6':(.5,-.3,.1,.5,1.6,1150),
 'v8_classic':(1.0,.4,-.5,.5,1.2,760),
 'v8_modern':(.7,.1,.2,.6,1.8,1050),
 'v8_track':(.2,-.8,.6,.6,2.3,1550),
 'v10':(.3,-.7,.6,.6,2.7,1600),
 'v12':(.1,-1.0,.7,.7,2.8,1750),
 'w16':(.7,-.3,.1,.6,1.7,1000),
 'v6':(.4,-.3,.2,.4,1.7,1100),
 'four_sport':(.3,-.6,.3,.5,2.1,1550),
 'four_ordinary':(.3,-.1,-.3,.2,.8,1200),
 'sport_mixed':(.3,-.5,.3,.4,1.6,1450),
 'classic_mixed':(.6,.1,-.4,.3,1.0,900),
 'road_mixed':(.3,-.2,-.2,.2,.9,1100),
 'utility':(.5,.1,-.4,.2,.8,800),
 'truck':(.5,.0,-.6,.2,.5,650),
 'sport_bike':(.35,-.6,.5,.5,2.3,1900),
 'twin_bike':(.65,.1,-.3,.4,1.3,900),
 'single_bike':(.35,-.1,-.3,.3,1.0,1050),
 'scooter':(.2,-.3,-.4,.2,.7,1100),
}
# Explicit inspirations for well-established performance models. For mixed
# designs/unknown trim, choose a character, not an asserted exact engine.
curated={
 'comet7':('flat6','911 Turbo S'), 'cometretro':('flat6_classic','911 Turbo 930'),
 'growler':('flat6','718 Cayman (engine varies)'),
 'elegy':('preserved','Skyline GT-R / RB character already approved'),
 'cypher':('preserved','BMW M2 / existing approved tune'),
 'tempesta':('preserved','Huracan / approved reference'),
 'toros':('preserved','Urus-inspired / shared reference'),
 'zorrusso':('preserved','Zerouno-inspired / shared reference'),
 'cheetah2':('preserved','Testarossa-inspired / existing redline curve'),
 'double':('preserved','CBR-inspired / existing dedicated curve'),
 'sfb1000':('preserved','GSX-R / existing approved tune'),
 'sanchez':('preserved','450cc motocross / existing approved tune'),
 'coquette':('v8_modern','Corvette C7'), 'coquette4':('v8_track','Corvette C8 (trim uncertain)'),
 'coquette2':('v8_classic','Corvette C2'), 'banshee':('v10','Viper'),
 'vitello':('v12','Aventador'), 'thrax':('w16','Divo'),
 'emerus':('v8_track','Senna'), 'infernus2':('v12','Diablo-inspired mixed design'),
 'italirsx':('v8_track','SF90'), 'furia':('sport_mixed','Battista visual inspiration; game ICE audio retained'),
 'carbonizzare':('sport_mixed','Ferrari / GT-R / Aston mixed design'),
 'mambagt':('v8_classic','Shelby Daytona'), 'jugular':('v8_modern','Jaguar XE SV Project 8'),
 'sentinelclassic2':('four_sport','BMW E30 M3'), 'futo':('four_sport','AE86'),
 'sugoi':('four_sport','Civic Type R'), 'blista2':('four_ordinary','CRX'),
 'drafter':('v6','Audi RS5'), 'fr36':('v6','Infiniti G35'),
 'tailgater2':('sport_mixed','Audi RS3 inspiration'), 'vectre':('v8_modern','Lexus RC F'),
 'vstr':('v8_modern','CTS-V'), 'schafter3':('v12','Brabus E V12'),
 'feroci':('inline6','Lexus GS 300'), 'gauntlet5':('v8_classic','Challenger classic'),
 'gauntlet4':('v8_modern','Challenger Demon / mixed'), 'dominatorclassic':('v8_classic','Mustang classic'),
 'dominator':('v8_modern','Mustang'), 'dominator9':('v8_modern','Mustang GT'),
 'dominator7':('v8_modern','Mustang Cobra'), 'vigero3':('v8_modern','Camaro'),
 'caracara4x4':('v6','F-150 Raptor'), 'astron':('v6','Macan (trim varies)'),
 'carbonrs':('twin_bike','Ducati 1199 / EBR'), 'alvinov1':('twin_bike','Panigale V2'),
 'fcr':('twin_bike','BMW R100'), 'esskey':('twin_bike','Ducati Scrambler'),
 'lectro':('sport_bike','Streetfighter / Brutale mixed'), 'enduro':('single_bike','Honda XL/XR'),
 'manchez':('single_bike','KTM 500'), 'nimbe':('scooter','Yamaha BWs'),
 'ragno':('scooter','Vespa'), 'avarus':('twin_bike','Chopper'),
 'cliffhanger':('twin_bike','XR-750'), 'nightblade2':('twin_bike','Night Rod / Dyna'),
 'sovereign107':('twin_bike','Road King'), 'zombieb':('twin_bike','Fat Bob / Iron'),
}
# Conservative character targets for named classic and modern vehicles
# with clear design families, not an exact engine assignment.
for n in 'emperor hermes devanity buccaneer chino phoenix ruiner deviant hustler slamvan stallion manana impaler6 stanier55 sungrazer tulip vamos tulip2 picador yosemite riataclassic ganado reclaimerclassic'.split():
 curated.setdefault(n,('v8_classic','Classic American design family'))
for n in 'buffalo buffalo6 pmp700 animus paragon cavalcade3 granger granger3600lx landstalker2 dorado gresleyxt dubsta reblagts contender bison bison1800 bison900'.split():
 curated.setdefault(n,('v8_modern','Modern large-car design family; trim uncertain'))
excluded=set('rentalbus airbus bus2 coach riot ambulance ambulance2 firetruk2 apc rhino ridgway stockade digger bulldozer crane dump ripley airtug forklift telehandler tractor2 furrowtc2350'.split())
bus_banks={'0b1bf6eb','189b5b1e','978b230d','a4b838e5','a4bb98cf'}
fallback={'Super':'sport_mixed','Sports':'sport_mixed','Sports Classics':'classic_mixed','Muscle':'v8_classic','Coupes & Sedans':'road_mixed','SUVs & Pickups':'utility','Off-Road':'utility','Vans & Buses':'utility','Industrial & Utility':'truck','Emergency & Military':'utility','Motorcycles & Bicycles':'sport_bike'}
def clamp(v,l,h):return max(l,min(h,v))
def dbsum(x,y):return 10*math.log10(10**(x/10)+10**(y/10))
bybank=collections.defaultdict(list)
for w in measured['waves']:
 if w['kind']=='a':
  for b in set(w['owners'])|{w['bank']}:bybank[b].append(w)
rows=[]
for key,m in sorted(models.items()):
 name=m['name'];cat=classes[name];bankwaves={w['key']:w for b in m['banks'] for w in bybank[b]}
 family,ref=curated.get(name,(fallback.get(cat,'road_mixed'),'Class + measured native waves; exact engine unverified'))
 route='road'
 if name in excluded or all(b in bus_banks for b in m['banks']):family='excluded';ref='No new EQ: existing exclusions';route='excluded'
 elif family=='preserved':route='preserved'
 low,mid,high,p0,p1,hz=families[family]
 # Conservative correction derived from the measured prior DSP output.
 # Loudness target uses RMS of actual bank waves, not engine mythology.
 if bankwaves and family not in ('excluded','preserved'):
  vals=[w['after'] for w in bankwaves.values()]
  body=statistics.median(dbsum(v[3],v[4])-v[0] for v in vals)
  air=statistics.median(dbsum(v[7],v[8])-v[0] for v in vals)
  level=statistics.median(v[0] for v in vals)
  low+=clamp((-3.5-body)*.14,-.35,.65)
  high+=clamp((-25-air)*.10,-.65,.3)
  # +/- 0.8 dB target change, not a new native gain.
  trim=clamp((-7.6-level)*.22,-.8,.8)
 else:trim=0
 row={'id':key,'name':name,'category':cat,'family':family,'reference':ref,'route':route,'banks':m['banks'],'measured_accel_waves':len(bankwaves),'params':[round(v,4) for v in (low,mid,high,p0,p1,hz,trim)]}
 rows.append(row)
out={'source':'Local model_banks.json and audio-calibration.json; visual inspiration references: https://www.gtabites.com/vehicles/real-life-cars and https://www.gtabase.com/gta-6/vehicles/ ; target EQ design, not real engine measurements.','models':rows}
(root.parent/'vehicle-eq.json').write_text(json.dumps(out,indent=2,ensure_ascii=False)+'\n')
def fmt(v):return f'{float(v):.4f}f'
lines=['// Generated from verified model IDs and measured native exhaust waves.','#pragma once','#include <algorithm>','#include <iterator>','#include <cstdint>','namespace ModelEQ {','struct Entry {uint64_t id;float low,mid,high,p0,p1,hz,trim;bool active;};','inline constexpr Entry entries[]={']
for r in rows:
 lines.append(' {0x'+r['id']+'ull,'+','.join(map(fmt,r['params']))+','+('true' if r['route']=='road' else 'false')+'}, // '+r['name']+' '+r['family'])
lines+=['};','inline const Entry* find(uint64_t id) noexcept {auto p=std::lower_bound(std::begin(entries),std::end(entries),id,[](const Entry&a,uint64_t b){return a.id<b;});return p!=std::end(entries)&&p->id==id?p:nullptr;}','}']
(root.parent/'dsp/model_eq_table.hpp').write_text('\n'.join(lines)+'\n')
print('models',len(rows),collections.Counter(r['route'] for r in rows),'with measured waves',sum(r['measured_accel_waves']>0 for r in rows),'curated',sum(r['name'] in curated for r in rows))
