/* Position-independent helper for the in-game hook.
 *
 * hook_survive runs from the IPL3 patcher after the game image is in RDRAM.
 * It redirects the usual libultra stores that install the exception preamble
 * at 0x80000180 so those stores land at 0x80000120 instead. The hook jump at
 * 0x80000180 then survives even if the COP0 watch exception does not fire.
 *
 * hook_runtime runs on every hooked exception. It records that the hook ran,
 * optionally flashes a marker, and returns to the relocated game handler.
 */

    .set noreorder
    .set noat

    .equ STATUS, 0x807C4F00

    .section .text
    .global hook_survive_start
    .global hook_survive_end
    .global hook_runtime_start

hook_survive_start:
    /* IPL3 leaves boot arguments in s-registers. Keep them intact. */
    lui     $k0, 0x807C
    ori     $k0, $k0, 0x4E00
    sw      $ra, 0($k0)
    sw      $s0, 4($k0)
    sw      $s1, 8($k0)
    sw      $s2, 12($k0)
    sw      $s3, 16($k0)
    sw      $s4, 20($k0)
    sw      $s5, 24($k0)
    sw      $s6, 28($k0)
    sw      $s7, 32($k0)

    lui     $s0, 0x807C
    ori     $s0, $s0, 0x4F00
    sw      $zero, 0x04($s0)
    sw      $zero, 0x08($s0)
    sw      $zero, 0x0C($s0)
    sw      $zero, 0x10($s0)

    lui     $t2, 0x8000
    ori     $t2, $t2, 0x0400
    lui     $t3, 0x8010

store_loop:
    beq     $t2, $t3, preamble_scan
    nop
    lw      $t4, 0($t2)
    srl     $t5, $t4, 26
    ori     $t6, $zero, 0x2B          /* sw */
    bne     $t5, $t6, store_next
    andi    $t5, $t4, 0xFFFF
    ori     $t6, $zero, 0x0180
    bne     $t5, $t6, store_next
    nop

    srl     $s1, $t4, 21
    andi    $s1, $s1, 0x1F            /* base register */
    move    $s2, $zero                /* found mask */
    move    $s3, $zero                /* address of 0x184 */
    move    $s4, $zero
    move    $s5, $zero
    ori     $t9, $zero, 1

pair_loop:
    slti    $t6, $t9, 17
    beq     $t6, $zero, pair_done
    nop
    sll     $t6, $t9, 2
    addu    $t6, $t2, $t6
    lw      $t4, 0($t6)
    srl     $t5, $t4, 26
    ori     $t7, $zero, 0x2B
    bne     $t5, $t7, pair_next
    nop
    srl     $t5, $t4, 21
    andi    $t5, $t5, 0x1F
    bne     $t5, $s1, pair_next
    andi    $t5, $t4, 0xFFFF
    ori     $t7, $zero, 0x0184
    beq     $t5, $t7, pair_184
    ori     $t7, $zero, 0x0188
    beq     $t5, $t7, pair_188
    ori     $t7, $zero, 0x018C
    bne     $t5, $t7, pair_next
    nop
    ori     $s2, $s2, 0x4
    b       pair_next
    move    $s5, $t6
pair_184:
    ori     $s2, $s2, 0x1
    b       pair_next
    move    $s3, $t6
pair_188:
    ori     $s2, $s2, 0x2
    move    $s4, $t6
pair_next:
    b       pair_loop
    addiu   $t9, $t9, 1

pair_done:
    ori     $t6, $zero, 0x7
    bne     $s2, $t6, store_next
    nop

    /* Rewrite the four stores so the preamble lands at 0x80000120. */
    lw      $t4, 0($t2)
    addiu   $t4, $t4, -0x60
    sw      $t4, 0($t2)
    lw      $t4, 0($s3)
    addiu   $t4, $t4, -0x60
    sw      $t4, 0($s3)
    lw      $t4, 0($s4)
    addiu   $t4, $t4, -0x60
    sw      $t4, 0($s4)
    lw      $t4, 0($s5)
    addiu   $t4, $t4, -0x60
    sw      $t4, 0($s5)

    cache   0x15, 0($t2)              /* hit writeback invalidate d */
    cache   0x10, 0($t2)              /* hit invalidate i */
    lw      $t4, 0x0C($s0)
    addiu   $t4, $t4, 1
    sw      $t4, 0x0C($s0)

store_next:
    b       store_loop
    addiu   $t2, $t2, 4

preamble_scan:
    /* If no store group was redirected, patch a unique libultra preamble
     * so the copied vector still jumps to the engine. */
    lw      $t4, 0x0C($s0)
    bne     $t4, $zero, survive_done
    nop

    lui     $t2, 0x8000
    ori     $t2, $t2, 0x0400
    move    $s6, $zero                /* match count */
    move    $s7, $zero                /* match address */

preamble_loop:
    beq     $t2, $t3, preamble_done
    nop
    lw      $t4, 0($t2)
    srl     $t5, $t4, 16
    ori     $t6, $zero, 0x3C1A        /* lui k0, imm */
    bne     $t5, $t6, preamble_next
    nop
    lw      $t5, 4($t2)
    srl     $t6, $t5, 16
    ori     $t7, $zero, 0x275A        /* addiu k0, k0, imm */
    beq     $t6, $t7, preamble_second_ok
    ori     $t7, $zero, 0x375A        /* ori k0, k0, imm */
    bne     $t6, $t7, preamble_next
    nop
preamble_second_ok:
    lw      $t6, 8($t2)
    lui     $t7, 0x0340
    ori     $t7, $t7, 0x0008          /* jr k0 */
    bne     $t6, $t7, preamble_next
    nop
    lw      $t6, 12($t2)
    bne     $t6, $zero, preamble_next
    nop

    /* Reconstruct the original exception address. */
    andi    $t6, $t4, 0xFFFF
    sll     $t6, $t6, 16
    andi    $t7, $t5, 0xFFFF
    srl     $t8, $t5, 16
    ori     $t9, $zero, 0x275A
    bne     $t8, $t9, preamble_ori
    nop
    sll     $t7, $t7, 16
    sra     $t7, $t7, 16
    b       preamble_target
    addu    $t6, $t6, $t7
preamble_ori:
    or      $t6, $t6, $t7
preamble_target:
    lui     $t7, 0x8000
    sltu    $t8, $t6, $t7
    bne     $t8, $zero, preamble_next
    nop
    lui     $t7, 0x8080
    sltu    $t8, $t6, $t7
    beq     $t8, $zero, preamble_next
    nop
    addiu   $s6, $s6, 1
    move    $s7, $t2
    sw      $t6, 0x08($s0)

preamble_next:
    b       preamble_loop
    addiu   $t2, $t2, 4

preamble_done:
    sw      $s6, 0x10($s0)
    ori     $t4, $zero, 1
    bne     $s6, $t4, survive_done
    nop

    /* Patch the unique preamble to jump to the engine. */
    lw      $t4, 0x00($s0)            /* engine address */
    srl     $t5, $t4, 16
    lui     $t6, 0x3C1A
    or      $t5, $t6, $t5
    sw      $t5, 0($s7)
    andi    $t5, $t4, 0xFFFF
    lui     $t6, 0x375A
    or      $t5, $t6, $t5
    sw      $t5, 4($s7)
    lui     $t5, 0x0340
    ori     $t5, $t5, 0x0008
    sw      $t5, 8($s7)
    sw      $zero, 12($s7)
    cache   0x15, 0($s7)
    cache   0x10, 0($s7)
    ori     $t4, $zero, 1
    sw      $t4, 0x04($s0)

survive_done:
    lui     $k0, 0x807C
    ori     $k0, $k0, 0x4E00
    lw      $ra, 0($k0)
    lw      $s0, 4($k0)
    lw      $s1, 8($k0)
    lw      $s2, 12($k0)
    lw      $s3, 16($k0)
    lw      $s4, 20($k0)
    lw      $s5, 24($k0)
    lw      $s6, 28($k0)
    lw      $s7, 32($k0)
    jr      $ra
    nop

    .balign 16
hook_runtime_start:
    lui     $k0, 0x807C
    ori     $k0, $k0, 0x4F00
    lw      $k1, 0x14($k0)
    addiu   $k1, $k1, 1
    sw      $k1, 0x14($k0)

    /* Re-arm the exception jump if the game restored its own vector.
     * Only k0/k1 are safe here; the interrupted game owns the other registers. */
    lui     $k0, 0x807C
    ori     $k0, $k0, 0x4F00
    lw      $k1, 0x00($k0)
    beq     $k1, $zero, runtime_marker
    nop
    srl     $k1, $k1, 2
    lui     $k0, 0x0800
    or      $k1, $k1, $k0
    lui     $k0, 0x8000
    lw      $k0, 0x0180($k0)
    beq     $k0, $k1, runtime_marker
    nop
    lui     $k0, 0x8000
    sw      $k1, 0x0180($k0)
    sw      $zero, 0x0184($k0)
    lui     $k0, 0x807C
    ori     $k0, $k0, 0x4F00
    ori     $k1, $zero, 3
    sw      $k1, 0x20($k0)            /* method 3: runtime re-arm */

runtime_marker:
    lui     $k0, 0x807C
    ori     $k0, $k0, 0x4F00
    lw      $k1, 0x18($k0)
    beq     $k1, $zero, runtime_exit
    nop

    /* Paint into whatever VI_ORIGIN points at. 4x4 at 320, 8x8 at 640. */
    lui     $k1, 0xA440
    lw      $k1, 0x0004($k1)
    beq     $k1, $zero, runtime_exit
    nop
    lui     $k0, 0xA000
    or      $k1, $k1, $k0
    lui     $k0, 0xA440
    lw      $k0, 0x0008($k0)          /* VI_WIDTH */
    slti    $k0, $k0, 400
    bne     $k0, $zero, runtime_color
    ori     $k0, $zero, 4
    ori     $k0, $zero, 8
runtime_color:
    /* k0 = block size, k1 = framebuffer. Save them in the status scratch. */
    lui     $at, 0x807C
    ori     $at, $at, 0x4F00
    sw      $k0, 0x24($at)
    sw      $k1, 0x28($at)
    lw      $k0, 0x1C($at)
    bne     $k0, $zero, runtime_combo_color
    nop
    ori     $k0, $zero, 0xF801
    b       runtime_paint
    nop
runtime_combo_color:
    ori     $k0, $zero, 0xFFE0
runtime_paint:
    /* Paint a square using the saved origin. Width step comes from VI_WIDTH. */
    lui     $at, 0x807C
    ori     $at, $at, 0x4F00
    lw      $k1, 0x28($at)
    lui     $at, 0xA440
    lw      $at, 0x0008($at)
    sll     $at, $at, 1               /* bytes per row */
    /* first row */
    sh      $k0, 0($k1)
    sh      $k0, 2($k1)
    sh      $k0, 4($k1)
    sh      $k0, 6($k1)
    addu    $k1, $k1, $at
    sh      $k0, 0($k1)
    sh      $k0, 2($k1)
    sh      $k0, 4($k1)
    sh      $k0, 6($k1)
    addu    $k1, $k1, $at
    sh      $k0, 0($k1)
    sh      $k0, 2($k1)
    sh      $k0, 4($k1)
    sh      $k0, 6($k1)
    addu    $k1, $k1, $at
    sh      $k0, 0($k1)
    sh      $k0, 2($k1)
    sh      $k0, 4($k1)
    sh      $k0, 6($k1)
    lui     $at, 0x807C
    ori     $at, $at, 0x4F00
    lw      $k1, 0x24($at)
    slti    $k1, $k1, 8
    bne     $k1, $zero, runtime_exit
    nop
    /* 640-wide: four more rows and four more pixels. */
    lw      $k1, 0x28($at)
    lui     $at, 0xA440
    lw      $at, 0x0008($at)
    sll     $at, $at, 1
    addu    $k1, $k1, $at
    addu    $k1, $k1, $at
    addu    $k1, $k1, $at
    addu    $k1, $k1, $at
    sh      $k0, 0($k1)
    sh      $k0, 2($k1)
    sh      $k0, 4($k1)
    sh      $k0, 6($k1)
    sh      $k0, 8($k1)
    sh      $k0, 10($k1)
    sh      $k0, 12($k1)
    sh      $k0, 14($k1)

runtime_exit:
    lui     $k0, 0x807C
    ori     $k0, $k0, 0x4F00
    lw      $k1, 0x04($k0)
    beq     $k1, $zero, runtime_relocated
    nop
    lw      $k0, 0x08($k0)
    jr      $k0
    nop
runtime_relocated:
    lui     $k0, 0x8000
    ori     $k0, $k0, 0x0120
    jr      $k0
    nop

hook_survive_end:
