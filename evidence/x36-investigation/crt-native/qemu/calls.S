/* i386 cdecl, no wrapper runtime. One argument remains for the caller. */
.text
.globl _take
.globl _drop
_take:
    movl %esp,_saved
    pushl 4(%esp)
    call *__imp__malloc
    jmp done
_drop:
    movl %esp,_saved
    pushl 4(%esp)
    call *__imp__free
done:
    addl $4,%esp
    incl _calls
    cmpl _saved,%esp
    je balanced
    incl _unbalanced
    movl _saved,%esp
balanced:
    ret

.def @feat.00; .scl 3; .type 0; .endef
.set @feat.00, 1
