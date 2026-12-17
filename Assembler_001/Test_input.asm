IDEAL
MODEL small
STACK 100h

; ---------- constants ----------
SCREEN_W   equ 80
ESC_KEY    equ 1Bh
VIDEO_SEG  =   0B800h
CHAR_A     equ 'A'

; ---------- data ----------
DATASEG
msg        db 'Hello$', 13, 10
msg2       db "it's ok$"
num_byte   db 12
num_word   dw 1234h, 0FFh, 101b, -1
buf        db ?
far_ptr    dd 0
line_buf   db SCREEN_W dup (' ')
zeros      db 5 dup (0)
grid       db 3 dup (4 dup (1))
pattern    db 3 dup ('ab')
words      dw 4 dup (?)
mixed      db 'Name: ', 20 dup (?), '$'

; ---------- code ----------
CODESEG
start:
    mov ax, @data
    mov ds, ax

; registers, numbers, constants, characters
    mov ax, 5
    mov al, 0Ah
    mov bx, -3
    mov cx, SCREEN_W
    cmp al, ESC_KEY
    mov dl, CHAR_A
    mov dl, 'B'
    add cx, dx
    push es
    pop ds

; labels, offset, jumps
    mov dx, offset msg
    jmp short done
    jmp near ptr done
    jmp far ptr done
    call far print
    jmp 1234h:5678h
done: mov ah, 9
again:
    int 21h

; memory
    mov ax, [bx]
    mov al, [bp-2]
    mov ax, [bx+si+4]
    mov dl, [num_byte]
    mov ax, [num_word+bx+2]
    mov al, [bx+SCREEN_W]

; sizes
    mov [byte bx], 5
    mov [word ptr bx+di], 5
    mov byte ptr [bx], 7
    mov word [si], 7
    jmp [dword ptr far_ptr]
    call dword [bx]

; segment override
    mov es:[di], al
    mov al, [es:bx+si]
    mov al, [byte es:di]
    mov ax, [es:num_word]

; procedure
proc print
    push ax
    pop ax
    ret
endp print

; ---------- errors: each line prints an error, the next line still works ----------
    mov ax, [ax]
    mov ax, [bx+bp]
    mov ax, [si+di]
    mov ax, [bx
    mov ax, [bx-si]
    mov byte [byte bx], 1
    mov byte bx, 1
    mov dx, offset 5
    jmp short ptr done
    mov es:ax, 1
    mov al, [es+di]
    mov al, es:[ds:di]
    mov ax, - bx
    mov ax, 3 dup (1)
x1  db 0 dup (1)
x2  db 4 dup 1
x3  db 4 dup (1
x4  db 4 dup (ax)
    jmp 12345h:0
    jmp 12h:ax
    mov ax, 1

; ---------- not done yet ----------
proc main far
endp main

END start