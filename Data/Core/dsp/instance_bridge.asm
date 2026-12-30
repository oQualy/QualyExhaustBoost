; Windows x64 ABI. At the six verified E8 sites RSI is the granular
; vehicle-audio component. Preserve all original seven argument positions
; and pass RSI as argument eight without writing to the game's stack.
; The relay itself is a leaf JMP; this adapter has explicit unwind info.
EXTERN QualyGraphReadCall:PROC
PUBLIC QualyGraphReadBridge
EXTERN QualyLayerCall:PROC
EXTERN QualyDirectVolumeCall:PROC
PUBLIC QualyDirectVolumeBridge
EXTERN QualyResolveCall:PROC
PUBLIC QualyResolveBridge
EXTERN QualyOuterResolveCall:PROC
EXTERN QualyRootResolveCall:PROC
EXTERN QualyCabinPublishCall:PROC
PUBLIC QualyOuterResolveBridge
PUBLIC QualyRootResolveBridge
PUBLIC QualyCabinPublishBridge
EXTERN QualyTurboCall:PROC
EXTERN QualyMixCall:PROC
EXTERN QualyAlternateMixCall:PROC
EXTERN QualyRenderCall:PROC
EXTERN QualyFinalMatrixCall:PROC
PUBLIC QualyFinalMatrixBridge
PUBLIC QualyAlternateMixBridge
PUBLIC QualyRenderBridge
EXTERN QualyCabinCall:PROC
EXTERN QualyCabinCombinedCall:PROC
EXTERN QualyCabinGranularCall:PROC
PUBLIC QualyCabinBridge
PUBLIC QualyCabinCombinedBridge
PUBLIC QualyCabinGranularBridge
PUBLIC QualyLayerBridge
PUBLIC QualyTurboBridge
PUBLIC QualyMixBridge
EXTERN QualyPublishObserverCall:PROC
PUBLIC QualyPublishObserverBridge
EXTERN QualyRenderVolumeCall:PROC
PUBLIC QualyRenderVolumeBridge
EXTERN QualyWaveOutputCall:PROC
PUBLIC QualyWaveOutputBridge
EXTERN QualyPCMCommandCall:PROC
PUBLIC QualyPCMCommandBridge
EXTERN QualyQualityWaveCall:PROC
PUBLIC QualyQualityWaveBridge
.code
; Same verified RC31 wave-update ABI: native parent in RSI.
QualyQualityWaveBridge PROC
    mov rdx, rsi
    jmp QualyQualityWaveCall
QualyQualityWaveBridge ENDP
; Original RCX = voice+200 full handle, RDX = hash, R8 = command.
; Native caller has the exact source sound object in RBX.
QualyPCMCommandBridge PROC
    mov r9, rbx
    jmp QualyPCMCommandCall
QualyPCMCommandBridge ENDP
; 4F2A690 / 4F2A705: RCX is wave, RDX is its group buffer, RSI is real parent.
QualyWaveOutputBridge PROC
    mov r8, rsi
    jmp QualyWaveOutputCall
QualyWaveOutputBridge ENDP
QualyLayerBridge PROC FRAME
    sub rsp, 58h
    .allocstack 58h
    .endprolog
    mov rax, QWORD PTR [rsp+80h]
    mov QWORD PTR [rsp+20h], rax
    mov rax, QWORD PTR [rsp+88h]
    mov QWORD PTR [rsp+28h], rax
    mov rax, QWORD PTR [rsp+90h]
    mov QWORD PTR [rsp+30h], rax
    mov QWORD PTR [rsp+38h], rsi
    call QualyLayerCall
    add rsp, 58h
    ret
QualyLayerBridge ENDP
; Native RCX = exact volume target, XMM1 = dB. R8 = owning vehicle.
QualyDirectVolumeBridge PROC
    mov r8, rsi
    jmp QualyDirectVolumeCall
QualyDirectVolumeBridge ENDP
; Original RCX = sound handle address; RSI = vehicle audio component.
QualyResolveBridge PROC
    mov rdx, rsi
    jmp QualyResolveCall
QualyResolveBridge ENDP
QualyOuterResolveBridge PROC
    mov rdx, rsi
    mov r8, rbx
    jmp QualyOuterResolveCall
QualyOuterResolveBridge ENDP
QualyRootResolveBridge PROC
    mov rdx, rsi
    jmp QualyRootResolveCall
QualyRootResolveBridge ENDP
; Original signature: RCX instance, XMM1 dB; add R8 = turbo component.
QualyTurboBridge PROC
    mov r8, rsi
    movss xmm3, xmm6 ; native pressure written to component+68 after the call
    jmp QualyTurboCall
QualyTurboBridge ENDP
 ; The native parent is in RSI at the verified normalization call.
QualyMixBridge PROC FRAME
    sub rsp, 38h
    .allocstack 38h
    .endprolog
    mov QWORD PTR [rsp+20h], rsi
    call QualyMixCall
    add rsp, 38h
    ret
QualyMixBridge ENDP
; At 50214DD, RDI is the native vehicle emitter for selector 5.
; Other branches may use RDI as scratch; C++ checks selector first.
QualyCabinBridge PROC
    mov r9, rdi
    jmp QualyCabinCall
QualyCabinBridge ENDP
; Verified 83A374: RSI is the vehicle audio component.
QualyCabinCombinedBridge PROC
    mov r9, rsi
    jmp QualyCabinCombinedCall
QualyCabinCombinedBridge ENDP
; Verified 501FFAA: RBX holds original RCX (the native sound object).
QualyCabinGranularBridge PROC
    mov r9, rbx
    jmp QualyCabinGranularCall
QualyCabinGranularBridge ENDP
; Final staging -> published spatial buffer, original RCX/EDX/XMM2/R9.
; RDI holds the native sound object throughout the caller.
QualyCabinPublishBridge PROC FRAME
    sub rsp, 38h
    .allocstack 38h
    .endprolog
    mov QWORD PTR [rsp+20h], rdi
    call QualyCabinPublishCall
    add rsp, 38h
    ret
QualyCabinPublishBridge ENDP
QualyAlternateMixBridge PROC FRAME
    sub rsp, 38h
    .allocstack 38h
    .endprolog
    mov QWORD PTR [rsp+20h], rsi
    mov QWORD PTR [rsp+28h], r14
    call QualyAlternateMixCall
    add rsp, 38h
    ret
QualyAlternateMixBridge ENDP
QualyRenderBridge PROC
    mov r9, r12
    jmp QualyRenderCall
QualyRenderBridge ENDP
; RCX/RDX/R8/R9 are the four original matrix arguments. R12 is the original sound.
QualyFinalMatrixBridge PROC FRAME
    sub rsp, 38h
    .allocstack 38h
    .endprolog
    mov QWORD PTR [rsp+20h], r12
    call QualyFinalMatrixCall
    add rsp, 38h
    ret
QualyFinalMatrixBridge ENDP
; Exact final call: observe real coefficient publication without changing it.
QualyPublishObserverBridge PROC FRAME
    sub rsp, 38h
    .allocstack 38h
    .endprolog
    mov QWORD PTR [rsp+20h], r12
    call QualyPublishObserverCall
    add rsp, 38h
    ret
QualyPublishObserverBridge ENDP
; Native map reader: RSI is the graph source at 4E52FFF.
QualyGraphReadBridge PROC FRAME
    sub rsp, 38h
    .allocstack 38h
    .endprolog
    mov QWORD PTR [rsp+20h], rsi
    call QualyGraphReadCall
    add rsp, 38h
    ret
QualyGraphReadBridge ENDP
; 147EC05: RSI = current native rendering voice; XMM7 = primary dB
; AFTER the conditional subtraction of the ultimate ancestor's volume.
; It is NOT a native call site, so save all volatile GPRs/XMMs. The
; original instruction is replayed in the bridge. Native AND at 147EC17
; overwrites flags before they are consumed. RSP is 16-aligned at the
; patch site; CALL makes entry RSP % 16 == 8.
QualyRenderVolumeBridge PROC FRAME
    sub rsp, 0C8h
    .allocstack 0C8h
    .endprolog
    mov QWORD PTR [rsp+20h], rax
    mov QWORD PTR [rsp+28h], rcx
    mov QWORD PTR [rsp+30h], rdx
    mov QWORD PTR [rsp+38h], r8
    mov QWORD PTR [rsp+40h], r9
    mov QWORD PTR [rsp+48h], r10
    mov QWORD PTR [rsp+50h], r11
    vmovups XMMWORD PTR [rsp+60h], xmm0
    vmovups XMMWORD PTR [rsp+70h], xmm1
    vmovups XMMWORD PTR [rsp+80h], xmm2
    vmovups XMMWORD PTR [rsp+90h], xmm3
    vmovups XMMWORD PTR [rsp+0A0h], xmm4
    vmovups XMMWORD PTR [rsp+0B0h], xmm5
    mov rcx, rsi
    vmovaps xmm1, xmm7
    call QualyRenderVolumeCall
    vmovss xmm7, xmm7, xmm0
    vmovups xmm0, XMMWORD PTR [rsp+60h]
    vmovups xmm1, XMMWORD PTR [rsp+70h]
    vmovups xmm2, XMMWORD PTR [rsp+80h]
    vmovups xmm3, XMMWORD PTR [rsp+90h]
    vmovups xmm4, XMMWORD PTR [rsp+0A0h]
    vmovups xmm5, XMMWORD PTR [rsp+0B0h]
    mov rax, QWORD PTR [rsp+20h]
    mov rcx, QWORD PTR [rsp+28h]
    mov rdx, QWORD PTR [rsp+30h]
    mov r8, QWORD PTR [rsp+38h]
    mov r9, QWORD PTR [rsp+40h]
    mov r10, QWORD PTR [rsp+48h]
    mov r11, QWORD PTR [rsp+50h]
    vmovss xmm8, DWORD PTR [rdx+4]
    add rsp, 0C8h
    ret
QualyRenderVolumeBridge ENDP
END
