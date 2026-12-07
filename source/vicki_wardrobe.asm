; Vicki replaces Lucia - Wardrobe clothes: Vicki wears the clothes you pick for Lucia, with her own face, hair and body.
; Builds on ZiZc3's "Mandy replaces Lucia" / "Vicky replaces Lucia" 1.1 (VI-Patch). GTA VI 01.002.001 / 01.002.002,
; RVA addresses (PS Patch System address = RVA + 0x400000).
;
; What it does: whenever Lucia's look is put on the player (Wear in a store or wardrobe, loading a save, missions),
; the patch's re-dress runs at once and keeps Lucia's clothes:
;  1. while that re-dress runs, every piece that is not from Vicki's outfit counts as foreign, so Lucia's naked base
;     (her face, body, underwear) is taken out of the copied look, exactly as the patch does while a save loads;
;  2. Vicki's outfit is added, then its clothing pieces come off (the pieces of her outfit, seen while she wears it, whose slot is not one of the 10 body slots: hair, brows, lashes, underwear, skin / makeup);
;  3. Lucia's clothes go on: the pieces she wears whose slot is not one of her 33 body slots and that are not in her
;     naked base (the game's mode-0 look copy, the same copy No clothing uses to undress Lucia).
; Lucia's look is recognised by five of her own body pieces (same ids in all of her looks); they are never copied, so
; a finished re-dress never triggers again. No buttons, no files.
;
; Hooks in the patch's own code (offsets in its caves): cave 3 +0x100 classify -> kc_classify; cave 2 +0x132 -> kc_exit_m;
; +0x14B -> kc_exit_n; +0x26A -> kc_add (7 bytes: jmp + 2 nops); +0x2CD -> kc_post (6 bytes: jmp + nop).
; Wardrobe 1.0: the patch's three caves and this code live in the zero tail of the read-only data segment (RVA
; 0x9EC8F00, made executable by the payload), not in the code padding: no collision with other patches or frame generation.
; Assemble with: nasm -f bin -dWBASE=<where this code goes> -dC2BASE=<where cave 2 goes> <file>.asm (relocate.py does it).
; Wardrobe clothes by ryuken712.
bits 64
org WBASE
%define A(x) ($$ + (x) - WBASE)
%define C2(x) (C2BASE + (x) - 0x8F69B80)   ; an address in the patch's cave 2, at its new place
%define ADDSET  0x5C349E0
%define REMSET  0x5C348D0
%define REQTAB  0xB106570
%define LEFT    0xE7C7ED0
%define D       0xE7C5700
%define EN      (D+0x08)
%define FORCE   (D+0x14)
%define M0P     (D+0x20)               ; Lucia's naked base list (request list after the mode-0 copy)
%define M0N     (D+0x28)
%define EXS     (D+0x600)              ; 32 x {set, variant}
%define EXC     (D+0x700)              ; 32 x slot
%define MAXE    32
%define MN      (D+0x0C)               ; her learned pieces
%define MCS     (D+0x780)              ; 32 x {set, variant}
%define MCC     (D+0x880)              ; 32 x slot
%define MAXM    32

item_e:
        mov     eax, edi
        xor     edx, edx
        mov     ecx, 3
        div     ecx
        mov     rcx, [rbx + rax*8 + 0x168]
        xor     eax, eax
        test    rcx, rcx
        jz      .r
        lea     rdx, [rdx + rdx*4]
        lea     rax, [rcx + rdx*8]
.r:     ret

is_body:                                   ; eax = slot -> ZF=1 if it is one of Lucia's 33 body slots
        cmp     eax, 0x0458b227
        je      .y
        cmp     eax, 0x089f5a97
        je      .y
        cmp     eax, 0x0caf711b
        je      .y
        cmp     eax, 0x0efe3892
        je      .y
        cmp     eax, 0x1e047664
        je      .y
        cmp     eax, 0x378ad10c
        je      .y
        cmp     eax, 0x3817131d
        je      .y
        cmp     eax, 0x44925bfd
        je      .y
        cmp     eax, 0x560bfb65
        je      .y
        cmp     eax, 0x56b9e6b8
        je      .y
        cmp     eax, 0x63c0f7ba
        je      .y
        cmp     eax, 0x7c50ad43
        je      .y
        cmp     eax, 0x7def79ea
        je      .y
        cmp     eax, 0x83a664e7
        je      .y
        cmp     eax, 0x83bc550a
        je      .y
        cmp     eax, 0x864b03ae
        je      .y
        cmp     eax, 0x88f6a116
        je      .y
        cmp     eax, 0x953e5dcb
        je      .y
        cmp     eax, 0x96edae5c
        je      .y
        cmp     eax, 0x9d283797
        je      .y
        cmp     eax, 0xa228cc57
        je      .y
        cmp     eax, 0xb7f3eca1
        je      .y
        cmp     eax, 0xbb5a1e47
        je      .y
        cmp     eax, 0xbc5d1108
        je      .y
        cmp     eax, 0xc23fb388
        je      .y
        cmp     eax, 0xc8bc4e01
        je      .y
        cmp     eax, 0xc9469a2b
        je      .y
        cmp     eax, 0xd5bf26c2
        je      .y
        cmp     eax, 0xdafc38d7
        je      .y
        cmp     eax, 0xdc6b933b
        je      .y
        cmp     eax, 0xea24b45e
        je      .y
        cmp     eax, 0xea89141b
        je      .y
        cmp     eax, 0xf87ba513
        je      .y
        or      ecx, 1                             ; ZF=0 (ecx is free here)
.y:     ret

is_keep:                                   ; eax = slot -> ZF=1 if it is a body slot of her outfit (kept)
        cmp     eax, 0x864b03ae
        je      .y
        cmp     eax, 0xb7f3eca1
        je      .y
        cmp     eax, 0x7c50ad43
        je      .y
        cmp     eax, 0x83a664e7
        je      .y
        cmp     eax, 0xbc5d1108
        je      .y
        cmp     eax, 0xbb5a1e47
        je      .y
        cmp     eax, 0xc9469a2b
        je      .y
        cmp     eax, 0x83973cba
        je      .y
        cmp     eax, 0x8cbffd53
        je      .y
        cmp     eax, 0x83bc550a
        je      .y
        or      ecx, 1
.y:     ret

; ---- is_lucia: ZF=1 if one of Lucia's own body pieces is on her (their ids were the same in all 5 of her looks in the
; piece lists; they are never copied, so a finished re-dress never matches). Changes r13, eax, ecx, edx.
is_lucia:
        xor     r13d, r13d
.l:     cmp     r13d, [rbx+0x160]
        jae     .no
        mov     edi, r13d
        call    item_e
        test    rax, rax
        jz      .n
        mov     rcx, [rax+8]
        test    rcx, rcx
        jz      .n
        mov     eax, [rcx]
        cmp     eax, 0x343c3d48
        je      .y
        cmp     eax, 0x9df06b83
        je      .y
        cmp     eax, 0xc4a50ff5
        je      .y
        cmp     eax, 0x1058a252
        je      .y
        cmp     eax, 0x5ba5864b
        je      .y
.n:     inc     r13d
        jmp     .l
.no:    or      ecx, 1
.y:     ret

; ---- classify (from 0x8F6AD00): eax = item group; ZF=1 foreign. While a forced re-dress runs: all but hers.
kc_classify:
        test    eax, eax
        jz      .ok
        cmp     eax, r15d
        je      .ok
        cmp     dword [rel A(FORCE)], 0
        jne     .fo
        cmp     dword [rel A(LEFT)], 0
        je      A(C2(0x8F69E97))
.fo:    cmp     eax, eax
        ret
.ok:    jmp     A(C2(0x8F69EB6))

; ---- cave 2 exits (body frame). Her outfit is on: nothing to do.
kc_exit_m:
        xor     r13d, r13d                       ; count her outfit pieces (r13, ebp free; r14 kept)
        xor     ebp, ebp
.c:     cmp     r13d, [rbx+0x160]
        jae     .cd
        mov     edi, r13d
        call    item_e
        test    rax, rax
        jz      .cn
        mov     rcx, [rax+8]
        test    rcx, rcx
        jz      .cn
        cmp     [rcx+0x10], r15d
        jne     .cn
        inc     ebp
.cn:    inc     r13d
        jmp     .c
.cd:    mov     eax, MAXM
        cmp     ebp, eax
        cmova   ebp, eax
        cmp     ebp, [rel A(MN)]
        jbe     .pr
        mov     dword [rel A(MN)], 0
        xor     r13d, r13d
.l:     cmp     r13d, [rbx+0x160]
        jae     .pr
        mov     edi, r13d
        call    item_e
        test    rax, rax
        jz      .n
        mov     rcx, [rax+8]
        test    rcx, rcx
        jz      .n
        cmp     [rcx+0x10], r15d
        jne     .n
        mov     edx, [rel A(MN)]
        cmp     edx, MAXM
        jae     .pr
        mov     r8, [rcx]
        lea     r9, [rel A(MCS)]
        mov     [r9 + rdx*8], r8
        mov     r8d, [rcx+0xC]
        lea     r9, [rel A(MCC)]
        mov     [r9 + rdx*4], r8d
        inc     dword [rel A(MN)]
.n:     inc     r13d
        jmp     .l
.pr:    mov     dword [rel A(FORCE)], 0
        jmp     A(C2(0x8F69E6C))
; None of her outfit's pieces on: if it is Lucia's look, re-dress with Lucia's clothes now.
kc_exit_n:
        call    is_lucia
        je      .go
        mov     dword [rel A(FORCE)], 0
        jmp     A(C2(0x8F69E6C))
.go:    mov     dword [rel A(FORCE)], 200
tail:   cmp     dword [rel A(FORCE)], 0
        je      .out
        dec     dword [rel A(FORCE)]
        jmp     A(C2(0x8F69CD1))
.out:   jmp     A(C2(0x8F69E6C))

; ---- kc_add (from 0x8F69DEA): the mode-0 copy (Lucia's naked base) is in request ebp. If the look she wears is
; Lucia's, pick Lucia's clothes now (else keep the ones picked last time).
kc_add:
        test    al, al
        jz      A(C2(0x8F69E5E))
        push    r14
        push    r14
        call    is_lucia                         ; only from Lucia's look
        jne     .w
        movzx   eax, bp
        shl     eax, 7
        lea     rcx, [rel A(REQTAB)]
        add     rcx, rax
        mov     eax, [rcx+0x4C]
        mov     [rel A(M0N)], eax
        mov     rax, [rcx+0x50]
        mov     [rel A(M0P)], rax
        mov     dword [rel A(EN)], 0
        xor     r13d, r13d
.l:     cmp     r13d, [rbx+0x160]
        jae     .w
        mov     edi, r13d
        call    item_e
        test    rax, rax
        jz      .n
        mov     r14, [rax+8]                     ; B
        test    r14, r14
        jz      .n
        mov     eax, [r14+0xC]                   ; slot
        call    is_body
        je      .n
        mov     r8, [r14]                        ; {set, variant}
        mov     edx, [rel A(M0N)]                ; in her naked base?
        mov     r9, [rel A(M0P)]
        test    r9, r9
        jz      .add
.m:     test    edx, edx
        jz      .add
        cmp     [r9], r8d
        je      .n
        add     r9, 8
        dec     edx
        jmp     .m
.add:   mov     edx, [rel A(EN)]
        cmp     edx, MAXE
        jae     .w
        lea     r10, [rel A(EXS)]
        mov     [r10 + rdx*8], r8
        mov     eax, [r14+0xC]
        lea     r10, [rel A(EXC)]
        mov     [r10 + rdx*4], eax
        inc     dword [rel A(EN)]
.n:     inc     r13d
        jmp     .l
.w:     pop     r14
        pop     r14
.go:    xor     r13d, r13d
        jmp     A(C2(0x8F69DF1))

; ---- kc_post (from 0x8F69E4D): her outfit 1 was added (al = result). Take its clothes off, put Lucia's on.
kc_post:
        test    al, al
        jz      A(C2(0x8F69E5E))
        cmp     dword [rel A(EN)], 0
        je      .done
        xor     r14d, r14d                       ; take off her outfit's clothing pieces
.ml:    cmp     r14d, [rel A(MN)]
        jae     .ad
        lea     r10, [rel A(MCC)]
        mov     eax, [r10 + r14*4]
        call    is_keep
        je      .mn
        lea     r10, [rel A(MCS)]
        mov     edi, [r10 + r14*8]
        mov     esi, ebp
        call    A(REMSET)
.mn:    inc     r14d
        jmp     .ml
.ad:
        xor     r13d, r13d
.el:    cmp     r13d, [rel A(EN)]
        jae     .done
        lea     r10, [rel A(EXS)]
        mov     rax, [r10 + r13*8]
        mov     [rsp+0x20], rax
        lea     rdi, [rsp+0x20]
        mov     esi, ebp
        xor     edx, edx
        xor     ecx, ecx
        call    A(ADDSET)
        inc     r13d
        jmp     .el
.done:  mov     dword [rel A(FORCE)], 0
        mov     edi, ebp
        jmp     A(C2(0x8F69E53))
