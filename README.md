# Cinder Courier

Cinder Courier is an original VGA platformer for the EL2003 assembly language project. The DOS executable is `MARIO.COM`. Its six source files assemble into one binary.

## Build and run

The supplied `nasm.exe` is a DOS executable. Run it inside DOSBox 0.74-3. The following commands assume the project and tools are in their original locations.

```text
mount c "C:\coal project"
c:
nasm.exe -O1 -f bin mario.asm -o MARIO.COM
mario
```

## Controls

| Key | Action |
|---|---|
| Left and Right | Walk and steer in the air |
| Left Shift | Run |
| Space | Jump. Hold for a higher jump. |
| Up and Down | Change the title selection |
| Enter | Select a menu item or return to the title from a result screen |
| P | Pause or resume |
| Esc | Return to the title from gameplay or exit from the title |
| F1 | Demo shortcut. Set the countdown to five seconds. |
| F2 | Demo shortcut. Set the coin counter to 99. |

## Code and memory

- `mario.asm` declares the shared constants, 8086 instruction mode, and COM entry layout.
- `platform.inc` sets up VGA, installs and restores the interrupt vectors, and polls input once per frame. DOS `INT 21h/4Ah` first shrinks the conventional memory block for the COM image. Function `48h` then allocates a separate 4,000-paragraph frame buffer. Exit releases that block after restoring the PIT, vectors, and text mode.
- `game.inc` contains the state jump table, hero physics, tile queries, camera, score, and life cycle.
- `actors.inc` handles enemy records, shell collisions, blocks, mushrooms, and coin pickup.
- `video.inc` clips all rectangular artwork to the frame buffer and uses the BIOS ROM font for text. One string copy transfers the finished frame to VGA. The drawing code sets the game world above the fixed black bottom strip.
- `level.inc` defines the original 64-by-12 tile map, working map space, and enemy spawn records.

The custom keyboard IRQ records held and newly pressed keys. The timer IRQ runs at about 30 Hz. It chains to the saved BIOS timer handler when accumulated PIT cycles overflow a 16-bit word. X combines a word of whole pixels with a fractional byte, and velocities use signed 8.8 fixed point. The 32-bit score uses two words and `ADD/ADC`.

## State sequence

The title selects Start or Exit. Playing updates the world. Paused displays the current frame with an overlay. Dying animates the hero and decrements lives. Life Lost resets the map, actors, camera and clock while preserving score and coins. The win sequence slides down the pole, walks toward the station and adds the time bonus. Enter returns from Level Complete or Game Over to the title. Exit restores the DOS environment.

## Team and submission details

| Name | Roll number | Modules and contributions |
|---|---|---|
| Reyan Naveed | 24F-0044 | plateform.inc & game.inc |
| M.Abdullah Khan | 24F-0038 | actors.inc & level.inc |
| Rida Imran | 23F-0051 | video.inc & mario.asm |

