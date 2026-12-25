; (c) 2026 Jeremy Simon Thornton
; puts() writes the string s and a trailing newline to stdout

        .8086
        .model  large
        .code

        public cga_puts
        cga_puts PROC uses si
            cld                         ; advance SI
            mov     ds, dx              ; DS:DI -> nul terminated c  string
            mov     si, ax
PUTS:       lodsb                       ; read char  AL
            mov     dl, al              ; DL character to output
            test    dl, dl              ; nul terminator?
            jz      NEWLINE             ; yes print CR,LF
            mov     ah, 02h             ; outputs character to STDOUT
            int     21h                 ; DOS function dispatcher
            jmp     PUTS                ; next char

NEWLINE:    mov     ah, 02h
            mov     dl, 10
            int     21h
            mov     dl, 13
            int     21h
            ret
        cga_puts ENDP
        end
