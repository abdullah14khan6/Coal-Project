; Cinder Courier - DOS real-mode entry point and shared constants.
bits 16
cpu 8086
org 100h

WIDTH       equ 64
WORLD_W     equ WIDTH*16
MAP_ROWS    equ 12
MAP_BYTES   equ WIDTH*MAP_ROWS
CAM_MAX     equ WORLD_W-320
FRAME_WORDS equ 32000
PIT_DIV     equ 39773                    ; 1,193,182 Hz / roughly 30
FLAG_COL    equ 59
FLAG_X      equ FLAG_COL*16+7

TITLE       equ 0
PLAYING     equ 2
PAUSED      equ 4
DYING       equ 6
LIFE_LOST   equ 8
WINNING     equ 10
COMPLETE    equ 12
GAME_OVER   equ 14
EXIT_GAME   equ 16

KEY_ESC     equ 01h
KEY_ENTER   equ 1Ch
KEY_PAUSE   equ 19h
KEY_SHIFT   equ 2Ah
KEY_SPACE   equ 39h
KEY_UP      equ 48h
KEY_LEFT    equ 4Bh
KEY_RIGHT   equ 4Dh
KEY_DOWN    equ 50h

; Advance a nonnegative world X split into a word and a fractional byte.
; AX is a signed 8.8 velocity and is scratch. Clobbers flags.
%macro advance_x 2
    add     [%2], al
    mov     al, ah
    cbw
    adc     [%1], ax
%endmacro

; Call a near procedure with word arguments in conventional order.
; 8086 has no PUSH immediate, so use a stack slot while preserving AX.
%macro arg 1
    mov     [cs:arg_scratch], ax
    mov     ax, %1
    push    ax
    mov     ax, [cs:arg_scratch]
%endmacro

jmp start
arg_scratch dw 0
%include "platform.inc"
%include "game.inc"
%include "actors.inc"
%include "video.inc"
%include "level.inc"

align 2
stack_bottom: times 1024 db 0
stack_top:
image_end:

