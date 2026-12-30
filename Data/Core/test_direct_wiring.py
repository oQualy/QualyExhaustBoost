"""Check source wiring, not Windows ABI or game behavior."""
from pathlib import Path
root=Path(__file__).resolve().parent
s=(root/'dsp/instance_hooks.hpp').read_text()
getter=s[s.index('extern "C" float QualyExhaustFallback('):s.index('extern "C" void QualyTurboBridge();',s.index('extern "C" float QualyExhaustFallback('))]
setter=s[s.index('extern "C" void QualyDirectVolumeCall('):s.index('inline void install_direct_trace(',s.index('extern "C" void QualyDirectVolumeCall('))]
install=s[s.index('inline bool install_layers('):s.index('// These calls are on the native renderer thread',s.index('inline bool install_layers('))]
assert 'grain_routed(' not in getter and 'matrixRoute' not in getter
assert 'directTickets.offer(target,now,epoch,DirectWrite::delta(original,result.gain))' in getter
assert 'return reroute?original:result.gain;' in getter
assert 'install_direct_trace(base);' in install
assert 'install_final_matrix(base);' not in install and 'install_grain_dispatch(base);' not in install
assert 'actual.address==reinterpret_cast<uintptr_t>(target)' in setter
assert 'directTickets.consume(actual,now,epoch)' in setter
assert 'next=DirectWrite::apply(db,extra,authorized,enabled)' in setter
assert setter.count('directVolume(target,next);')==1
assert setter.index('directVolume(target,next);')<setter.index('directApplied++')
assert 'voiceAllowed(entity)' in setter and 'boostEnabled.load' in setter
assert 'directEpoch.fetch_add' in (root/'dsp/plugin.cpp').read_text()
print('PASS: exclusive direct setter wiring, exact target and authorization, scalar fallback, no matrix/grain takeover')

assert 'install_emitters(base);' in install
emitter=s[s.index('inline void component_update('):s.index('// Exact renderer voice or its dedicated exhaust ancestor.')]
assert 'emitter_slot(component,0x508)' in emitter and 'emitter_slot(component,0x518)' in emitter
assert 'emitter_distinct(v,other,6)' in emitter
assert 'emitterTable.get(reinterpret_cast<uintptr_t>(voice)' in emitter
assert 'emitter_live(r,voice)' in emitter and 'voiceAllowed(r.entity)' in emitter
assert 'const float extra=emitter_gain(r.entity,now);' in emitter
assert 'lanes[0]=next.main;' in emitter and 'lanes[1]=' not in emitter
assert 'if(primary_component_route(component)){primaryRouted++;return original;}' in getter
assert 'if(primary_component_route(component))' in setter and 'next=db;' in setter
assert 'commit_hooks(emitterHooks,2)' in emitter
print('PASS: independent root observation and generation-validated accumulation; main lane active, secondary direct setter native when main route is owned.')

# RC30: if the renderer hook is active, the exact combined exhaust layer
# uses independent ownership rather than the logical direct-handle gate.
layer=s[s.index('extern "C" void QualyLayerCall('):s.index('// Invert the actual native command-dispatch pool')]
assert 'direct_state(component)==VoiceRebind::Direct::inactive&&!primary_component_route(component)' in layer
assert 'pcm_source(component,voice,entity,token)' in layer
assert 'live_layer(component,voice)==token' in layer
assert 'IndependentGranular::apply' not in layer and 'VoiceRebind::apply(original,ratio)' in layer
assert layer.count('NativeInstance::layer(voice,layer,slot,next,a,b,flags);')==1
overlap=s[s.index('inline bool independent_combined_layer(void* component,void* child) noexcept {'):s.index('inline bool primary_component_route(void* component) noexcept {')]
assert 'emitter_ancestor(root.voice,child)' in overlap and 'emitter_ancestor(child,root.voice)' in overlap
assert 'slots_distinct' not in overlap and 'wave_output_scope' in overlap
assert 'wave_output_add(before,output,emitter_gain(src.entity,now))' in overlap
observe=s[s.index('extern "C" void QualyPublishObserverCall('):s.index('inline bool install_final_matrix(uintptr_t base){')]
assert 'finalMatrixNative(manager,spatial,output,aux);' in observe and 'FinalMatrix::apply' not in observe
assert 'if(install_render_volume(base))install_publish_observer(base)' in s
print('PASS: per-wave native output and RC29 fallback only; full live child identity, overlap control, final matrix observation only.')
