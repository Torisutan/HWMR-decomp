; The inner loops of the software triangle filler (drawtri.cpp). In the original this is a module of its own, written in
; assembler: its functions are not aligned as VC6 aligns them, and it keeps values in ebp and in the halves of registers.
; The names are inferred.

        .586
        .model flat

        .data
spanStep  dd ?
spanStepU db ?

        .code

; void SetSpanStep(int du, int dv)
; Remembers the step of u and v (16.16) for the functions below: spanStep has the fraction of du in its
; upper half and dv as 8.8 in its lower half, spanStepU the whole part of du.
; FUNCTION: HOTWHEELS 0x00450a40
        public _SetSpanStep
_SetSpanStep proc
        push    ebp
        mov     ebp, esp
        push    ebx
        mov     eax, dword ptr [ebp+8]
        mov     ebx, dword ptr [ebp+0Ch]
        shr     ebx, 8
        rol     eax, 10h
        mov     [spanStepU], al
        mov     ax, bx
        mov     [spanStep], eax
        pop     ebx
        pop     ebp
        ret
_SetSpanStep endp

; void FillSpanFlat(u_char *dst, int color, int count)
; One colour. Every span is written from its right end to the left: dst points behind the last pixel.
; FUNCTION: HOTWHEELS 0x00450a60
        public _FillSpanFlat
_FillSpanFlat proc
        push    ebp
        mov     ebp, esp
        push    ebx
        mov     edx, dword ptr [ebp+8]
        mov     eax, dword ptr [ebp+0Ch]
        mov     ah, al
        mov     ecx, eax
        shl     eax, 10h
        mov     ax, cx
        mov     ecx, dword ptr [ebp+10h]
        sub     ecx, 10h
        jl      L2
L1:
        mov     dword ptr [edx-4], eax
        mov     dword ptr [edx-8], eax
        mov     dword ptr [edx-0Ch], eax
        mov     dword ptr [edx-10h], eax
        sub     edx, 10h
        nop
        sub     ecx, 10h
        jge     L1
L2:
        add     ecx, 8
        jl      L3
        mov     dword ptr [edx-4], eax
        mov     dword ptr [edx-8], eax
        sub     edx, 8
        sub     ecx, 8
L3:
        add     ecx, 4
        jl      L4
        mov     dword ptr [edx-4], eax
        nop
        sub     edx, 4
        sub     ecx, 4
L4:
        add     ecx, 3
        jl      L6
L5:
        mov     byte ptr [edx-1], al
        dec     edx
        dec     ecx
        jge     L5
L6:
        pop     ebx
        pop     ebp
        ret
_FillSpanFlat endp

; void FillSpanGouraud(u_char *dst, int shade, int dshade, int count, u_char *shadeRow)
; al counts the shade; the carry of its fraction comes in through adc.
; FUNCTION: HOTWHEELS 0x00450ac0
        public _FillSpanGouraud
_FillSpanGouraud proc
        push    ebp
        mov     ebp, esp
        push    edi
        push    esi
        push    ebx
        mov     edi, dword ptr [ebp+8]
        mov     edx, dword ptr [ebp+0Ch]
        mov     ecx, dword ptr [ebp+10h]
        mov     esi, dword ptr [ebp+14h]
        mov     eax, dword ptr [ebp+18h]
        sub     edi, esi
        rol     ecx, 10h
        rol     edx, 10h
        mov     al, dl
        dec     esi
        jl      L8
L7:
        mov     bl, byte ptr [eax]
        add     edx, ecx
        adc     al, cl
        mov     byte ptr [esi+edi], bl
        dec     esi
        jge     L7
L8:
        pop     ebx
        pop     esi
        pop     edi
        pop     ebp
        ret
_FillSpanGouraud endp

; void FillSpan(u_char *dst, int u, int v, int count, u_char *texture)
; bl is u, bh is v: ebx points into a texture of 256 x 256. Four pixels at a time.
; FUNCTION: HOTWHEELS 0x00450af3
        public _FillSpan
_FillSpan proc
        push    ebp
        mov     ebp, esp
        push    edi
        push    esi
        push    ebx
        mov     edi, dword ptr [ebp+8]
        mov     ecx, dword ptr [ebp+0Ch]
        mov     edx, dword ptr [ebp+10h]
        mov     ebx, dword ptr [ebp+18h]
        rol     ecx, 10h
        mov     bl, cl
        shr     edx, 8
        mov     cx, dx
        mov     edx, dword ptr [ebp+14h]
        shl     edx, 10h
        mov     ebp, dword ptr [spanStep]
        mov     dl, byte ptr [spanStepU]
        mov     bh, ch
        sub     edx, 40000h
        jl      L10
L9:
        mov     ah, byte ptr [ebx]
        add     ecx, ebp
        adc     bl, dl
        sub     edi, 4
        mov     bh, ch
        add     ecx, ebp
        mov     esi, ebx
        mov     bh, ch
        adc     bl, dl
        add     ecx, ebp
        mov     al, byte ptr [esi]
        mov     esi, ebx
        adc     bl, dl
        shl     eax, 10h
        mov     bh, ch
        mov     ah, byte ptr [esi]
        add     ecx, ebp
        mov     esi, ebx
        mov     bh, ch
        adc     bl, dl
        nop
        mov     al, byte ptr [esi]
        sub     edx, 40000h
        mov     dword ptr [edi], eax
        jge     L9
L10:
        add     edx, 30000h
        jl      L12
L11:
        mov     al, byte ptr [ebx]
        add     ecx, ebp
        adc     bl, dl
        dec     edi
        mov     byte ptr [edi], al
        mov     bh, ch
        sub     edx, 10000h
        jge     L11
L12:
        pop     ebx
        pop     esi
        pop     edi
        pop     ebp
        ret
_FillSpan endp

; void FillSpanShade(u_char *dst, int u, int v, int count, u_char *texture, u_char *shadeRow)
; As FillSpan, each texel looked up in shadeRow.
; FUNCTION: HOTWHEELS 0x00450b83
        public _FillSpanShade
_FillSpanShade proc
        push    ebp
        mov     ebp, esp
        push    edi
        push    esi
        push    ebx
        mov     edi, dword ptr [ebp+8]
        mov     ecx, dword ptr [ebp+0Ch]
        mov     edx, dword ptr [ebp+10h]
        mov     ebx, dword ptr [ebp+18h]
        rol     ecx, 10h
        mov     bl, cl
        shr     edx, 8
        mov     cx, dx
        mov     esi, dword ptr [ebp+14h]
        mov     eax, dword ptr [ebp+1Ch]
        mov     ebp, dword ptr [spanStep]
        mov     dl, byte ptr [spanStepU]
        mov     bh, ch
        sub     edi, esi
        mov     al, byte ptr [ebx]
        add     ecx, ebp
        adc     bl, dl
        sub     esi, 4
        mov     bh, ch
        jl      L14
L13:
        add     ecx, ebp
        mov     dh, byte ptr [eax]
        mov     al, byte ptr [ebx]
        mov     bh, ch
        adc     bl, dl
        mov     byte ptr [esi+edi+3], dh
        add     ecx, ebp
        mov     dh, byte ptr [eax]
        mov     al, byte ptr [ebx]
        mov     bh, ch
        adc     bl, dl
        mov     byte ptr [esi+edi+2], dh
        add     ecx, ebp
        mov     dh, byte ptr [eax]
        mov     al, byte ptr [ebx]
        mov     bh, ch
        adc     bl, dl
        mov     byte ptr [esi+edi+1], dh
        add     ecx, ebp
        mov     dh, byte ptr [eax]
        mov     al, byte ptr [ebx]
        mov     bh, ch
        adc     bl, dl
        mov     byte ptr [esi+edi], dh
        sub     esi, 4
        jge     L13
L14:
        add     esi, 3
        jl      L16
L15:
        add     ecx, ebp
        mov     dh, byte ptr [eax]
        mov     al, byte ptr [ebx]
        mov     bh, ch
        adc     bl, dl
        mov     byte ptr [esi+edi], dh
        dec     esi
        jge     L15
L16:
        pop     ebx
        pop     esi
        pop     edi
        pop     ebp
        ret
_FillSpanShade endp

; void FillSpanSemi(u_char *dst, int u, int v, int count, u_char *texture, u_char *blend)
; As FillSpan; the texel and the pixel that is there already are the index into blend.
; FUNCTION: HOTWHEELS 0x00450c19
        public _FillSpanSemi
_FillSpanSemi proc
        push    ebp
        mov     ebp, esp
        push    edi
        push    esi
        push    ebx
        mov     edi, dword ptr [ebp+8]
        mov     ecx, dword ptr [ebp+0Ch]
        mov     edx, dword ptr [ebp+10h]
        mov     ebx, dword ptr [ebp+18h]
        rol     ecx, 10h
        mov     bl, cl
        shr     edx, 8
        mov     cx, dx
        mov     edx, dword ptr [ebp+14h]
        shl     edx, 10h
        mov     eax, dword ptr [ebp+1Ch]
        mov     ebp, dword ptr [spanStep]
        mov     dl, byte ptr [spanStepU]
        mov     bh, ch
        sub     edx, 10000h
        jl      L19
        mov     al, byte ptr [ebx]
        add     ecx, ebp
        mov     ah, byte ptr [edi-1]
        mov     bh, ch
        adc     bl, dl
        dec     edi
        mov     dh, byte ptr [eax]
        sub     edx, 10000h
        jl      L18
L17:
        mov     al, byte ptr [ebx]
        add     ecx, ebp
        mov     ah, byte ptr [edi-1]
        mov     bh, ch
        adc     bl, dl
        mov     byte ptr [edi], dh
        mov     dh, byte ptr [eax]
        dec     edi
        sub     edx, 10000h
        jge     L17
L18:
        mov     byte ptr [edi], dh
L19:
        pop     ebx
        pop     esi
        pop     edi
        pop     ebp
        ret
_FillSpanSemi endp

; Nothing jumps here; it looks like an older inner loop of FillSpanSemi.
        ror     ecx, 10h
        ror     edx, 10h
        dec     edi
        mov     al, cl
        mov     ebp, ecx
        dec     esi
        mov     ah, byte ptr [edi]
        je      L22
        jg      L21
        ret
L20:
        mov     byte ptr [edi], bl
        dec     edi
L21:
        mov     bl, byte ptr [eax]
        add     ebp, edx
        adc     al, dl
        dec     esi
        mov     ah, byte ptr [edi-1]
        jg      L20
        mov     byte ptr [edi], bl
        dec     edi
L22:
        mov     bl, byte ptr [eax]
        mov     byte ptr [edi], bl
        ret

        end
