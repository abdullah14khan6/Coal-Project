WALKER      equ 1
TURTLE      equ 2
FLAT        equ 3
SHELL       equ 4
SLIDING     equ 5
MUSHROOM    equ 6

A_KIND      equ 0
A_DIR       equ 1
A_X         equ 2
A_FRAC      equ 4
A_TIMER     equ 5
A_Y         equ 6
A_VY        equ 8
A_ACTIVE    equ 10
A_SIZE      equ 12
ACTOR_COUNT equ 8
ACTOR_BYTES equ ACTOR_COUNT*A_SIZE

; UpdateActors -- activates nearby actors, advances them and expires timers.
; Input/output: none. Preserves registers.
UpdateActors:
    push    ax
    push    si
    cmp     byte [pop_ticks], 0
    je      .first
    dec     byte [pop_ticks]
.first:
    mov     si, actors
.next:
    cmp     byte [si+A_KIND], 0
    je      .advance
    mov     ax, [si+A_X]
    sub     ax, [camera_x]
    cmp     ax, -32
    jl      .remove
    cmp     ax, 336
    jle     .activate
    cmp     byte [si+A_ACTIVE], 0
    je      .advance
.activate:
    mov     byte [si+A_ACTIVE], 1
    cmp     byte [si+A_TIMER], 0
    je      .move
    dec     byte [si+A_TIMER]
    jne     .move
    cmp     byte [si+A_KIND], FLAT
    je      .remove
.move:
    push    si
    call    MoveActor
    jmp     .advance
.remove:
    mov     byte [si+A_KIND], 0
.advance:
    add     si, A_SIZE
    cmp     si, actors+ACTOR_BYTES
    jb      .next
    pop     si
    pop     ax
    ret

; MoveActor(record) -- advances a walking creature, shell or mushroom.
; Preserves registers. Callee removes one word.
MoveActor:
    push    bp
    mov     bp, sp
    push    ax
    push    bx
    push    cx
    push    dx
    push    si
    push    di
    mov     si, [bp+4]
    mov     al, [si+A_KIND]
    cmp     al, FLAT
    je      .leave_early
    cmp     al, SHELL
    je      .fall
    mov     dx, 128
    cmp     al, WALKER
    je      .step_x
    mov     dx, 192
    cmp     al, TURTLE
    je      .step_x
    mov     dx, 256
    cmp     al, MUSHROOM
    je      .step_x
    mov     dx, 768
.step_x:
    mov     di, [si+A_X]
    mov     cl, [si+A_FRAC]
    cmp     byte [si+A_DIR], 0
    jg      .advance
    neg     dx
.advance:
    mov     ax, dx
    advance_x si+A_X, si+A_FRAC
    mov     ax, [si+A_X]
    cmp     dx, 0
    jl      .wall_probe
    add     ax, 15
.wall_probe:
    xor     dx, dx
    mov     dl, [si+A_Y+1]
    sub     dx, 8
    push    dx
    push    ax
    call    GetTile
    cmp     al, 1
    jb      .ledge
    cmp     al, 10
    jbe     .turn
.ledge:
    cmp     byte [si+A_KIND], TURTLE
    jne     .fall
    add     dx, 8
    mov     ax, [si+A_X]
    cmp     byte [si+A_DIR], 0
    jl      .ledge_probe
    add     ax, 15
.ledge_probe:
    push    dx
    push    ax
    call    GetTile
    cmp     al, 1
    jb      .turn
    cmp     al, 10
    jbe     .fall
.turn:
    neg     byte [si+A_DIR]
    mov     [si+A_X], di
    mov     [si+A_FRAC], cl
.fall:
    jmp     .gravity
.leave_early:
    jmp     .done
.gravity:
    mov     ax, [si+A_VY]
    add     ax, 64
    cmp     ax, 1024
    jbe     .apply_y
    mov     ax, 1024
.apply_y:
    mov     [si+A_VY], ax
    add     [si+A_Y], ax
    xor     dx, dx
    mov     dl, [si+A_Y+1]
    cmp     dx, 224
    jae     .remove
    mov     cx, [si+A_X]
    add     cx, 2
    push    dx
    push    cx
    call    GetTile
    cmp     al, 1
    jb      .other_foot
    cmp     al, 10
    jbe     .land
.other_foot:
    add     cx, 11
    push    dx
    push    cx
    call    GetTile
    cmp     al, 1
    jb      .enemy_check
    cmp     al, 10
    ja      .enemy_check
.land:
    and     dl, 0F0h
    mov     [si+A_Y+1], dl
    mov     byte [si+A_Y], 0
    mov     word [si+A_VY], 0
.enemy_check:
    cmp     byte [si+A_KIND], MUSHROOM
    je      .done
    cmp     byte [si+A_KIND], SHELL
    je      .done
    mov     di, actors
.enemy_loop:
    cmp     di, si
    je      .enemy_next
    cmp     byte [di+A_KIND], WALKER
    je      .test
    cmp     byte [di+A_KIND], TURTLE
    jne     .enemy_next
.test:
    cmp     byte [di+A_ACTIVE], 0
    je      .enemy_next
    mov     ax, [di+A_X]
    sub     ax, [si+A_X]
    cmp     ax, -16
    jle     .enemy_next
    cmp     ax, 16
    jge     .enemy_next
    mov     al, [di+A_Y+1]
    sub     al, [si+A_Y+1]
    cbw
    cmp     ax, -16
    jle     .enemy_next
    cmp     ax, 16
    jge     .enemy_next
    cmp     byte [si+A_KIND], SLIDING
    jne     .turn_enemy
    mov     byte [di+A_KIND], 0
    arg     500
    call    AddScore
    jmp     .enemy_next
.turn_enemy:
    mov     ax, [di+A_X]
    cmp     ax, [si+A_X]
    jl      .point_right
    mov     byte [si+A_DIR], -1
    mov     byte [di+A_DIR], 1
    jmp     .done
.point_right:
    mov     byte [si+A_DIR], 1
    mov     byte [di+A_DIR], -1
    jmp     .done
.enemy_next:
    add     di, A_SIZE
    cmp     di, actors+ACTOR_BYTES
    jb      .enemy_loop
    jmp     .done
.remove:
    mov     byte [si+A_KIND], 0
.done:
    pop     di
    pop     si
    pop     dx
    pop     cx
    pop     bx
    pop     ax
    pop     bp
    ret     2

; Overlap(x1, top1, right1, feet1, x2, top2, right2, feet2)
; Returns AL=1 for a strict AABB intersection; preserves remaining registers.
Overlap:
    push    bp
    mov     bp, sp
    mov     ax, [bp+4]
    cmp     ax, [bp+16]
    jge     .miss
    mov     ax, [bp+12]
    cmp     ax, [bp+8]
    jge     .miss
    mov     ax, [bp+6]
    cmp     ax, [bp+18]
    jge     .miss
    mov     ax, [bp+14]
    cmp     ax, [bp+10]
    jge     .miss
    mov     ax, 1
    jmp     .done
.miss:
    xor     ax, ax
.done:
    pop     bp
    ret     16

; HeroContacts -- resolves enemy and item overlaps and collects map coins.
; Input/output: none. Preserves registers.
HeroContacts:
    push    ax
    push    bx
    push    cx
    push    dx
    push    si
    push    di
    xor     dx, dx
    mov     dl, [hero_y+1]
    mov     cx, dx
    sub     cx, [hero_height]
    mov     bx, [hero_x]
    add     bx, 2
    mov     di, bx
    add     di, 12
    mov     si, actors
.actor:
    cmp     byte [si+A_KIND], 0
    je      .next
    cmp     byte [si+A_KIND], FLAT
    je      .next
    xor     ax, ax
    mov     al, [si+A_Y+1]
    push    ax
    mov     ax, [si+A_X]
    add     ax, 16
    push    ax
    xor     ax, ax
    mov     al, [si+A_Y+1]
    sub     ax, 16
    cmp     byte [si+A_KIND], SHELL
    jb      .actor_top
    add     ax, 4
.actor_top:
    push    ax
    push    word [si+A_X]
    push    dx
    push    di
    push    cx
    push    bx
    call    Overlap
    or      al, al
    jz      .next
    cmp     byte [si+A_KIND], MUSHROOM
    je      .grow
    cmp     byte [si+A_KIND], SHELL
    je      .kick
    cmp     byte [si+A_TIMER], 0
    jne     .next
    cmp     word [hero_vy], 0
    jle     .hurt
    mov     al, [si+A_Y+1]
    sub     al, 8
    cmp     [previous_feet], al
    ja      .hurt
    push    si
    call    StompActor
    jmp     .coins
.hurt:
    cmp     byte [hurt_ticks], 0
    jne     .next
    cmp     byte [hp], 2
    jne     .death
    mov     byte [hp], 1
    mov     word [hero_height], 16
    mov     byte [hurt_ticks], 60
    jmp     .coins
.death:
    arg     0
    call    BeginDeath
    jmp     .done
.grow:
    mov     byte [si+A_KIND], 0
    mov     byte [hp], 2
    mov     word [hero_height], 32
    arg     1000
    call    AddScore
    jmp     .coins
.kick:
    mov     byte [si+A_KIND], SLIDING
    mov     byte [si+A_TIMER], 8
    mov     byte [si+A_DIR], 1
    mov     ax, [hero_x]
    cmp     ax, [si+A_X]
    jle     .kick_points
    mov     byte [si+A_DIR], -1
.kick_points:
    arg     400
    call    AddScore
.next:
    add     si, A_SIZE
    cmp     si, actors+ACTOR_BYTES
    jae     .coins
    jmp     .actor
.coins:
    xor     dx, dx
    mov     dl, [hero_y+1]
    dec     dx
    mov     cx, dx
    sub     cx, [hero_height]
    inc     cx
    and     cx, -16
.row:
    mov     si, [hero_x]
    add     si, 2
    and     si, -16
    mov     di, [hero_x]
    add     di, 13
.column:
    push    cx
    push    si
    call    GetTile
    cmp     al, 11
    jne     .next_column
    mov     byte [bx], 0
    call    TakeCoin
.next_column:
    add     si, 16
    cmp     si, di
    jle     .column
    add     cx, 16
    cmp     cx, dx
    jle     .row
.done:
    pop     di
    pop     si
    pop     dx
    pop     cx
    pop     bx
    pop     ax
    ret

; StompActor(record) -- changes enemy state, awards chain points, bounces hero.
; Preserves registers. Callee removes one word.
StompActor:
    push    bp
    mov     bp, sp
    push    ax
    push    bx
    mov     bx, [bp+4]
    cmp     byte [bx+A_KIND], WALKER
    jne     .shell
    mov     byte [bx+A_KIND], FLAT
    mov     byte [bx+A_TIMER], 30
    jmp     .bounce
.shell:
    mov     byte [bx+A_KIND], SHELL
    mov     byte [bx+A_TIMER], 0
.bounce:
    mov     al, [bx+A_Y+1]
    sub     al, 16
    mov     [hero_y+1], al
    mov     byte [hero_y], 0
    mov     word [hero_vy], -768
    cmp     byte [held+KEY_SPACE], 0
    je      .score
    mov     word [hero_vy], -1024
.score:
    xor     bx, bx
    mov     bl, [stomp_chain]
    cmp     bl, 10
    jae     .life
    inc     byte [stomp_chain]
    shl     bx, 1
    push    word [stomp_points+bx]
    call    AddScore
    jmp     .done
.life:
    call    GainLife
.done:
    pop     bx
    pop     ax
    pop     bp
    ret     2

; HitBlock(pointer,tile) -- triggers a question block or breaks a brick.
; Preserves registers. Callee removes two words.
HitBlock:
    push    bp
    mov     bp, sp
    push    ax
    push    bx
    push    cx
    push    dx
    push    si
    mov     bx, [bp+4]
    mov     ax, [bp+6]
    cmp     al, 2
    jne     .coin
    cmp     byte [hp], 2
    jne     .done
    mov     byte [bx], 0
    arg     50
    call    AddScore
    jmp     .done
.coin:
    cmp     al, 3
    jne     .mushroom
    mov     byte [bx], 5
    call    TakeCoin
    call    .block_position
    mov     [pop_x], ax
    mov     [pop_y], dx
    mov     byte [pop_ticks], 18
    jmp     .done
.mushroom:
    cmp     al, 4
    jne     .done
    mov     byte [bx], 5
    call    .block_position
    mov     si, actors+6*A_SIZE
.find_slot:
    cmp     byte [si+A_KIND], 0
    je      .spawn
    add     si, A_SIZE
    cmp     si, actors+ACTOR_BYTES
    jb      .find_slot
    jmp     .done
.spawn:
    mov     word [si+A_KIND], 0106h
    mov     [si+A_X], ax
    mov     word [si+A_FRAC], 0
    mov     [si+A_Y+1], dl
    mov     byte [si+A_Y], 0
    mov     word [si+A_VY], 0
    mov     byte [si+A_ACTIVE], 1
.done:
    pop     si
    pop     dx
    pop     cx
    pop     bx
    pop     ax
    pop     bp
    ret     4
.block_position:
    mov     ax, bx
    sub     ax, level_map
    mov     dx, ax
    and     ax, WIDTH-1
    mov     cl, 4
    shl     ax, cl
    and     dx, -WIDTH
    shr     dx, 1
    shr     dx, 1
    ret

stomp_points dw 100,200,400,500,800,1000,2000,4000,5000,8000
pop_ticks db 0
pop_x dw 0
pop_y dw 0
actors times ACTOR_BYTES db 0


