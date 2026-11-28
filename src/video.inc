; draw_rect x,y,width,height,colour with word arguments.
%macro draw_rect 5
    arg %5
    arg %4
    arg %3
    arg %2
    arg %1
    call Box
%endmacro
; print_text x,y,string,colour
%macro print_text 4
    arg %4
    arg %3
    arg %2
    arg %1
    call Text
%endmacro
; print_number x,y,digits,low,high
%macro print_number 5
    arg %5
    arg %4
    arg %3
    arg %2
    arg %1
    call Number
%endmacro

; DrawFrame -- draws the active scene off-screen and copies it to VGA.
; Input/output: none. Preserves registers.
DrawFrame:
    push    ax
    push    cx
    push    si
    push    di
    push    ds
    push    es
    mov     es, [frame_segment]
    xor     di, di
    mov     ax, 0101h
    mov     cx, FRAME_WORDS
    rep     stosw
    cmp     word [game_state], TITLE
    je      .panel
    cmp     word [game_state], LIFE_LOST
    je      .panel
    cmp     word [game_state], COMPLETE
    je      .panel
    cmp     word [game_state], GAME_OVER
    je      .panel
    call    DrawWorld
    call    DrawHUD
    cmp     word [game_state], PAUSED
    jne     .copy
.panel:
    call    DrawPanel
.copy:
    xor     si, si
    xor     di, di
    mov     ax, 0A000h
    mov     es, ax
    mov     cx, FRAME_WORDS
    mov     ds, [frame_segment]
    rep     movsw
    pop     es
    pop     ds
    pop     di
    pop     si
    pop     cx
    pop     ax
    ret

; Box(x,y,w,h,colour) -- draws a clipped rectangle in ES (the frame buffer).
; Preserves registers. Callee removes five words.
Box:
    push    bp
    mov     bp, sp
    push    ax
    push    bx
    push    cx
    push    dx
    push    si
    push    di
    mov     bx, [bp+4]
    mov     si, [bp+6]
    mov     cx, [bp+8]
    mov     dx, [bp+10]
    cmp     bx, 0
    jge     .right
    add     cx, bx
    xor     bx, bx
.right:
    mov     ax, 320
    sub     ax, bx
    cmp     cx, ax
    jle     .top
    mov     cx, ax
.top:
    cmp     si, 0
    jge     .bottom
    add     dx, si
    xor     si, si
.bottom:
    mov     ax, 200
    sub     ax, si
    cmp     dx, ax
    jle     .check
    mov     dx, ax
.check:
    cmp     cx, 0
    jle     .done
    cmp     dx, 0
    jle     .done
    push    dx
    mov     ax, 320
    mul     si
    mov     di, ax
    add     di, bx
    pop     dx
    mov     ax, [bp+12]
    mov     bx, cx
    mov     si, 320
    sub     si, bx
.row:
    mov     cx, bx
    rep     stosb
    add     di, si
    dec     dx
    jnz     .row
.done:
    pop     di
    pop     si
    pop     dx
    pop     cx
    pop     bx
    pop     ax
    pop     bp
    ret     10

; Text(x,y,string,colour) -- draws null-terminated text using a BIOS 8x8 font.
; Input: arguments on stack. Preserves registers; callee removes four words.
Text:
    push    bp
    mov     bp, sp
    push    ax
    push    bx
    push    cx
    push    dx
    push    si
    push    di
    push    ds
    mov     si, [bp+8]
    mov     ax, [bp+6]
    mov     bx, 320
    mul     bx
    mov     di, ax
    add     di, [bp+4]
    mov     ax, [font_segment]
    mov     ds, ax
.character:
    xor     ax, ax
    mov     al, [cs:si]
    inc     si
    test    al, al
    jz      .done
    push    di
    shl     ax, 1
    shl     ax, 1
    shl     ax, 1
    mov     bx, [cs:font_offset]
    add     bx, ax
    mov     dx, 8
    mov     al, [bp+10]
.row:
    mov     ah, [bx]
    inc     bx
    mov     cx, 8
.pixel:
    shl     ah, 1
    jnc     .blank
    mov     [es:di], al
.blank:
    inc     di
    loop    .pixel
    add     di, 312
    dec     dx
    jnz     .row
    pop     di
    add     di, 8
    jmp     .character
.done:
    pop     ds
    pop     di
    pop     si
    pop     dx
    pop     cx
    pop     bx
    pop     ax
    pop     bp
    ret     8

; Number(x,y,digits,low,high) -- renders zero-padded unsigned decimal.
; Uses two word divisions per digit and reverses the remainders on stack.
; Preserves registers; callee removes five words.
Number:
    push    bp
    mov     bp, sp
    push    ax
    push    bx
    push    cx
    push    dx
    push    si
    push    di
    mov     cx, [bp+8]
    mov     ax, [bp+10]
    mov     si, [bp+12]
    mov     bx, 10
.divide:
    mov     di, ax
    mov     ax, si
    xor     dx, dx
    div     bx
    mov     si, ax
    mov     ax, di
    div     bx
    push    dx
    loop    .divide
    mov     cx, [bp+8]
    mov     di, number_text
.write:
    pop     ax
    add     al, '0'
    mov     [di], al
    inc     di
    loop    .write
    mov     byte [di], 0
    print_text [bp+4], [bp+6], number_text, 15
    pop     di
    pop     si
    pop     dx
    pop     cx
    pop     bx
    pop     ax
    pop     bp
    ret     10

; DrawWorld -- paints the scrolling mine, visible tiles and actors.
; Input/output: none. Preserves registers.
DrawWorld:
    push    ax
    push    bx
    push    cx
    push    dx
    push    si
    push    di
    draw_rect 0,16,320,176,1
    draw_rect 0,33,320,28,9
    draw_rect 0,86,320,44,8
    draw_rect 0,192,320,8,0
    mov     ax, [camera_x]
    mov     bx, ax
    mov     cl, 4
    shr     bx, cl
    and     ax, 15
    neg     ax
    mov     [tile_left], ax
    mov     si, level_map+WIDTH
    add     si, bx
    mov     dx, 16
.row:
    mov     di, si
    mov     bx, [tile_left]
.column:
    xor     ax, ax
    mov     al, [di]
    test    al, al
    jz      .next
    push    ax
    push    dx
    push    bx
    call    DrawTile
.next:
    inc     di
    add     bx, 16
    cmp     bx, 320
    jge     .row_end
    mov     ax, di
    sub     ax, si
    mov     cx, si
    sub     cx, level_map
    and     cx, WIDTH-1
    add     cx, ax
    cmp     cx, WIDTH
    jb      .column
.row_end:
    add     si, WIDTH
    add     dx, 16
    cmp     dx, 192
    jb      .row
    mov     bx, 990
    sub     bx, [camera_x]
    draw_rect bx,132,26,28,8
    add     bx, 8
    draw_rect bx,142,10,18,0
    cmp     byte [pop_ticks], 0
    je      .actors
    mov     bx, [pop_x]
    sub     bx, [camera_x]
    mov     dx, [pop_y]
    sub     dx, 28
    xor     ax, ax
    mov     al, [pop_ticks]
    add     dx, ax
    arg     11
    push    dx
    push    bx
    call    DrawTile
.actors:
    call    DrawActors
    cmp     word [game_state], DYING
    jne     .blink
    cmp     byte [death_hidden], 0
    jne     .done
    jmp     .hero
.blink:
    test    byte [hurt_ticks], 1
    jnz     .done
.hero:
    call    DrawHero
.done:
    pop     di
    pop     si
    pop     dx
    pop     cx
    pop     bx
    pop     ax
    ret

; DrawTile(x,y,code) -- draws original layered tile graphics.
; Preserves registers; callee removes three words.
DrawTile:
    push    bp
    mov     bp, sp
    push    ax
    push    bx
    push    dx
    mov     bx, [bp+4]
    mov     dx, [bp+6]
    mov     ax, [bp+8]
    cmp     ax, 12
    jne     .coin_check
    add     bx, 7
    draw_rect bx,dx,2,16,15
    cmp     dx, 32
    jne     .flag_done
    add     bx, 2
    draw_rect bx,dx,7,7,12
.flag_done:
    jmp     .done
.coin_check:
    cmp     ax, 11
    jne     .solid
    add     bx, 5
    add     dx, 3
    draw_rect bx,dx,6,10,14
    inc     bx
    inc     dx
    draw_rect bx,dx,2,8,15
    jmp     .done
.solid:
    cmp     ax, 10
    je      .stair
    push    bx
    mov     bx, ax
    mov     al, [tile_colors+bx]
    pop     bx
    xor     ah, ah
    draw_rect bx,dx,16,16,ax
    mov     ax, [bp+8]
    cmp     ax, 6
    jb      .texture
    cmp     ax, 9
    ja      .texture
    add     bx, 2
    draw_rect bx,dx,3,16,10
    cmp     word [bp+8], 8
    jae     .done
    sub     bx, 2
    draw_rect bx,dx,16,3,10
    jmp     .done
.stair:
    ; Outlined stone blocks separate the steps from the cavern wall.
    draw_rect bx,dx,16,16,0
    inc     bx
    inc     dx
    draw_rect bx,dx,14,14,7
    draw_rect bx,dx,14,2,15
    add     dx, 11
    draw_rect bx,dx,14,3,8
    jmp     .done
.texture:
    draw_rect bx,dx,16,2,8
    cmp     word [bp+8], 3
    je      .question
    cmp     word [bp+8], 4
    je      .question
    add     bx, 3
    add     dx, 8
    draw_rect bx,dx,11,1,8
    jmp     .done
.question:
    add     bx, 5
    add     dx, 4
    draw_rect bx,dx,6,2,0
    add     bx, 4
    add     dx, 2
    draw_rect bx,dx,2,2,0
    sub     bx, 2
    add     dx, 2
    draw_rect bx,dx,2,2,0
    add     dx, 4
    draw_rect bx,dx,2,2,0
.done:
    pop     dx
    pop     bx
    pop     ax
    pop     bp
    ret     6

; DrawActors -- paints each visible enemy or item according to its state.
; Input/output: none. Preserves registers.
DrawActors:
    push    ax
    push    bx
    push    dx
    push    si
    mov     si, actors
.loop:
    mov     al, [si+A_KIND]
    or      al, al
    jz      .next
    mov     bx, [si+A_X]
    sub     bx, [camera_x]
    cmp     bx, -16
    jle     .next
    cmp     bx, 320
    jge     .next
    xor     dx, dx
    mov     dl, [si+A_Y+1]
    cmp     al, FLAT
    jne     .full
    sub     dx, 4
    draw_rect bx,dx,16,4,6
    jmp     .next
.full:
    sub     dx, 12
    cmp     al, MUSHROOM
    jne     .enemy
    draw_rect bx,dx,16,7,13
    add     bx, 5
    add     dx, 7
    draw_rect bx,dx,6,5,15
    jmp     .next
.enemy:
    cmp     al, WALKER
    jne     .shell
    draw_rect bx,dx,16,12,6
    jmp     .eye
.shell:
    draw_rect bx,dx,16,12,2
    inc     bx
    draw_rect bx,dx,12,3,10
    dec     bx
    cmp     byte [si+A_KIND], TURTLE
    jne     .next
.eye:
    add     bx, 10
    add     dx, 5
    draw_rect bx,dx,3,3,15
.next:
    add     si, A_SIZE
    cmp     si, actors+ACTOR_BYTES
    jae     .done
    jmp     .loop
.done:
    pop     si
    pop     dx
    pop     bx
    pop     ax
    ret

; DrawHero -- draws an asymmetric miner with feet-fixed tall form and poses.
; Input/output: none. Preserves registers.
DrawHero:
    push    ax
    push    bx
    push    dx
    mov     bx, [hero_x]
    sub     bx, [camera_x]
    xor     dx, dx
    mov     dl, [hero_y+1]
    sub     dx, [hero_height]
    draw_rect bx,dx,16,4,14
    add     bx, 2
    add     dx, 4
    draw_rect bx,dx,12,5,6
    cmp     byte [facing], 0
    jl      .lamp
    add     bx, 8
.lamp:
    dec     dx
    draw_rect bx,dx,4,3,15
    mov     bx, [hero_x]
    sub     bx, [camera_x]
    add     bx, 2
    add     dx, 6
    mov     ax, [hero_height]
    sub     ax, 11
    draw_rect bx,dx,12,ax,11
    add     dx, ax
    cmp     byte [grounded], 0
    je      .jump
    cmp     word [hero_vx], 0
    je      .stand
    test    byte [consumed_tick], 4
    jz      .stand
    draw_rect bx,dx,16,2,9
    jmp     .done
.jump:
    dec     dx
.stand:
    draw_rect bx,dx,4,2,9
    add     bx, 8
    draw_rect bx,dx,4,2,9
.done:
    pop     dx
    pop     bx
    pop     ax
    ret

; DrawHUD -- draws the fixed score, coins, world, time, lives and hearts.
; Input/output: none. Preserves registers.
DrawHUD:
    push    ax
    draw_rect 0,0,320,16,0
    print_text 4,0,label_score,7
    print_number 4,8,6,[score],[score+2]
    print_text 61,0,label_coins,7
    print_text 61,8,label_cross,15
    xor     ax, ax
    mov     al, [coins]
    print_number 69,8,2,ax,0
    print_text 116,0,label_world,7
    print_text 116,8,label_world_num,15
    print_text 173,0,label_time,7
    print_number 173,8,3,[seconds],0
    print_text 222,0,label_lives,7
    print_text 222,8,label_cross,15
    xor     ax, ax
    mov     al, [lives]
    print_number 230,8,2,ax,0
    print_text 277,0,label_hp,7
    draw_rect 278,9,3,3,12
    draw_rect 282,9,3,3,12
    draw_rect 279,11,5,2,12
    draw_rect 280,13,3,2,12
    mov     ax, 8
    cmp     byte [hp], 2
    jne     .right
    mov     ax, 12
.right:
    draw_rect 288,9,3,3,ax
    draw_rect 292,9,3,3,ax
    draw_rect 289,11,5,2,ax
    draw_rect 290,13,3,2,ax
    pop     ax
    ret

; DrawPanel -- shows the title, pause or result panel.
; Input/output: none. Preserves registers.
DrawPanel:
    push    ax
    draw_rect 39,43,242,116,3
    draw_rect 42,46,236,110,0
    cmp     word [game_state], TITLE
    je      .title
    cmp     word [game_state], PAUSED
    je      .pause
    cmp     word [game_state], LIFE_LOST
    je      .retry
    cmp     word [game_state], COMPLETE
    je      .complete
    jmp     .game_over
.title:
    print_text 104,62,title_name,14
    print_text 84,139,title_controls,7
    mov     ax, 14
    cmp     byte [menu_item], 0
    je      .start_text
    mov     ax, 7
.start_text:
    print_text 120,91,title_start,ax
    xor     ax, 9
    print_text 120,106,title_exit,ax
    jmp     .done
.pause:
    print_text 136,75,pause_name,14
    print_text 72,107,pause_help,15
    jmp     .done
.retry:
    print_text 124,70,retry_name,14
    print_text 104,101,retry_lives,15
    xor     ax, ax
    mov     al, [lives]
    print_number 192,101,2,ax,0
    jmp     .done
.complete:
    print_text 104,56,complete_name,14
    print_text 66,74,time_label,15
    print_number 210,74,3,[seconds],0
    print_text 66,88,bonus_label,15
    print_number 202,88,5,[time_bonus],0
    print_text 66,102,label_coins,15
    xor     ax, ax
    mov     al, [coins]
    print_number 218,102,2,ax,0
    jmp     .final_score
.game_over:
    print_text 124,72,over_name,12
.final_score:
    print_text 66,117,label_score,15
    print_number 194,117,6,[score],[score+2]
    print_text 100,139,end_help,7
.done:
    pop     ax
    ret

; LoadFont -- caches the BIOS pointer to its 8x8 font at startup.
; Input/output: none. Preserves registers.
LoadFont:
    push    ax
    push    bx
    push    cx
    push    dx
    push    bp
    push    es
    mov     ax, 1130h
    mov     bh, 3
    int     10h
    mov     [font_segment], es
    mov     [font_offset], bp
    pop     es
    pop     bp
    pop     dx
    pop     cx
    pop     bx
    pop     ax
    ret

font_segment dw 0
font_offset dw 0
tile_left dw 0
tile_colors db 0,6,4,14,14,7,2,2,2,2,8
number_text times 7 db 0
label_score db 'SCORE',0
label_coins db 'COINS',0
label_world db 'WORLD',0
label_world_num db '1-1',0
label_time db 'TIME',0
label_lives db 'LIVES',0
label_cross db 'X',0
label_hp db 'HP',0
title_name db 'CINDER COURIER',0
title_start db 'START GAME',0
title_exit db 'EXIT',0
title_controls db 'UP/DOWN AND ENTER',0
pause_name db 'PAUSED',0
pause_help db 'P RESUME   ESC TITLE',0
retry_name db 'WORLD 1-1',0
retry_lives db 'LIVES LEFT',0
complete_name db 'LEVEL COMPLETE',0
time_label db 'TIME LEFT',0
bonus_label db 'TIME BONUS',0
over_name db 'GAME OVER',0
end_help db 'ENTER FOR TITLE',0

