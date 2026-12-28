	.def	@feat.00;
	.scl	3;
	.type	0;
	.endef
	.globl	@feat.00
@feat.00 = 1
	.file	"seh.c"
	.def	_trigger;
	.scl	2;
	.type	32;
	.endef
	.text
	.globl	_trigger                        # -- Begin function trigger
	.p2align	4
_trigger:                               # @trigger
Lfunc_begin0:
# %bb.0:                                # %entry
	pushl	%ebp
	movl	%esp, %ebp
	pushl	%ebx
	pushl	%edi
	pushl	%esi
	subl	$32, %esp
Ltrigger$frame_escape_0 = -40
Ltrigger$frame_escape_1 = -44
	movl	8(%ebp), %eax
	movl	%esp, -36(%ebp)
	movl	$-1, -16(%ebp)
	movl	$L__ehtable$trigger, -20(%ebp)
	leal	-28(%ebp), %ecx
	movl	$__except_handler3, -24(%ebp)
	movl	%fs:0, %edx
	movl	%edx, -28(%ebp)
	movl	%ecx, %fs:0
	movl	%eax, -40(%ebp)
	movl	$1, -16(%ebp)
	pushl	%eax
	calll	_fail
	addl	$4, %esp
# %bb.1:                                # %invoke.cont
	pushl	$1
	calll	_marker
	addl	$4, %esp
# %bb.2:                                # %invoke.cont1
	movl	$0, -16(%ebp)
	calll	"?fin$0@0@trigger@@"
LBB0_6:                                 # %__try.cont
	movl	-28(%ebp), %eax
	movl	%eax, %fs:0
	addl	$32, %esp
	popl	%esi
	popl	%edi
	popl	%ebx
	popl	%ebp
	retl
LBB0_5:                                 # %__except.ret
$ehgcr_0_5:
	movl	-24(%ebp), %esp
	addl	$12, %ebp
	movl	$-1, -16(%ebp)
	pushl	$3
	calll	_marker
	addl	$4, %esp
	jmp	LBB0_6
	.def	"?dtor$3@?0?trigger@4HA";
	.scl	3;
	.type	32;
	.endef
	.p2align	4
"?dtor$3@?0?trigger@4HA":
LBB0_3:                                 # %ehcleanup
	pushl	%ebp
	pushl	%eax
	addl	$12, %ebp
	calll	"?fin$0@0@trigger@@"
# %bb.4:                                # %invoke.cont3
	addl	$4, %esp
	popl	%ebp
	retl                                    # CLEANUPRET
Lfunc_end0:
	.section	.xdata,"dr"
Ltrigger$parent_frame_offset = -36
	.p2align	2, 0x0
L__ehtable$trigger:
	.long	-1                              # ToState
	.long	"?filt$0@0@trigger@@"           # FilterFunction
	.long	LBB0_5                          # ExceptionHandler
	.long	0                               # ToState
	.long	0                               # Null
	.long	"?dtor$3@?0?trigger@4HA"        # FinallyFunclet
	.text
                                        # -- End function
	.def	"?filt$0@0@trigger@@";
	.scl	3;
	.type	32;
	.endef
	.p2align	4                               # -- Begin function ?filt$0@0@trigger@@
"?filt$0@0@trigger@@":                  # @"?filt$0@0@trigger@@"
# %bb.0:                                # %entry
	pushl	%ebp
	movl	%esp, %ebp
	pushl	%esi
	movl	(%ebp), %eax
	movl	-20(%eax), %ecx
	movl	(%ecx), %edx
	movl	(%edx), %edx
	movl	$Ltrigger$parent_frame_offset, %esi
	subl	%esi, %eax
	movl	$-24, %esi
	movl	%edx, Ltrigger$frame_escape_1(%esi,%eax)
	pushl	%ecx
	pushl	Ltrigger$frame_escape_0(%esi,%eax)
	calll	_accept
	addl	$8, %esp
	popl	%esi
	popl	%ebp
	retl
                                        # -- End function
	.def	"?fin$0@0@trigger@@";
	.scl	3;
	.type	32;
	.endef
	.p2align	4                               # -- Begin function ?fin$0@0@trigger@@
"?fin$0@0@trigger@@":                   # @"?fin$0@0@trigger@@"
# %bb.0:                                # %entry
	pushl	$2
	calll	_marker
	addl	$4, %esp
	retl
                                        # -- End function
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
	.long	0                               # Flags and language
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
	.safeseh	__except_handler3
	.addrsig
	.addrsig_sym _trigger
	.addrsig_sym "?filt$0@0@trigger@@"
	.addrsig_sym __except_handler3
