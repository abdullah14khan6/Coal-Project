; start -- COM entry, no arguments, terminates through DOS. Owns all registers.
start:
    cli
    mov     sp, stack_top
    sti
    cld
    push    cs
    pop     ds
    push    cs
    pop     es
    mov     bx, (image_end-$$+100h+15)/16
    mov     ah, 4Ah
    int     21h
    jc      memory_failure
    mov     bx, 4000
    mov     ah, 48h
    int     21h
    jc      memory_failure
    mov     [frame_segment], ax
    mov     ax, 0013h
    int     10h
    call    LoadFont
    call    InstallInterrupts
.loop:
    call    WaitFrame
    call    ReadKeys
    mov     bx, [game_state]
    call    [state_handlers+bx]
    cmp     word [game_state], EXIT_GAME
    je      clean_exit
    call    DrawFrame
    jmp     .loop

; clean_exit -- no arguments or return. Restores system state and frees the buffer.
clean_exit:
    call    RestoreInterrupts
    mov     ax, 0003h
    int     10h
    mov     es, [frame_segment]
    mov     ah, 49h
    int     21h
    mov     ax, 4C00h
    int     21h

; memory_failure -- print the startup error and return DOS exit code 1.
memory_failure:
    mov     dx, memory_message
    mov     ah, 09h
    int     21h
    mov     ax, 4C01h
    int     21h

; InstallInterrupts -- installs IRQ0 and IRQ1 and programs PIT channel 0.
; Input/output: none. Preserves registers.
InstallInterrupts:
    push    ax
    push    bx
    push    dx
    push    es
    mov     ax, 3508h
    int     21h
    mov     [old_timer], bx
    mov     [old_timer+2], es
    mov     ax, 3509h
    int     21h
    mov     [old_keyboard], bx
    mov     [old_keyboard+2], es
    mov     dx, TimerIRQ
    mov     ax, 2508h
    int     21h
    mov     dx, KeyboardIRQ
    mov     ax, 2509h
    int     21h
    cli
    mov     al, 36h
    out     43h, al
    mov     ax, PIT_DIV
    out     40h, al
    mov     al, ah
    out     40h, al
    sti
    pop     es
    pop     dx
    pop     bx
    pop     ax
    ret

; RestoreInterrupts -- returns PIT and both vectors to DOS defaults.
; Input/output: none. Preserves registers.
RestoreInterrupts:
    push    ax
    push    dx
    push    ds
    cli
    mov     al, 36h
    out     43h, al
    xor     al, al
    out     40h, al
    out     40h, al
    sti
    lds     dx, [old_keyboard]
    mov     ax, 2509h
    int     21h
    push    cs
    pop     ds
    lds     dx, [old_timer]
    mov     ax, 2508h
    int     21h
    pop     ds
    pop     dx
    pop     ax
    ret

; TimerIRQ -- increments frame ticks. Chains on each 65536 accumulated
; PIT clocks so the BIOS clock continues at its original rate.
; Hardware interrupt input, no return value. Preserves registers and flags.
TimerIRQ:
    pushf
    inc     word [cs:ticks]
    add     word [cs:bios_phase], PIT_DIV
    jc      .chain
    push    ax
    mov     al, 20h
    out     20h, al
    pop     ax
    popf
    iret
.chain:
    popf
    jmp     far [cs:old_timer]

; KeyboardIRQ -- converts scan-set-1 make/break bytes into held and pressed states.
; Hardware interrupt input, no return value. Preserves registers and flags.
KeyboardIRQ:
    push    ax
    push    bx
    in      al, 60h
    mov     ah, al
    in      al, 61h
    mov     bl, al
    or      al, 80h
    out     61h, al
    mov     al, bl
    out     61h, al
    cmp     ah, 0E0h
    jae     .ack
    mov     bl, ah
    and     bl, 7Fh
    xor     bh, bh
    test    ah, 80h
    jnz     .released
    cmp     byte [cs:key_held+bx], 0
    jne     .ack
    mov     byte [cs:key_held+bx], 1
    mov     byte [cs:key_pending+bx], 1
    jmp     short .ack
.released:
    mov     byte [cs:key_held+bx], 0
.ack:
    mov     al, 20h
    out     20h, al
    pop     bx
    pop     ax
    iret

; WaitFrame -- sleeps until IRQ0 publishes a fresh tick, then consumes one.
; Input/output: none. Preserves registers.
WaitFrame:
    push    ax
.wait:
    cli
    mov     ax, [ticks]
    cmp     ax, [consumed_tick]
    jne     .ready
    sti
    hlt
    jmp     short .wait
.ready:
    inc     word [consumed_tick]
    sti
    pop     ax
    ret

; ReadKeys -- snapshots edge events and held states atomically for this frame.
; Input/output: none. Preserves registers.
ReadKeys:
    push    ax
    push    cx
    push    si
    push    di
    push    es
    push    ds
    pop     es
    cli
    mov     si, key_held
    mov     di, held
    mov     cx, 128
    rep     movsw
    mov     di, key_pending
    xor     ax, ax
    mov     cx, 64
    rep     stosw
    sti
    pop     es
    pop     di
    pop     si
    pop     cx
    pop     ax
    ret

old_timer       dd 0
old_keyboard    dd 0
bios_phase      dw 0
ticks           dw 0
consumed_tick   dw 0
frame_segment   dw 0
key_held        times 128 db 0
key_pending     times 128 db 0
held            times 128 db 0
pressed         times 128 db 0
memory_message  db 'Cannot allocate the 64000-byte VGA frame buffer.',13,10,'$'

