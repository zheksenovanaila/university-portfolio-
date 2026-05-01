@ Task: compute the Hamming distance on 2 words
@       Given:  2 integer arrays xs and ys, where len(xs)==len(ys)
@       Return: the number of positions where the two arrays differ
@               i.e. | { i | i <- 0..len(xs), xs[i]!=ys[i] } |
	
@ Follows ARM subroutine calling conventions
	
	@ Entry point (Callable from C): 
	.global hamming
	
hamming:		  @ Input: 2 ptrs to int arrays in R0 and R1, length in R2
	PUSH    {r4, r5, r6, lr}
	
	@ intilization
	MOV     r3, #0      @ diff count (result = 0)
	MOV     r4, #0		@ loop index (i = 0)
	
loop:
    @ if i >= len -> exit
    CMP     r4, r2
    BGE     done	
    
    @ load values from arrays
    LDR     r5, [r0, r4, lsl #2]    @ r5 = xs[i]
    LDR     r6, [r1, r4, lsl #2]    @ r6 = ys[i]
	
	@comp and increase counter, if NE
	CMP     r5, r6
    ADDNE   r3, r3, #1      @ NE = Not Equal
    
    @increment index, go to z start of z index
    ADD     r4, r4, #1
    B       loop
    
done:
    @move result r0
    MOV     r0, r3
    
    @restore reg and exit
    POP     {r4, r5, r6, lr}
	
	BX   LR

@ Test data	
.data
.equ VAL1, 1
.equ VAL2, 2	

@ Indicate to the linker that the code in this file does not need the stack
@ to be executable. (Recent versions of GNU ld warn if this is not present.)
.section .note.GNU-stack,"",%progbits
	
