	.def	@feat.00;
	.scl	3;
	.type	0;
	.endef
	.globl	@feat.00
@feat.00 = 1
	.file	"test.cpp"
	.def	_exercise;
	.scl	2;
	.type	32;
	.endef
	.text
	.globl	_exercise                       # -- Begin function exercise
	.p2align	4
_exercise:                              # @exercise
Lfunc_begin0:
# %bb.0:                                # %entry
	pushl	%ebp
	movl	%esp, %ebp
	pushl	%ebx
	pushl	%edi
	pushl	%esi
	subl	$24, %esp
	movl	8(%ebp), %ecx
	movl	%esp, -28(%ebp)
	movl	$-1, -16(%ebp)
	leal	-24(%ebp), %eax
	movl	$___ehhandler$exercise, -20(%ebp)
	movl	%fs:0, %edx
	movl	%edx, -24(%ebp)
	movl	%eax, %fs:0
	movl	$1, -16(%ebp)
	calll	"?produce@@YAXH@Z"
# %bb.1:                                # %invoke.cont
	pushl	$3
	calll	_mark
	addl	$4, %esp
	pushl	$6
	calll	_mark
	addl	$4, %esp
	movl	$17, %eax
LBB0_2:                                 # %return
$ehgcr_0_2:
	movl	-24(%ebp), %ecx
	movl	%ecx, %fs:0
	addl	$24, %esp
	popl	%esi
	popl	%edi
	popl	%ebx
	popl	%ebp
	retl
LBB0_7:                                 # Block address taken
                                        # %catch
	addl	$12, %ebp
	movl	$71, %eax
	jmp	LBB0_2
LBB0_5:                                 # Block address taken
                                        # %catch2
	addl	$12, %ebp
	movl	-32(%ebp), %eax                 # 4-byte Reload
	jmp	LBB0_2
	.def	"?dtor$3@?0?exercise@4HA";
	.scl	3;
	.type	32;
	.endef
	.p2align	4
"?dtor$3@?0?exercise@4HA":
LBB0_3:                                 # %ehcleanup
	pushl	%ebp
	pushl	%eax
	addl	$12, %ebp
	pushl	$3
	calll	_mark
	addl	$8, %esp
	popl	%ebp
	retl                                    # CLEANUPRET
	.def	"?catch$4@?0?exercise@4HA";
	.scl	3;
	.type	32;
	.endef
	.p2align	4
"?catch$4@?0?exercise@4HA":
LBB0_4:                                 # %catch2
	pushl	%ebp
	pushl	%eax
	addl	$12, %ebp
	movl	%esp, -28(%ebp)
	pushl	$4
	calll	_mark
	addl	$4, %esp
	movl	-36(%ebp), %eax
	movl	%eax, -32(%ebp)                 # 4-byte Spill
	movl	$LBB0_5, %eax
	addl	$4, %esp
	popl	%ebp
	retl                                    # CATCHRET
	.def	"?catch$6@?0?exercise@4HA";
	.scl	3;
	.type	32;
	.endef
	.p2align	4
"?catch$6@?0?exercise@4HA":
LBB0_6:                                 # %catch
	pushl	%ebp
	pushl	%eax
	addl	$12, %ebp
	movl	%esp, -28(%ebp)
	pushl	$5
	calll	_mark
	addl	$4, %esp
	movl	$LBB0_7, %eax
	addl	$4, %esp
	popl	%ebp
	retl                                    # CATCHRET
Lfunc_end0:
	.section	.xdata,"dr"
	.p2align	2, 0x0
L__ehtable$exercise:
	.long	429065506                       # MagicNumber
	.long	3                               # MaxState
	.long	$stateUnwindMap$exercise        # UnwindMap
	.long	1                               # NumTryBlocks
	.long	$tryMap$exercise                # TryBlockMap
	.long	0                               # IPMapEntries
	.long	0                               # IPToStateXData
	.long	0                               # ESTypeList
	.long	1                               # EHFlags
$stateUnwindMap$exercise:
	.long	-1                              # ToState
	.long	0                               # Action
	.long	0                               # ToState
	.long	"?dtor$3@?0?exercise@4HA"       # Action
	.long	-1                              # ToState
	.long	0                               # Action
$tryMap$exercise:
	.long	0                               # TryLow
	.long	1                               # TryHigh
	.long	2                               # CatchHigh
	.long	2                               # NumCatches
	.long	$handlerMap$0$exercise          # HandlerArray
$handlerMap$0$exercise:
	.long	0                               # Adjectives
	.long	"??_R0H@8"                      # Type
	.long	-24                             # CatchObjOffset
	.long	"?catch$4@?0?exercise@4HA"      # Handler
	.long	64                              # Adjectives
	.long	0                               # Type
	.long	0                               # CatchObjOffset
	.long	"?catch$6@?0?exercise@4HA"      # Handler
	.text
                                        # -- End function
	.def	"?produce@@YAXH@Z";
	.scl	3;
	.type	32;
	.endef
	.p2align	4                               # -- Begin function ?produce@@YAXH@Z
"?produce@@YAXH@Z":                     # @"?produce@@YAXH@Z"
Lfunc_begin1:
# %bb.0:                                # %entry
	pushl	%ebp
	movl	%esp, %ebp
	pushl	%ebx
	pushl	%edi
	pushl	%esi
	andl	$-8, %esp
	subl	$40, %esp
	movl	%esp, %esi
	movl	%ebp, 16(%esi)
	movl	%ecx, %edi
	movl	%esp, 20(%esi)
	movl	$-1, 32(%esi)
	leal	24(%esi), %eax
	movl	$"___ehhandler$?produce@@YAXH@Z", 28(%esi)
	movl	%fs:0, %ecx
	movl	%ecx, 24(%esi)
	movl	%eax, %fs:0
	pushl	$1
	calll	_mark
	addl	$4, %esp
	cmpl	$2, %edi
	je	LBB1_6
# %bb.1:                                # %entry
	cmpl	$1, %edi
	je	LBB1_2
# %bb.4:                                # %if.end4
	pushl	$2
	calll	_mark
	addl	$4, %esp
	movl	24(%esi), %eax
	movl	%eax, %fs:0
	leal	-12(%ebp), %esp
	popl	%esi
	popl	%edi
	popl	%ebx
	popl	%ebp
	retl
LBB1_6:                                 # %if.then2
	movl	$1074003968, 12(%esi)           # imm = 0x40040000
	movl	$0, 8(%esi)
	movl	$0, 32(%esi)
	leal	8(%esi), %eax
	pushl	$__TI1N
	pushl	%eax
	calll	__CxxThrowException@8
	addl	$8, %esp
	jmp	LBB1_7
LBB1_2:                                 # %if.then
	movl	$0, 32(%esi)
	calll	_payload
# %bb.3:                                # %invoke.cont
	movl	%eax, 4(%esi)
	leal	4(%esi), %eax
	pushl	$__TI1H
	pushl	%eax
	calll	__CxxThrowException@8
	addl	$8, %esp
LBB1_7:                                 # %unreachable
	.def	"?dtor$5@?0??produce@@YAXH@Z@4HA";
	.scl	3;
	.type	32;
	.endef
	.p2align	4
"?dtor$5@?0??produce@@YAXH@Z@4HA":
LBB1_5:                                 # %ehcleanup
	pushl	%ebp
	subl	$8, %esp
	leal	-36(%ebp), %esi
	movl	16(%esi), %ebp
	pushl	$2
	calll	_mark
	addl	$12, %esp
	popl	%ebp
	retl                                    # CLEANUPRET
Lfunc_end1:
	.section	.xdata,"dr"
	.p2align	2, 0x0
"L__ehtable$?produce@@YAXH@Z":
	.long	429065506                       # MagicNumber
	.long	1                               # MaxState
	.long	"$stateUnwindMap$?produce@@YAXH@Z" # UnwindMap
	.long	0                               # NumTryBlocks
	.long	0                               # TryBlockMap
	.long	0                               # IPMapEntries
	.long	0                               # IPToStateXData
	.long	0                               # ESTypeList
	.long	1                               # EHFlags
"$stateUnwindMap$?produce@@YAXH@Z":
	.long	-1                              # ToState
	.long	"?dtor$5@?0??produce@@YAXH@Z@4HA" # Action
	.text
                                        # -- End function
	.def	___ehhandler$exercise;
	.scl	3;
	.type	32;
	.endef
	.p2align	4                               # -- Begin function __ehhandler$exercise
___ehhandler$exercise:                  # @"__ehhandler$exercise"
# %bb.0:                                # %entry
	movl	$L__ehtable$exercise, %eax
	jmp	___CxxFrameHandler3             # TAILCALL
                                        # -- End function
	.def	"___ehhandler$?produce@@YAXH@Z";
	.scl	3;
	.type	32;
	.endef
	.p2align	4                               # -- Begin function __ehhandler$?produce@@YAXH@Z
"___ehhandler$?produce@@YAXH@Z":        # @"__ehhandler$?produce@@YAXH@Z"
# %bb.0:                                # %entry
	movl	$"L__ehtable$?produce@@YAXH@Z", %eax
	jmp	___CxxFrameHandler3             # TAILCALL
                                        # -- End function
	.section	.data,"dw",discard,"??_R0H@8"
	.globl	"??_R0H@8"                      # @"??_R0H@8"
	.p2align	2, 0x0
"??_R0H@8":
	.long	"??_7type_info@@6B@"
	.long	0
	.asciz	".H"
	.zero	1

	.section	.xdata,"dr",discard,"__CT??_R0H@84"
	.globl	"__CT??_R0H@84"                 # @"_CT??_R0H@84"
	.p2align	4, 0x0
"__CT??_R0H@84":
	.long	1                               # 0x1
	.long	"??_R0H@8"
	.long	0                               # 0x0
	.long	4294967295                      # 0xffffffff
	.long	0                               # 0x0
	.long	4                               # 0x4
	.long	0

	.section	.xdata,"dr",discard,__CTA1H
	.globl	__CTA1H                         # @_CTA1H
	.p2align	2, 0x0
__CTA1H:
	.long	1                               # 0x1
	.long	"__CT??_R0H@84"

	.section	.xdata,"dr",discard,__TI1H
	.globl	__TI1H                          # @_TI1H
	.p2align	2, 0x0
__TI1H:
	.long	0                               # 0x0
	.long	0
	.long	0
	.long	__CTA1H

	.section	.data,"dw",discard,"??_R0N@8"
	.globl	"??_R0N@8"                      # @"??_R0N@8"
	.p2align	2, 0x0
"??_R0N@8":
	.long	"??_7type_info@@6B@"
	.long	0
	.asciz	".N"
	.zero	1

	.section	.xdata,"dr",discard,"__CT??_R0N@88"
	.globl	"__CT??_R0N@88"                 # @"_CT??_R0N@88"
	.p2align	4, 0x0
"__CT??_R0N@88":
	.long	1                               # 0x1
	.long	"??_R0N@8"
	.long	0                               # 0x0
	.long	4294967295                      # 0xffffffff
	.long	0                               # 0x0
	.long	8                               # 0x8
	.long	0

	.section	.xdata,"dr",discard,__CTA1N
	.globl	__CTA1N                         # @_CTA1N
	.p2align	2, 0x0
__CTA1N:
	.long	1                               # 0x1
	.long	"__CT??_R0N@88"

	.section	.xdata,"dr",discard,__TI1N
	.globl	__TI1N                          # @_TI1N
	.p2align	2, 0x0
__TI1N:
	.long	0                               # 0x0
	.long	0
	.long	0
	.long	__CTA1N

	.section	.debug$S,"dr"
	.p2align	2, 0x0
	.long	4                               # Debug section magic
	.long	241
	.long	Ltmp9-Ltmp8                     # Subsection size
Ltmp8:
	.short	Ltmp11-Ltmp10                   # Record length
Ltmp10:
	.short	4353                            # Record kind: S_OBJNAME
	.long	0                               # Signature
	.byte	0                               # Object name
	.p2align	2, 0x0
Ltmp11:
	.short	Ltmp13-Ltmp12                   # Record length
Ltmp12:
	.short	4412                            # Record kind: S_COMPILE3
	.long	1                               # Flags and language
	.short	7                               # CPUType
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
Ltmp13:
Ltmp9:
	.p2align	2, 0x0
	.safeseh	___ehhandler$exercise
	.safeseh	"___ehhandler$?produce@@YAXH@Z"
	.addrsig
	.addrsig_sym ___CxxFrameHandler3
	.addrsig_sym ___ehhandler$exercise
	.addrsig_sym "___ehhandler$?produce@@YAXH@Z"
	.addrsig_sym "??_7type_info@@6B@"
	.addrsig_sym "??_R0H@8"
	.addrsig_sym "??_R0N@8"
	.globl	__fltused
