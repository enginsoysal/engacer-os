	.def	@feat.00;
	.scl	3;
	.type	0;
	.endef
	.globl	@feat.00
@feat.00 = 0
	.file	"test.cpp"
	.def	exercise;
	.scl	2;
	.type	32;
	.endef
	.text
	.globl	exercise                        # -- Begin function exercise
	.p2align	4
exercise:                               # @exercise
.Lfunc_begin0:
.seh_proc exercise
	.seh_handler __CxxFrameHandler3, @unwind, @except
# %bb.0:                                # %entry
	pushq	%rbp
	.seh_pushreg %rbp
	subq	$64, %rsp
	.seh_stackalloc 64
	leaq	64(%rsp), %rbp
	.seh_setframe %rbp, 64
	.seh_endprologue
	movq	$-2, -16(%rbp)
.Ltmp0:
	callq	"?produce@@YAXH@Z"
.Ltmp1:
# %bb.1:                                # %invoke.cont
	movl	$3, %ecx
	callq	mark
	movl	$6, %ecx
	callq	mark
	movl	$17, -20(%rbp)                  # 4-byte Folded Spill
.LBB0_2:                                # Block address taken
                                        # %return
$ehgcr_0_2:
	movl	-20(%rbp), %eax                 # 4-byte Reload
	.seh_startepilogue
	addq	$64, %rsp
	popq	%rbp
	.seh_endepilogue
	retq
	.seh_handlerdata
	.long	$cppxdata$exercise@IMGREL
	.text
	.seh_endproc
	.def	"?dtor$3@?0?exercise@4HA";
	.scl	3;
	.type	32;
	.endef
	.p2align	4
"?dtor$3@?0?exercise@4HA":
.seh_proc "?dtor$3@?0?exercise@4HA"
.LBB0_3:                                # %ehcleanup
	movq	%rdx, 16(%rsp)
	pushq	%rbp
	.seh_pushreg %rbp
	subq	$32, %rsp
	.seh_stackalloc 32
	leaq	64(%rdx), %rbp
	.seh_endprologue
	movl	$3, %ecx
	callq	mark
	nop
	.seh_startepilogue
	addq	$32, %rsp
	popq	%rbp
	.seh_endepilogue
	retq                                    # CLEANUPRET
	.seh_handlerdata
	.text
	.seh_endproc
	.def	"?catch$4@?0?exercise@4HA";
	.scl	3;
	.type	32;
	.endef
	.p2align	4
"?catch$4@?0?exercise@4HA":
.seh_proc "?catch$4@?0?exercise@4HA"
	.seh_handler __CxxFrameHandler3, @unwind, @except
.LBB0_4:                                # %catch2
	movq	%rdx, 16(%rsp)
	pushq	%rbp
	.seh_pushreg %rbp
	subq	$32, %rsp
	.seh_stackalloc 32
	leaq	64(%rdx), %rbp
	.seh_endprologue
	movl	$4, %ecx
	callq	mark
	movl	-4(%rbp), %eax
	movl	%eax, -20(%rbp)                 # 4-byte Spill
	leaq	.LBB0_2(%rip), %rax
	.seh_startepilogue
	addq	$32, %rsp
	popq	%rbp
	.seh_endepilogue
	retq                                    # CATCHRET
	.seh_handlerdata
	.long	$cppxdata$exercise@IMGREL
	.text
	.seh_endproc
	.def	"?catch$5@?0?exercise@4HA";
	.scl	3;
	.type	32;
	.endef
	.p2align	4
"?catch$5@?0?exercise@4HA":
.seh_proc "?catch$5@?0?exercise@4HA"
	.seh_handler __CxxFrameHandler3, @unwind, @except
.LBB0_5:                                # %catch
	movq	%rdx, 16(%rsp)
	pushq	%rbp
	.seh_pushreg %rbp
	subq	$32, %rsp
	.seh_stackalloc 32
	leaq	64(%rdx), %rbp
	.seh_endprologue
	movl	$5, %ecx
	callq	mark
	movl	$71, -20(%rbp)                  # 4-byte Folded Spill
	leaq	.LBB0_2(%rip), %rax
	.seh_startepilogue
	addq	$32, %rsp
	popq	%rbp
	.seh_endepilogue
	retq                                    # CATCHRET
.Lfunc_end0:
	.seh_handlerdata
	.long	$cppxdata$exercise@IMGREL
	.text
	.seh_endproc
	.section	.xdata,"dr"
	.p2align	2, 0x0
$cppxdata$exercise:
	.long	429065506                       # MagicNumber
	.long	3                               # MaxState
	.long	$stateUnwindMap$exercise@IMGREL # UnwindMap
	.long	1                               # NumTryBlocks
	.long	$tryMap$exercise@IMGREL         # TryBlockMap
	.long	5                               # IPMapEntries
	.long	$ip2state$exercise@IMGREL       # IPToStateXData
	.long	48                              # UnwindHelp
	.long	0                               # ESTypeList
	.long	1                               # EHFlags
$stateUnwindMap$exercise:
	.long	-1                              # ToState
	.long	0                               # Action
	.long	0                               # ToState
	.long	"?dtor$3@?0?exercise@4HA"@IMGREL # Action
	.long	-1                              # ToState
	.long	0                               # Action
$tryMap$exercise:
	.long	0                               # TryLow
	.long	1                               # TryHigh
	.long	2                               # CatchHigh
	.long	2                               # NumCatches
	.long	$handlerMap$0$exercise@IMGREL   # HandlerArray
$handlerMap$0$exercise:
	.long	0                               # Adjectives
	.long	"??_R0H@8"@IMGREL               # Type
	.long	60                              # CatchObjOffset
	.long	"?catch$4@?0?exercise@4HA"@IMGREL # Handler
	.long	56                              # ParentFrameOffset
	.long	64                              # Adjectives
	.long	0                               # Type
	.long	0                               # CatchObjOffset
	.long	"?catch$5@?0?exercise@4HA"@IMGREL # Handler
	.long	56                              # ParentFrameOffset
$ip2state$exercise:
	.long	.Lfunc_begin0@IMGREL            # IP
	.long	-1                              # ToState
	.long	.Ltmp0@IMGREL+1                 # IP
	.long	1                               # ToState
	.long	.Ltmp1@IMGREL+1                 # IP
	.long	-1                              # ToState
	.long	"?catch$4@?0?exercise@4HA"@IMGREL # IP
	.long	2                               # ToState
	.long	"?catch$5@?0?exercise@4HA"@IMGREL # IP
	.long	2                               # ToState
	.text
                                        # -- End function
	.def	"?produce@@YAXH@Z";
	.scl	3;
	.type	32;
	.endef
	.p2align	4                               # -- Begin function ?produce@@YAXH@Z
"?produce@@YAXH@Z":                     # @"?produce@@YAXH@Z"
.Lfunc_begin1:
.seh_proc "?produce@@YAXH@Z"
	.seh_handler __CxxFrameHandler3, @unwind, @except
# %bb.0:                                # %entry
	pushq	%rbp
	.seh_pushreg %rbp
	pushq	%rsi
	.seh_pushreg %rsi
	subq	$56, %rsp
	.seh_stackalloc 56
	leaq	48(%rsp), %rbp
	.seh_setframe %rbp, 48
	.seh_endprologue
	movq	$-2, (%rbp)
	movl	%ecx, %esi
	movl	$1, %ecx
	callq	mark
	cmpl	$2, %esi
	je	.LBB1_6
# %bb.1:                                # %entry
	cmpl	$1, %esi
	je	.LBB1_2
# %bb.4:                                # %if.end4
	movl	$2, %ecx
	.seh_startepilogue
	addq	$56, %rsp
	popq	%rsi
	popq	%rbp
	.seh_endepilogue
	jmp	mark                            # TAILCALL
.LBB1_6:                                # %if.then2
	movabsq	$4612811918334230528, %rax      # imm = 0x4004000000000000
	movq	%rax, -16(%rbp)
.Ltmp2:
	leaq	_TI1N(%rip), %rdx
	leaq	-16(%rbp), %rcx
	callq	_CxxThrowException
.Ltmp3:
	jmp	.LBB1_7
.LBB1_2:                                # %if.then
.Ltmp4:
	callq	payload
.Ltmp5:
# %bb.3:                                # %invoke.cont
	movl	%eax, -4(%rbp)
.Ltmp6:
	leaq	_TI1H(%rip), %rdx
	leaq	-4(%rbp), %rcx
	callq	_CxxThrowException
.Ltmp7:
.LBB1_7:                                # %unreachable
	int3
	.seh_handlerdata
	.long	"$cppxdata$?produce@@YAXH@Z"@IMGREL
	.text
	.seh_endproc
	.def	"?dtor$5@?0??produce@@YAXH@Z@4HA";
	.scl	3;
	.type	32;
	.endef
	.p2align	4
"?dtor$5@?0??produce@@YAXH@Z@4HA":
.seh_proc "?dtor$5@?0??produce@@YAXH@Z@4HA"
.LBB1_5:                                # %ehcleanup
	movq	%rdx, 16(%rsp)
	pushq	%rbp
	.seh_pushreg %rbp
	pushq	%rsi
	.seh_pushreg %rsi
	subq	$40, %rsp
	.seh_stackalloc 40
	leaq	48(%rdx), %rbp
	.seh_endprologue
	movl	$2, %ecx
	callq	mark
	nop
	.seh_startepilogue
	addq	$40, %rsp
	popq	%rsi
	popq	%rbp
	.seh_endepilogue
	retq                                    # CLEANUPRET
.Lfunc_end1:
	.seh_handlerdata
	.text
	.seh_endproc
	.section	.xdata,"dr"
	.p2align	2, 0x0
"$cppxdata$?produce@@YAXH@Z":
	.long	429065506                       # MagicNumber
	.long	1                               # MaxState
	.long	"$stateUnwindMap$?produce@@YAXH@Z"@IMGREL # UnwindMap
	.long	0                               # NumTryBlocks
	.long	0                               # TryBlockMap
	.long	3                               # IPMapEntries
	.long	"$ip2state$?produce@@YAXH@Z"@IMGREL # IPToStateXData
	.long	48                              # UnwindHelp
	.long	0                               # ESTypeList
	.long	1                               # EHFlags
"$stateUnwindMap$?produce@@YAXH@Z":
	.long	-1                              # ToState
	.long	"?dtor$5@?0??produce@@YAXH@Z@4HA"@IMGREL # Action
"$ip2state$?produce@@YAXH@Z":
	.long	.Lfunc_begin1@IMGREL            # IP
	.long	-1                              # ToState
	.long	.Ltmp2@IMGREL+1                 # IP
	.long	0                               # ToState
	.long	.Ltmp7@IMGREL+1                 # IP
	.long	-1                              # ToState
	.text
                                        # -- End function
	.section	.data,"dw",discard,"??_R0H@8"
	.globl	"??_R0H@8"                      # @"??_R0H@8"
	.p2align	4, 0x0
"??_R0H@8":
	.quad	"??_7type_info@@6B@"
	.quad	0
	.asciz	".H"
	.zero	5

	.section	.xdata,"dr",discard,"_CT??_R0H@84"
	.globl	"_CT??_R0H@84"                  # @"_CT??_R0H@84"
	.p2align	4, 0x0
"_CT??_R0H@84":
	.long	1                               # 0x1
	.long	"??_R0H@8"@IMGREL
	.long	0                               # 0x0
	.long	4294967295                      # 0xffffffff
	.long	0                               # 0x0
	.long	4                               # 0x4
	.long	0                               # 0x0

	.section	.xdata,"dr",discard,_CTA1H
	.globl	_CTA1H                          # @_CTA1H
	.p2align	3, 0x0
_CTA1H:
	.long	1                               # 0x1
	.long	"_CT??_R0H@84"@IMGREL

	.section	.xdata,"dr",discard,_TI1H
	.globl	_TI1H                           # @_TI1H
	.p2align	3, 0x0
_TI1H:
	.long	0                               # 0x0
	.long	0                               # 0x0
	.long	0                               # 0x0
	.long	_CTA1H@IMGREL

	.section	.data,"dw",discard,"??_R0N@8"
	.globl	"??_R0N@8"                      # @"??_R0N@8"
	.p2align	4, 0x0
"??_R0N@8":
	.quad	"??_7type_info@@6B@"
	.quad	0
	.asciz	".N"
	.zero	5

	.section	.xdata,"dr",discard,"_CT??_R0N@88"
	.globl	"_CT??_R0N@88"                  # @"_CT??_R0N@88"
	.p2align	4, 0x0
"_CT??_R0N@88":
	.long	1                               # 0x1
	.long	"??_R0N@8"@IMGREL
	.long	0                               # 0x0
	.long	4294967295                      # 0xffffffff
	.long	0                               # 0x0
	.long	8                               # 0x8
	.long	0                               # 0x0

	.section	.xdata,"dr",discard,_CTA1N
	.globl	_CTA1N                          # @_CTA1N
	.p2align	3, 0x0
_CTA1N:
	.long	1                               # 0x1
	.long	"_CT??_R0N@88"@IMGREL

	.section	.xdata,"dr",discard,_TI1N
	.globl	_TI1N                           # @_TI1N
	.p2align	3, 0x0
_TI1N:
	.long	0                               # 0x0
	.long	0                               # 0x0
	.long	0                               # 0x0
	.long	_CTA1N@IMGREL

	.section	.debug$S,"dr"
	.p2align	2, 0x0
	.long	4                               # Debug section magic
	.long	241
	.long	.Ltmp9-.Ltmp8                   # Subsection size
.Ltmp8:
	.short	.Ltmp11-.Ltmp10                 # Record length
.Ltmp10:
	.short	4353                            # Record kind: S_OBJNAME
	.long	0                               # Signature
	.byte	0                               # Object name
	.p2align	2, 0x0
.Ltmp11:
	.short	.Ltmp13-.Ltmp12                 # Record length
.Ltmp12:
	.short	4412                            # Record kind: S_COMPILE3
	.long	1                               # Flags and language
	.short	208                             # CPUType
	.short	21                              # Frontend version
	.short	1
	.short	6
	.short	0
	.short	21016                           # Backend version
	.short	0
	.short	0
	.short	0
	.asciz	"clang version 21.1.6"          # Null-terminated compiler version string
	.p2align	2, 0x0
.Ltmp13:
.Ltmp9:
	.p2align	2, 0x0
	.addrsig
	.addrsig_sym __CxxFrameHandler3
	.addrsig_sym "??_7type_info@@6B@"
	.addrsig_sym "??_R0H@8"
	.addrsig_sym __ImageBase
	.addrsig_sym "??_R0N@8"
	.globl	_fltused
