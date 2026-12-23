IDEAL
MODEL small
STACK 100h

; Every line marked [parser] or [pass 1] must give exactly the error written next to it.
; Lines marked [pass 2] give NO error today: pass 2 must catch them later.
; Lines marked [missed] are not caught anywhere yet (design question).

; ================= constants =================
SCREEN_W    equ 80
ZERO        equ 0
NEG4        equ -4
LIMIT       equ                     ; [parser] a constant needs exactly one value
            equ 5                   ; [parser] a constant needs a name:  NAME equ value
LIMIT2      equ [bx]                ; [parser] a constant's value must be a number, a character or a name
LIMIT3      equ 5, 6                ; [parser] a constant needs exactly one value
SCREEN_W    equ 90                  ; [pass 1] <symbol table: SCREEN_W already defined>
A1          equ B1                  ; [pass 1] the value of A1 is not known here
B1          equ 5
D1          equ 'ABC'               ; [pass 1] the value of D1 is not known here

; ================= data =================
DATASEG
msg         db 'Hello$'
num_byte    db 5
num_word    dw 7
far_ptr     dd 0
cnt         dw 5
C1          equ msg                 ; [pass 1] the value of C1 is not known here
x1          db                      ; [parser] DB needs at least one value
x2          db -3 dup (0)           ; [parser] a negative number can't be a dup count or a far address segment
x3          db 'abc' 'def'          ; [parser] unexpected STRING at the end of the line
x4          db 2 dup (3 dup (?)     ; [parser] expected ')' after the dup value, got NEWLINE
x5          dw 1, 2,                ; [parser] expected an operand, got NEWLINE
msg         db 1                    ; [pass 1] <symbol table: msg already defined>
s1          dw 'ABC'                ; [pass 1] string 'ABC' is too long for dw (at most 2 characters)
s2          dd 'ABCDE'              ; [pass 1] string 'ABCDE' is too long for dd (at most 4 characters)
v1          db [bx]                 ; [pass 1] a data value must be a number, a string, ?, a name or dup
v2          dw ax                   ; [pass 1] a data value must be a number, a string, ?, a name or dup
v3          dw 1234h:5678h          ; [pass 1] a data value must be a number, a string, ?, a name or dup
d1          db cnt dup (0)          ; [pass 1] dup count 'cnt' is not a constant
d2          db LATER dup (0)        ; [pass 1] dup count 'LATER' is not defined (it must be a constant defined before this line)
d3          db ZERO dup (0)         ; [pass 1] dup count 'ZERO' must be at least 1 (it is 0)
d4          db 2 dup (NEG4 dup (0)) ; [pass 1] dup count 'NEG4' must be at least 1 (it is -4)
d5          db 70000 dup (?)        ; [pass 1] data too large (70000 bytes, at most 65535)
d6          dw 40000 dup (?)        ; [pass 1] data too large (80000 bytes, at most 65535)
LATER       equ 3
r1          db 256                  ; [pass 2] 256 doesn't fit in a byte
r2          db -129                 ; [pass 2] -129 doesn't fit in a byte
r3          dw 65536                ; [pass 2] 65536 doesn't fit in a word
r4          db offset msg           ; [pass 2] an address is a word, not a byte
r5          dw nowhere5             ; [pass 2] nowhere5 is not defined

; ================= code =================
CODESEG
start:
        mov ax, @data
        mov ds, ax
back:
        mov ax, [bx+]               ; [parser] expected a register, number or name inside [ ], got RBRACKET
        mov ax, [5-bx]              ; [parser] a register can't be subtracted
        mov ax, [bx+msg+num_word]   ; [parser] only one name inside [ ]
        mov ax, [bx][si]            ; [parser] unexpected LBRACKET at the end of the line
        mov ax, [byte word bx]      ; [parser] expected a register, number or name inside [ ], got WORD
        mov [es:es:di], al          ; [parser] expected a register, number or name inside [ ], got SREG
        mov ax, bx,                 ; [parser] expected an operand, got NEWLINE
        mov ax bx                   ; [parser] unexpected REG16 at the end of the line
        mov , ax                    ; [parser] expected an operand, got COMMA
        mov ax, word ptr            ; [parser] expected '[' after word, got NEWLINE
        mov ax, offset [msg]        ; [parser] expected a name after offset, got LBRACKET
        jmp 1234h:-5                ; [parser] expected a number after ':' in a far address, got MINUS
        call print far              ; [parser] near/far at the end of a line is only allowed after a proc name
        : mov ax, 5                 ; [parser] expected an instruction or a directive, got COLON
        5                           ; [parser] expected an instruction or a directive, got NUMBER
proc far                            ; [parser] expected a name after far, got NEWLINE
proc pp near far                    ; [parser] unexpected FAR at the end of the line
        ret
endp pp

start:                              ; [pass 1] <symbol table: start already defined>
        movx ax, 5                  ; [pass 1] unknown instruction 'movx'
        nop                         ; [pass 1] unknown instruction 'nop'
        neg ax                      ; [pass 1] unknown instruction 'neg'
        mov [bx], 5                 ; [pass 1] illegal operands for 'mov'
        inc [bx]                    ; [pass 1] illegal operands for 'inc'
        mov ax, bl                  ; [pass 1] illegal operands for 'mov'
        mov al, [num_word]          ; [pass 1] illegal operands for 'mov'
        mov [num_byte], ax          ; [pass 1] illegal operands for 'mov'
        inc [far_ptr]               ; [pass 1] illegal operands for 'inc'
        mov ds, 5                   ; [pass 1] illegal operands for 'mov'
        mov ds, @data               ; [pass 1] illegal operands for 'mov'
        mov es, ds                  ; [pass 1] illegal operands for 'mov'
        push al                     ; [pass 1] illegal operands for 'push'
        push 5                      ; [pass 1] illegal operands for 'push'
        add [num_word], [bx]        ; [pass 1] illegal operands for 'add'
        mov ax, bx, cx              ; [pass 1] illegal operands for 'mov'
        mov ax                      ; [pass 1] illegal operands for 'mov'
        ret ax                      ; [pass 1] illegal operands for 'ret'
        jmp [bx]                    ; [pass 1] illegal operands for 'jmp'
        jmp [num_byte]              ; [pass 1] illegal operands for 'jmp'
        call 5                      ; [pass 1] illegal operands for 'call'
        call short back             ; [pass 1] illegal operands for 'call'
        loop near back              ; [pass 1] illegal operands for 'loop'
        je far back                 ; [pass 1] illegal operands for 'je'
        mov ax, msg                 ; [pass 1] illegal operands for 'mov'
        int ax                      ; [pass 1] illegal operands for 'int'

endp lonely                         ; [pass 1] endp without proc
proc p1
        ret
endp p2                             ; [pass 1] endp p2 does not match proc p1 (line 109)
proc outer
proc inner                          ; [pass 1] proc inner starts inside proc outer (line 112), which has no endp
        ret
endp inner
proc p3
        ret
endp p3, p1                         ; [pass 1] endp must be followed by the proc name, or nothing
proc                                ; [pass 1] proc needs a name
proc back                           ; [pass 1] <symbol table: back already defined>
        ret
endp back

        mov al, 300                 ; [pass 2] 300 doesn't fit in a byte
        mov al, 'AB'                ; [pass 2] 2 characters don't fit in a byte
        mov al, @data               ; [pass 2] a segment is a word
        add bl, -129                ; [pass 2] -129 doesn't fit in a byte
        int 256                     ; [pass 2] the int number is one byte (0-255)
        mov ax, [bx+70000]          ; [pass 2] the displacement doesn't fit in a word
        ret 70000                   ; [pass 2] doesn't fit in a word
        jmp nowhere                 ; [pass 2] nowhere is not defined
        call nowhere2               ; [pass 2] nowhere2 is not defined
        mov ax, offset nowhere3     ; [pass 2] nowhere3 is not defined
        mov ax, [bx+nowhere4]       ; [pass 2] nowhere4 is not defined
        je msg                      ; [pass 2] jump to a variable
        jmp short num_byte          ; [pass 2] jump to a variable
        pop cs                      ; [pass 2] pop cs doesn't exist
        mov cs, ax                  ; [pass 2] cs can't be loaded with mov
        mov ax, late_var            ; [pass 2] late_var is a variable (defined later), pass 1 took it as a number
        call far_later              ; [pass 2] far proc defined later got a 3-byte near call
        je too_far                  ; [pass 2] too_far is out of short range
        jmp short too_far           ; [pass 2] too_far is out of short range
filler      db 200 dup (0)
too_far:
        ret
late_var    dw 0
proc far_later far
        retf
endp far_later

mov:    add ax, 1                   ; [missed] a label named like an instruction
proc twonames, extra                ; [missed] the second name is silently ignored
        ret
endp twonames

proc unclosed                       ; [pass 1, after the loop] proc unclosed (line 156) has no endp
        ret
END nowhere                         ; [pass 1, after the loop] END label 'nowhere' is not defined
this line comes after END, so it is never read ### and gives no error
