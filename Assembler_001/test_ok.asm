IDEAL
MODEL small
STACK 100h

; ---------- constants (take no bytes) ----------
SCREEN_W    equ 80                      ; 0103  0
ROWS        equ 25                      ; 0103  0
VIDEO_SEG   equ 0B800h                  ; 0103  0
ESC_KEY     equ 27                      ; 0103  0
CHAR_A      equ 'A'                     ; 0103  0
BIG         equ 300                     ; 0103  0
NEG_ONE     equ -1                      ; 0103  0
WIDTH2      equ SCREEN_W                ; 0103  0   a constant made from another constant

DATASEG                                 ; 0103  0
msg         db 'Hello world$'           ; 0103  12
crlf        db 13, 10, '$'              ; 010F  3
num_byte    db 12                       ; 0112  1
num_word    dw 1234h                    ; 0113  2
neg_word    dw -2                       ; 0115  2
far_ptr     dd 0                        ; 0117  4
pair        dw 'AB'                     ; 011B  2   2 chars in one word
tag         dd 'ABCD'                   ; 011D  4   4 chars in one dword
word_tbl    dw 1, 2, 3, 4               ; 0121  8
ptr_tbl     dw offset msg, offset crlf  ; 0129  4
jump_tbl    dw back, skip, print        ; 012D  6   labels defined later
buf         db SCREEN_W dup (0)         ; 0133  80
grid        db ROWS dup (4 dup ('.'))   ; 0183  100   nested dup, constant count
nested      dw 2 dup (3 dup (?))        ; 01E7  12
mixed       db 'Name: ', 10 dup (?), '$'  ; 01F3  17
big_dd      dd 2 dup (12345678h)        ; 0204  8

CODESEG                                 ; 020C  0
start:                                  ; 020C  0
        mov ax, @data                   ; 020C  3
        mov ds, ax                      ; 020F  2
        mov ax, VIDEO_SEG               ; 0211  3
        mov es, ax                      ; 0214  2

; ---------- mov: every form ----------
        mov al, [num_byte]              ; 0216  3   A0  (al + direct address)
        mov ax, [num_word]              ; 0219  3   A1
        mov [num_byte], al              ; 021C  3   A2
        mov [num_word], ax              ; 021F  3   A3
        mov [cs:num_word], ax           ; 0222  4   prefix + A3
        mov bl, 7                       ; 0226  2   B0+r
        mov si, offset msg              ; 0228  3   B8+r
        mov cx, WIDTH2                  ; 022B  3
        mov dl, CHAR_A                  ; 022E  2
        mov bx, -3                      ; 0230  3
        mov [bx], al                    ; 0233  2   88, no displacement
        mov [bp+di+2], ax               ; 0235  3   89, 1-byte displacement
        mov dl, [si]                    ; 0238  2   8A
        mov dx, [bx+300]                ; 023A  4   8B, 2-byte displacement
        mov ax, [bx+word_tbl+2]         ; 023E  4   variable inside [ ] = 2-byte displacement
        mov al, [bx+SCREEN_W]           ; 0242  3   constant inside [ ] = just a number (80)
        mov al, [bp]                    ; 0245  3   [bp] alone needs [bp+0]
        mov ax, es                      ; 0248  2   8C
        mov [word_tbl], es              ; 024A  4   8C to memory
        mov es, [num_word]              ; 024E  4   8E from memory
        mov [byte bx], 5                ; 0252  3   C6
        mov [word bx+si], 300           ; 0255  4   C7
        mov [num_byte], 'x'             ; 0259  5   C6, size from the variable
        mov [num_word], BIG             ; 025E  6   C7, size from the variable
        mov ax, [es:bx]                 ; 0264  3   override inside [ ]
        mov al, es:[di]                 ; 0267  3   override outside [ ]

; ---------- arithmetic ----------
        add ax, 5                       ; 026A  3   83 (fits in a signed byte)
        add ax, BIG                     ; 026D  3   05 (ax, word)
        add bx, BIG                     ; 0270  4   81
        add bx, NEG_ONE                 ; 0274  3   83 with -1
        add al, 5                       ; 0277  2   04
        add bl, 200                     ; 0279  3   80
        add [num_byte], 1               ; 027C  5   80 on a variable
        add [word_tbl], 1               ; 0281  5   83 on a variable
        add cx, dx                      ; 0286  2
        add dx, [num_word]              ; 0288  4
        sub cx, 1                       ; 028C  3
        sub [bx+di], al                 ; 028F  2
        adc dx, 0                       ; 0291  3
        sbb ax, ax                      ; 0294  2
        and al, 0Fh                     ; 0296  2
        and ax, 0FF00h                  ; 0298  3   too big for 83: 25 iw
        or [byte si], 80h               ; 029B  3
        xor ax, ax                      ; 029E  2
        xor si, -128                    ; 02A0  3   -128 still fits 83
        cmp al, ESC_KEY                 ; 02A3  2
        cmp ax, 127                     ; 02A5  3   83
        cmp ax, 128                     ; 02A8  3   3D (128 doesn't fit 83)
        cmp [num_word], 0               ; 02AB  5
        cmp [byte bx+2], 'a'            ; 02B0  4
        inc cx                          ; 02B4  1
        inc al                          ; 02B5  2
        inc [num_byte]                  ; 02B7  4
        dec [word bx]                   ; 02BB  2
        dec di                          ; 02BD  1

; ---------- stack ----------
        push ax                         ; 02BE  1
        push ds                         ; 02BF  1
        push cs                         ; 02C0  1
        push [num_word]                 ; 02C1  4
        pushf                           ; 02C5  1
        popf                            ; 02C6  1
        pop [word bx]                   ; 02C7  2
        pop es                          ; 02C9  1
        pop ax                          ; 02CA  1

; ---------- jumps and calls ----------
back:                                   ; 02CB  0
        dec cx                          ; 02CB  1
        loop back                       ; 02CC  2
        jcxz skip                       ; 02CE  2   forward, short
        je skip                         ; 02D0  2
        jne back                        ; 02D2  2
        jmp back                        ; 02D4  2   backward and close: short EB
        jmp short skip                  ; 02D6  2   forward with short written
        jmp skip                        ; 02D8  3   forward without short: near E9
        jmp near ptr back               ; 02DB  3
        jmp far ptr far_proc            ; 02DE  5
        jmp 1234h:5678h                 ; 02E3  5
        jmp [num_word]                  ; 02E8  4   indirect near
        jmp [word bx]                   ; 02EC  2
        jmp [far_ptr]                   ; 02EE  4   indirect far (dword variable)
        call print                      ; 02F2  3   forward near proc
        call [word si]                  ; 02F5  2
        call [dword bx]                 ; 02F7  2
        call far ptr far_proc           ; 02F9  5
        call 0F000h:0FFF0h              ; 02FE  5
skip:                                   ; 0303  0
        mov ah, 9                       ; 0303  2
        mov dx, offset msg              ; 0305  3
        int 21h                         ; 0308  2
        mov ax, 4C00h                   ; 030A  3
        int 21h                         ; 030D  2

; ---------- procs ----------
proc print                              ; 030F  0
        push ax                         ; 030F  1
        mov ah, 9                       ; 0310  2
        int 21h                         ; 0312  2
        pop ax                          ; 0314  1
        ret                             ; 0315  1
endp print                              ; 0316  0

proc far_proc far                       ; 0316  0
        retf                            ; 0316  1
endp far_proc                           ; 0317  0

proc helper                             ; 0317  0
        ret 4                           ; 0317  3
endp                                    ; 031A  0   endp without a name is fine

proc stopper                            ; 031A  0
        call far_proc                   ; 031A  5   far proc defined above: far call by itself
        hlt                             ; 031F  1
        iret                            ; 0320  1
endp stopper                            ; 0321  0

END start                               ; 0321  0
