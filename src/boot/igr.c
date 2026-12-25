/**
 * @file igr.c
 * @brief In-game reset payload generator.
 * @ingroup boot
 *
 * Upstream draft PR 341 wrote the SC64 AUX reboot value from the cheat engine.
 * That only works if the running game handles AUX reboot, which commercial
 * games do not. This payload instead jumps to the N64 reset vector so the
 * SummerCart64 can boot back into the menu.
 */

#include "igr.h"
#include "vr4300_asm.h"

/** L+R+Z+A+B+Start in the libultra OSContPad button bitmap. */
#define IGR_BUTTON_MASK (0xF030)

/**
 * Common libultra controller-1 button halfword in PIF RAM.
 * Some games use a different PIF command layout, so the combo may not be seen.
 */
#define PIF_RAM_BUTTONS_ADDR (0xBFC007C4)
#define N64_RESET_VECTOR (0xBFC00000)

void igr_append_payload(io32_t **engine_p) {
    io32_t *p = *engine_p;
    io32_t *start = p;

    /* 0: only handle interrupts */
    *p++ = I_MFC0(REG_K0, C0_REG_CAUSE);
    *p++ = I_ANDI(REG_K1, REG_K0, 0x7C);
    io32_t *bne_not_interrupt = p;
    *p++ = I_BNE(REG_K1, REG_ZERO, 0); /* patched later */
    *p++ = I_ANDI(REG_K1, REG_K0, 0x0100); /* delay: IP0 / MI interrupt */

    /* 4: require an RCP interrupt */
    io32_t *beq_no_ip0 = p;
    *p++ = I_BEQ(REG_K1, REG_ZERO, 0);
    *p++ = I_NOP();

    /* 6: require the VI interrupt specifically */
    *p++ = I_LUI(REG_K0, 0xA430);
    *p++ = I_LW(REG_K1, 0x0008, REG_K0);
    *p++ = I_ANDI(REG_K0, REG_K1, 0x0008);
    io32_t *beq_not_vi = p;
    *p++ = I_BEQ(REG_K0, REG_ZERO, 0);
    *p++ = I_NOP();

    /* 11: read controller 1 buttons and test the combo */
    *p++ = I_LUI(REG_K0, 0xBFC0);
    *p++ = I_LHU(REG_K1, 0x07C4, REG_K0);
    *p++ = I_ANDI(REG_K1, REG_K1, IGR_BUTTON_MASK);
    *p++ = I_ORI(REG_K0, REG_ZERO, IGR_BUTTON_MASK);
    io32_t *bne_no_combo = p;
    *p++ = I_BNE(REG_K1, REG_K0, 0);
    *p++ = I_NOP();

    /* 17: jump to the reset vector */
    *p++ = I_LUI(REG_K0, 0xBFC0);
    *p++ = I_JR(REG_K0);
    *p++ = I_NOP();

    io32_t *not_vi = p;

    /* Patch branches to the fall-through exit. Offset is relative to the delay slot. */
    int not_interrupt_off = (int) (not_vi - (bne_not_interrupt + 1));
    int no_ip0_off = (int) (not_vi - (beq_no_ip0 + 1));
    int not_vi_off = (int) (not_vi - (beq_not_vi + 1));
    int no_combo_off = (int) (not_vi - (bne_no_combo + 1));

    *bne_not_interrupt = I_BNE(REG_K1, REG_ZERO, not_interrupt_off);
    *beq_no_ip0 = I_BEQ(REG_K1, REG_ZERO, no_ip0_off);
    *beq_not_vi = I_BEQ(REG_K0, REG_ZERO, not_vi_off);
    *bne_no_combo = I_BNE(REG_K1, REG_K0, no_combo_off);

    (void) start;
    (void) PIF_RAM_BUTTONS_ADDR;
    (void) N64_RESET_VECTOR;
    *engine_p = p;
}
