/* In-game panel entry. Runs from the cheat-engine tail with EXL set.
 * k0/k1 are scratch. Every other register belongs to the game. */

    .set noreorder
    .set noat

    .section .text.entry
    .global panel_entry
panel_entry:
    lui     $k0, %hi(panel_magic)
    lw      $k1, %lo(panel_magic)($k0)
    lui     $k0, 0x504E
    ori     $k0, $k0, 0x4C31
    bne     $k1, $k0, panel_return_game
    nop

    /* Fast path: panel closed and combo not held. */
    lui     $k0, %hi(panel_open)
    lw      $k1, %lo(panel_open)($k0)
    bnez    $k1, panel_save
    nop

    lui     $k0, 0xBFC0
    lhu     $k1, 0x07C4($k0)
    andi    $k1, $k1, 0x3030          /* L+R+Z+Start */
    ori     $k0, $zero, 0x3030
    bne     $k1, $k0, panel_return_game
    nop

panel_save:
    lui     $k0, %hi(panel_save_area)
    addiu   $k0, $k0, %lo(panel_save_area)
    sd      $at, 0x00($k0)
    sd      $v0, 0x08($k0)
    sd      $v1, 0x10($k0)
    sd      $a0, 0x18($k0)
    sd      $a1, 0x20($k0)
    sd      $a2, 0x28($k0)
    sd      $a3, 0x30($k0)
    sd      $t0, 0x38($k0)
    sd      $t1, 0x40($k0)
    sd      $t2, 0x48($k0)
    sd      $t3, 0x50($k0)
    sd      $t4, 0x58($k0)
    sd      $t5, 0x60($k0)
    sd      $t6, 0x68($k0)
    sd      $t7, 0x70($k0)
    sd      $t8, 0x78($k0)
    sd      $t9, 0x80($k0)
    sd      $s0, 0x88($k0)
    sd      $s1, 0x90($k0)
    sd      $s2, 0x98($k0)
    sd      $s3, 0xA0($k0)
    sd      $s4, 0xA8($k0)
    sd      $s5, 0xB0($k0)
    sd      $s6, 0xB8($k0)
    sd      $s7, 0xC0($k0)
    sd      $gp, 0xC8($k0)
    sd      $sp, 0xD0($k0)
    sd      $fp, 0xD8($k0)
    sd      $ra, 0xE0($k0)
    mflo    $k1
    sd      $k1, 0xE8($k0)
    mfhi    $k1
    sd      $k1, 0xF0($k0)

    lui     $sp, %hi(panel_stack_top - 32)
    addiu   $sp, $sp, %lo(panel_stack_top - 32)
    jal     panel_tick
    nop

    /* panel_tick returns 1 to resume, 2 to exit to menu. */
    ori     $k1, $zero, 2
    beq     $v0, $k1, panel_exit_menu
    nop

    lui     $k0, %hi(panel_save_area)
    addiu   $k0, $k0, %lo(panel_save_area)
    ld      $k1, 0xE8($k0)
    mtlo    $k1
    ld      $k1, 0xF0($k0)
    mthi    $k1
    ld      $at, 0x00($k0)
    ld      $v0, 0x08($k0)
    ld      $v1, 0x10($k0)
    ld      $a0, 0x18($k0)
    ld      $a1, 0x20($k0)
    ld      $a2, 0x28($k0)
    ld      $a3, 0x30($k0)
    ld      $t0, 0x38($k0)
    ld      $t1, 0x40($k0)
    ld      $t2, 0x48($k0)
    ld      $t3, 0x50($k0)
    ld      $t4, 0x58($k0)
    ld      $t5, 0x60($k0)
    ld      $t6, 0x68($k0)
    ld      $t7, 0x70($k0)
    ld      $t8, 0x78($k0)
    ld      $t9, 0x80($k0)
    ld      $s0, 0x88($k0)
    ld      $s1, 0x90($k0)
    ld      $s2, 0x98($k0)
    ld      $s3, 0xA0($k0)
    ld      $s4, 0xA8($k0)
    ld      $s5, 0xB0($k0)
    ld      $s6, 0xB8($k0)
    ld      $s7, 0xC0($k0)
    ld      $gp, 0xC8($k0)
    ld      $sp, 0xD0($k0)
    ld      $fp, 0xD8($k0)
    ld      $ra, 0xE0($k0)

panel_return_game:
    lui     $k0, 0x807C
    lw      $k0, 0x4F20($k0)
    bnez    $k0, 1f
    nop
    lui     $k0, 0x8000
    ori     $k0, $k0, 0x0120
1:  jr      $k0
    nop

panel_exit_menu:
    lui     $k0, 0xBFC0
    jr      $k0
    nop

    .section .data
    .balign 8
    .global panel_magic
panel_magic:
    .word 0
    .global panel_open
panel_open:
    .word 0
    .global panel_cheats_enabled
panel_cheats_enabled:
    .word 1
    .global panel_cheats_available
panel_cheats_available:
    .word 0

    .balign 8
panel_save_area:
    .space 256
    .balign 16
panel_stack:
    .space 4096
    .global panel_stack_top
panel_stack_top:
