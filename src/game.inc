; State handlers use shared persistent state and preserve registers.
state_handlers dw TitleFrame, PlayingFrame, PausedFrame, DyingFrame
               dw LifeLostFrame, WinningFrame, EndFrame, EndFrame, EndFrame

; TitleFrame -- handles the title selection and starts a fresh run.
TitleFrame:
    push    ax
    cmp     byte [pressed+KEY_ESC], 0
    jne     .exit
    mov     al, [pressed+KEY_UP]
    or      al, [pressed+KEY_DOWN]
    jz      .select
    xor     byte [menu_item], 1
.select:
    cmp     byte [pressed+KEY_ENTER], 0
    je      .done
    cmp     byte [menu_item], 0
    jne     .exit
    mov     word [score], 0
    mov     word [score+2], 0
    mov     byte [coins], 0
    mov     byte [lives], 3
    call    ResetLevel
.done:
    pop     ax
    ret
.exit:
    mov     word [game_state], EXIT_GAME
    jmp     short .done

; PlayingFrame -- updates controls, physics, actors, time, triggers and camera.
PlayingFrame:
    push    ax
    cmp     byte [pressed+KEY_ESC], 0
    jne     .title
    cmp     byte [pressed+KEY_PAUSE], 0
    jne     .pause
    cmp     byte [pressed+3Bh], 0         ; F1 demo shortcut
    je      .check_coins
    mov     word [seconds], 5
.check_coins:
    cmp     byte [pressed+3Ch], 0         ; F2 demo shortcut
    je      .update
    mov     byte [coins], 99
.update:
    cmp     byte [hurt_ticks], 0
    je      .move
    dec     byte [hurt_ticks]
.move:
    mov     al, [hero_y+1]
    mov     [previous_feet], al
    call    MoveHero
    call    UpdateActors
    call    HeroContacts
    cmp     word [game_state], PLAYING
    jne     .done
    inc     byte [clock_frames]
    cmp     byte [clock_frames], 30
    jb      .pit
    mov     byte [clock_frames], 0
    dec     word [seconds]
    jnz     .pit
    arg     0
    call    BeginDeath
    jmp     short .done
.pit:
    mov     ax, [hero_y]
    mov     al, ah
    xor     ah, ah
    sub     ax, [hero_height]
    cmp     ax, 192
    jl      .flag
    arg     1
    call    BeginDeath
    jmp     short .done
.flag:
    call    CheckFlag
    call    UpdateCamera
    jmp     short .done
.title:
    mov     word [game_state], TITLE
    mov     byte [menu_item], 0
    jmp     short .done
.pause:
    mov     word [game_state], PAUSED
.done:
    pop     ax
    ret

; PausedFrame -- resumes gameplay or returns to the title.
PausedFrame:
    cmp     byte [pressed+KEY_ESC], 0
    je      .toggle
    mov     word [game_state], TITLE
    mov     byte [menu_item], 0
    ret
.toggle:
    cmp     byte [pressed+KEY_PAUSE], 0
    je      .done
    mov     word [game_state], PLAYING
.done:
    ret

; DyingFrame -- animates the death, then deducts one life.
DyingFrame:
    push    ax
    cmp     byte [death_hidden], 0
    jne     .tick
    add     word [hero_vy], 48
    mov     ax, [hero_vy]
    add     [hero_y], ax
    cmp     byte [hero_y+1], 244
    jb      .tick
    mov     byte [death_hidden], 1
.tick:
    dec     byte [sequence_ticks]
    jnz     .done
    dec     byte [lives]
    jz      .over
    mov     word [game_state], LIFE_LOST
    mov     byte [sequence_ticks], 60
    jmp     short .done
.over:
    mov     word [game_state], GAME_OVER
.done:
    pop     ax
    ret

; LifeLostFrame -- waits two seconds and restores the level.
LifeLostFrame:
    dec     byte [sequence_ticks]
    jnz     .done
    call    ResetLevel
.done:
    ret

; WinningFrame -- interpolates the pole slide then walks toward the station.
WinningFrame:
    push    ax
    push    bx
    push    dx
    dec     byte [sequence_ticks]
    jz      .finish
    cmp     byte [sequence_ticks], 30
    jb      .walk
    xor     ax, ax
    mov     al, [sequence_ticks]
    sub     ax, 30
    mul     word [slide_distance]
    mov     bx, 30
    div     bx
    neg     ax
    add     ax, 160
    mov     [hero_y+1], al
    jmp     short .done
.walk:
    mov     word [hero_y], 160*256
    inc     word [hero_x]
    call    UpdateCamera
    jmp     short .done
.finish:
    mov     ax, [seconds]
    mov     bx, 50
    mul     bx
    mov     [time_bonus], ax
    push    ax
    call    AddScore
    mov     word [game_state], COMPLETE
.done:
    pop     dx
    pop     bx
    pop     ax
    ret

; EndFrame -- returns from either result screen on Enter.
EndFrame:
    cmp     byte [pressed+KEY_ENTER], 0
    je      .done
    mov     word [game_state], TITLE
    mov     byte [menu_item], 0
.done:
    ret

; ResetLevel -- restores mutable map and actor records and reinitializes the hero.
; Input/output: none. Preserves registers.
ResetLevel:
    push    cx
    push    si
    push    di
    push    es
    push    ds
    pop     es
    mov     si, original_map
    mov     di, level_map
    mov     cx, MAP_BYTES/2
    rep     movsw
    mov     si, initial_actors
    mov     di, actors
    mov     cx, ACTOR_BYTES/2
    rep     movsw
    mov     word [hero_x], 32
    mov     byte [hero_frac], 0
    mov     word [hero_y], 160*256
    mov     word [hero_vx], 0
    mov     word [hero_vy], 0
    mov     word [hero_height], 16
    mov     byte [grounded], 1
    mov     byte [facing], 1
    mov     byte [hp], 1
    mov     byte [hurt_ticks], 0
    mov     byte [stomp_chain], 0
    mov     word [camera_x], 0
    mov     word [seconds], 300
    mov     byte [clock_frames], 0
    mov     byte [pop_ticks], 0
    mov     word [game_state], PLAYING
    pop     es
    pop     di
    pop     si
    pop     cx
    ret

; AddScore(points) -- adds unsigned points to a two-word score and clamps.
; Preserves registers. Callee removes one word.
AddScore:
    push    bp
    mov     bp, sp
    push    ax
    mov     ax, [bp+4]
    add     [score], ax
    adc     word [score+2], 0
    cmp     word [score+2], 000Fh
    ja      .cap
    jb      .done
    cmp     word [score], 423Fh
    jbe     .done
.cap:
    mov     word [score], 423Fh
    mov     word [score+2], 000Fh
.done:
    pop     ax
    pop     bp
    ret     2

; GainLife -- increments lives up to 99. Input/output: none.
GainLife:
    cmp     byte [lives], 99
    jae     .done
    inc     byte [lives]
.done:
    ret

; TakeCoin -- increments the coin counter and awards coin points.
TakeCoin:
    arg     200
    call    AddScore
    inc     byte [coins]
    cmp     byte [coins], 100
    jb      .done
    mov     byte [coins], 0
    call    GainLife
.done:
    ret

; GetTile(x,y) -- returns tile in AL and map-byte pointer in BX (0 if outside).
; Above the HUD and beyond the sides are solid; below the map is empty.
GetTile:
    push    bp
    mov     bp, sp
    push    cx
    push    dx
    xor     bx, bx
    mov     ax, [bp+4]
    cmp     ax, 0
    jl      .solid
    cmp     ax, WORLD_W
    jae     .solid
    mov     dx, [bp+6]
    cmp     dx, 16
    jl      .solid
    cmp     dx, 192
    jae     .air
    mov     cl, 4
    shr     ax, cl
    and     dx, 00F0h
    shl     dx, 1
    shl     dx, 1
    mov     bx, ax
    add     bx, dx
    add     bx, level_map
    mov     al, [bx]
    jmp     short .done
.solid:
    mov     al, 1
    jmp     short .done
.air:
    xor     al, al
.done:
    xor     ah, ah
    pop     dx
    pop     cx
    pop     bp
    ret     4

; MoveHero -- updates facing, speed, jump, gravity and both collision axes.
; Input/output: none. Preserves registers.
MoveHero:
    push    ax
    push    bx
    mov     ax, [hero_vx]
    mov     bl, [held+KEY_LEFT]
    mov     bh, [held+KEY_RIGHT]
    cmp     bl, bh
    jne     .direction
    test    ax, ax
    jz      .limit
    js      .friction_left
    sub     ax, 16
    jns     .limit
    jmp     short .zero
.friction_left:
    add     ax, 16
    jle     .limit
.zero:
    xor     ax, ax
    jmp     short .limit
.direction:
    cmp     bl, 0
    je      .right
    mov     byte [facing], -1
    sub     ax, 32
    jmp     short .limit
.right:
    mov     byte [facing], 1
    add     ax, 32
.limit:
    mov     bx, 0180h
    cmp     byte [held+KEY_SHIFT], 0
    je      .positive_limit
    mov     bx, 0280h
.positive_limit:
    cmp     ax, bx
    jle     .negative_limit
    mov     ax, bx
.negative_limit:
    neg     bx
    cmp     ax, bx
    jge     .save
    mov     ax, bx
.save:
    mov     [hero_vx], ax
    call    MoveHeroX
    cmp     byte [grounded], 0
    je      .cut
    cmp     byte [pressed+KEY_SPACE], 0
    je      .gravity
    mov     word [hero_vy], -1504         ; ~66 px full jump
    jmp     short .gravity
.cut:
    cmp     byte [held+KEY_SPACE], 0
    jne     .gravity
    cmp     word [hero_vy], -512
    jge     .gravity
    mov     word [hero_vy], -512
.gravity:
    mov     ax, [hero_vy]
    add     ax, 64
    cmp     ax, 1024
    jle     .save_y
    mov     ax, 1024
.save_y:
    mov     [hero_vy], ax
    call    MoveHeroY
    pop     bx
    pop     ax
    ret

; MoveHeroX -- advances X, clamps camera bounds and resolves the leading side.
; Input/output: none. Preserves registers.
MoveHeroX:
    push    ax
    push    bx
    push    cx
    push    dx
    push    si
    mov     ax, [hero_vx]
    or      ax, ax
    jz      .done
    advance_x hero_x, hero_frac
    mov     ax, [hero_x]
    cmp     ax, [camera_x]
    jl      .left_edge
    cmp     ax, WORLD_W-16
    jg      .right_edge
    add     ax, 2
    cmp     word [hero_vx], 0
    jl      .probe
    add     ax, 11
.probe:
    mov     si, ax
    xor     dx, dx
    mov     dl, [hero_y+1]
    dec     dx
    mov     cx, dx
    sub     cx, [hero_height]
    inc     cx
.loop:
    push    cx
    push    si
    call    GetTile
    cmp     al, 1
    jb      .sky
    cmp     al, 10
    jbe     .wall
.sky:
    cmp     cx, dx
    je      .done
    add     cx, 16
    cmp     cx, dx
    jle     .loop
    mov     cx, dx
    jmp     short .loop
.wall:
    and     si, -16
    cmp     word [hero_vx], 0
    jl      .left_wall
    sub     si, 14
    jmp     short .snap
.left_wall:
    add     si, 14
    jmp     short .snap
.left_edge:
    mov     si, [camera_x]
    jmp     short .snap
.right_edge:
    mov     si, WORLD_W-16
.snap:
    mov     [hero_x], si
    mov     byte [hero_frac], 0
    mov     word [hero_vx], 0
.done:
    pop     si
    pop     dx
    pop     cx
    pop     bx
    pop     ax
    ret

; MoveHeroY -- advances feet position and resolves floor and ceiling separately.
; Input/output: none. Preserves registers.
MoveHeroY:
    push    ax
    push    bx
    push    cx
    push    dx
    push    si
    mov     byte [grounded], 0
    mov     ax, [hero_vy]
    add     [hero_y], ax
    xor     dx, dx
    mov     dl, [hero_y+1]
    test    ax, ax
    jns     .coordinates
    sub     dx, [hero_height]
.coordinates:
    mov     si, [hero_x]
    add     si, 13
    mov     cx, si
    sub     cx, 11
.probe:
    push    dx
    push    cx
    call    GetTile
    cmp     al, 1
    jb      .other_side
    cmp     al, 10
    jbe     .hit
.other_side:
    cmp     cx, si
    je      .done
    mov     cx, si
    jmp     short .probe
.hit:
    cmp     word [hero_vy], 0
    jl      .ceiling
    and     dl, 0F0h
    mov     [hero_y+1], dl
    mov     byte [grounded], 1
    mov     byte [stomp_chain], 0
    jmp     short .stop
.ceiling:
    push    ax
    push    bx
    mov     cx, [hero_x]
    add     cx, 8
    push    dx
    push    cx
    call    GetTile
    cmp     al, 1
    jb      .edge_hit
    cmp     al, 10
    jbe     .trigger
.edge_hit:
    pop     bx
    pop     ax
    jmp     short .ceiling_snap
.trigger:
    add     sp, 4
.ceiling_snap:
    and     dx, -16
    add     dx, 16
    add     dx, [hero_height]
    mov     [hero_y+1], dl
    push    ax
    push    bx
    call    HitBlock
.stop:
    mov     byte [hero_y], 0
    mov     word [hero_vy], 0
.done:
    pop     si
    pop     dx
    pop     cx
    pop     bx
    pop     ax
    ret

; UpdateCamera -- follows the hero's left coordinate after screen x=160.
; Input/output: none. Preserves registers.
UpdateCamera:
    push    ax
    mov     ax, [hero_x]
    sub     ax, 160
    cmp     ax, [camera_x]
    jle     .done
    cmp     ax, CAM_MAX
    jle     .save
    mov     ax, CAM_MAX
.save:
    mov     [camera_x], ax
.done:
    pop     ax
    ret

; BeginDeath(pit) -- freezes play and starts the appropriate animation.
; Preserves registers. Callee removes one word.
BeginDeath:
    push    bp
    mov     bp, sp
    mov     word [game_state], DYING
    mov     byte [sequence_ticks], 45
    mov     byte [death_hidden], 0
    mov     word [hero_vy], -1120
    cmp     word [bp+4], 0
    je      .done
    mov     word [hero_vy], 1024
.done:
    pop     bp
    ret     2

; CheckFlag -- tests the pole overlap and awards points for the feet row.
; Input/output: none. Preserves registers.
CheckFlag:
    push    ax
    push    bx
    mov     ax, [hero_x]
    cmp     ax, FLAG_X-13
    jl      .done
    cmp     ax, FLAG_X
    jg      .done
    xor     ax, ax
    mov     al, [hero_y+1]
    cmp     ax, 32
    jb      .done
    mov     bx, ax
    sub     bx, [hero_height]
    cmp     bx, 145
    jae     .done
    mov     bx, 100
    cmp     ax, 128
    jae     .award
    mov     bx, 400
    cmp     ax, 96
    jae     .award
    mov     bx, 800
    cmp     ax, 80
    jae     .award
    mov     bx, 2000
    cmp     ax, 64
    jae     .award
    mov     bx, 5000
.award:
    push    bx
    call    AddScore
    mov     bx, 160
    sub     bx, ax
    mov     [slide_distance], bx
    mov     word [hero_x], FLAG_X-8
    mov     word [game_state], WINNING
    mov     byte [sequence_ticks], 60
.done:
    pop     bx
    pop     ax
    ret

game_state      dw TITLE
menu_item       db 0
score           dd 0
coins           db 0
lives           db 3
seconds         dw 300
clock_frames    db 0
time_bonus      dw 0
camera_x        dw 0
sequence_ticks  db 0
death_hidden    db 0
slide_distance  dw 0

hero_x          dw 32
hero_frac       db 0
hero_y          dw 160*256
hero_vx         dw 0
hero_vy         dw 0
hero_height     dw 16
previous_feet   db 0
grounded        db 1
facing          db 1
hp              db 1
hurt_ticks      db 0
stomp_chain     db 0





