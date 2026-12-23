/**
 * \file borg-magic-play.c
 * \brief Cast spells just to learn the spell.
 *
 * Copyright (c) 1997 Ben Harrison, James E. Wilson, Robert A. Koeneke
 * Copyright (c) 2007-9 Andi Sidwell, Chris Carr, Ed Graham, Erik Osheim
 *
 * This work is free software; you can redistribute it and/or modify it
 * under the terms of either:
 *
 * a) the GNU General Public License as published by the Free Software
 *    Foundation, version 2, or
 *
 * b) the "Angband License":
 *    This software may be copied and distributed for educational, research,
 *    and not for profit purposes provided that this copyright and statement
 *    are included in all such copies.  Other copyrights may also apply.
 */

#include "borg-magic-play.h"

#ifdef ALLOW_BORG

#include "../effects.h"
#include "../effect-handler.h"
#include "../player-spell.h"
#include "../ui-menu.h"

#include "borg.h"
#include "borg-cave-view.h"
#include "borg-cave.h"
#include "borg-io.h"
#include "borg-item-id.h"
#include "borg-item-enchant.h"
#include "borg-item-use.h"
#include "borg-magic.h"
#include "borg-trait.h"

static int borg_identify_target(void)
{
    int target = -1;

    for (int i = 0; i < QUIVER_END; i++) {
        borg_item *item = &borg_items[i];

        if (!item->iqty || !borg_item_note_needs_id(item))
            continue;

        if (target < 0 || item->value > borg_items[target].value)
            target = i;
    }

    return target;
}

static int borg_brand_ammo_target(void)
{
    int target = -1;

    for (int i = QUIVER_START; i < QUIVER_END; i++) {
        borg_item *item = &borg_items[i];

        if (item->iqty >= 20 && item->ident
            && item->tval == borg.trait[BI_AMMO_TVAL]
            && item->ego_idx == 0 && item->art_idx == 0) {
            if (target < 0 || item->to_h > borg_items[target].to_h)
                target = i;
        }
    }

    return target;
}

static bool borg_is_armor(const borg_item *item)
{
    return item->iqty && item->ident && !item->cursed
        && (item->tval == TV_BOOTS || item->tval == TV_GLOVES
            || item->tval == TV_CLOAK || item->tval == TV_CROWN
            || item->tval == TV_HELM || item->tval == TV_SHIELD
            || item->tval == TV_SOFT_ARMOR
            || item->tval == TV_HARD_ARMOR
            || item->tval == TV_DRAG_ARMOR);
}

static bool borg_is_weapon(const borg_item *item)
{
    return item->iqty && item->ident && !item->cursed
        && (item->tval == TV_BOW || item->tval == TV_DIGGING
            || item->tval == TV_HAFTED || item->tval == TV_POLEARM
            || item->tval == TV_SWORD);
}

static int borg_enchant_target(int spell_num)
{
    const struct class_spell *cspell = spell_by_index(player, spell_num);
    bool armor = false;
    bool weapon = false;
    bool to_hit = false;
    bool to_dam = false;
    int enchant_effects = 0;
    const struct effect *eff;

    for (eff = cspell->effect; eff != NULL; eff = eff->next) {
        if (eff->index != EF_ENCHANT)
            continue;

        enchant_effects++;
        if (eff->subtype & ENCH_TOAC)
            armor = true;
        if (eff->subtype & ENCH_TOHIT) {
            weapon = true;
            to_hit = true;
        }
        if (eff->subtype & ENCH_TODAM) {
            weapon = true;
            to_dam = true;
        }
    }

    /* The probe currently answers one item prompt per spell. */
    if (enchant_effects != 1 || armor == weapon)
        return -1;

    if (armor) {
        bool can_enchant = borg_spell_okay_fail(ENCHANT_ARMOUR, 65)
            || borg.trait[BI_AENCH_SARM] >= 1;
        int limit = borg_enchant_bonus_limit(can_enchant, false);
        int target = -1;
        int target_bonus = 999;

        for (int i = 0; i < QUIVER_START; i++) {
            borg_item *item = &borg_items[i];

            if (!borg_is_armor(item) || item->to_a >= limit)
                continue;

            if (target < 0 || item->to_a < target_bonus) {
                target = i;
                target_bonus = item->to_a;
            }
        }

        return target;
    } else {
        bool can_enchant = borg_spell_okay_fail(ENCHANT_WEAPON, 65)
            || borg.trait[BI_AENCH_SWEP] >= 1;
        int limit = borg_enchant_bonus_limit(can_enchant, false);
        int target = -1;
        int target_bonus = 999;

        for (int i = 0; i < QUIVER_START; i++) {
            borg_item *item = &borg_items[i];
            int bonus;
            bool needs_enchant = false;

            if (!borg_is_weapon(item) || item->tval == TV_DIGGING)
                continue;

            bonus = 0;
            if (to_hit && item->to_h < limit) {
                bonus += item->to_h;
                needs_enchant = true;
            }
            if (to_dam && item->to_d < limit) {
                bonus += item->to_d;
                needs_enchant = true;
            }
            if (!needs_enchant)
                continue;

            if (target < 0 || bonus < target_bonus) {
                target = i;
                target_bonus = bonus;
            }
        }

        if (target >= 0)
            return target;

        /* Match the normal enchant action's requirements for quiver ammo. */
        if (borg.trait[BI_AMMO_POWER] < 3
            || (!borg_items[INVEN_BOW].art_idx
                && !borg_items[INVEN_BOW].ego_idx))
            return -1;

        limit = borg_enchant_bonus_limit(can_enchant, true);
        for (int i = QUIVER_START; i < QUIVER_END; i++) {
            borg_item *item = &borg_items[i];
            int bonus;
            bool needs_enchant = false;

            if (item->iqty < 5 || !item->ident
                || item->tval != borg.trait[BI_AMMO_TVAL]
                || item->ego_idx || item->art_idx)
                continue;

            bonus = 0;
            if (to_hit && item->to_h < limit) {
                bonus += item->to_h;
                needs_enchant = true;
            }
            if (to_dam && item->to_d < limit) {
                bonus += item->to_d;
                needs_enchant = true;
            }
            if (!needs_enchant)
                continue;

            if (target < 0 || bonus < target_bonus) {
                target = i;
                target_bonus = bonus;
            }
        }

        return target;
    }
}

static bool borg_probe_enchant(int spell_num)
{
    return borg_enchant_target(spell_num) >= 0;
}

static bool borg_probe_brand_ammo(void)
{
    return borg_brand_ammo_target() >= 0;
}

/* Check if a spell can be cast just to test it */
static bool borg_can_play_spell(borg_magic *as, int spell_num)
{
    /* The probe does not select targets for aimed spells. */
    if (as->target == BORG_SPELL_TARGET_AIM || as->effect_index == EF_RANDOM
        || as->effect_index == EF_TELEPORT_TO)
        return false;

    /* There are some spells not worth testing */
    /* they can just be used when the borg is ready to use it. */
    switch (as->spell_enum) {
    case LIGHTNING_STRIKE:
    case TAP_UNLIFE:
    case TAP_MAGICAL_ENERGY:
    case REMOVE_CURSE:
    case TREMOR:
    case WORD_OF_DESTRUCTION:
    case GRONDS_BLOW:
    case DECOY:
    case GLYPH_OF_WARDING:
    case BRAND_WEAPON:
    case TRAP_SAFETY:
    case STAIR_CREATION:
    case SINGLE_COMBAT:
    case VAMPIRE_STRIKE:
    case COMMAND:
    case CURSE:
    case FORCEFUL_BLOW:
    case MAIM_FOE:
    return false;
    default:
        break;
    }

    if (as->effect_index == EF_BRAND_BOLTS)
        return false; // !FIX !TODO check for a bolt
    if (as->effect_index == EF_CREATE_ARROWS)
        return false; // !FIX !TODO check for a staff
    if (as->target == BORG_SPELL_TARGET_BRAND_AMMO)
        return borg_probe_brand_ammo();
    if (as->target == BORG_SPELL_TARGET_ENCHANT_ARMOUR
        || as->target == BORG_SPELL_TARGET_ENCHANT_WEAPON)
        return borg_probe_enchant(spell_num);
    if (as->target == BORG_SPELL_TARGET_IDENTIFY)
        return borg_identify_target() >= 0;
    if (as->target == BORG_SPELL_TARGET_RECHARGE)
        return borg_recharge_target() >= 0;
    return true;
}

/*
 * Study and/or Test spells/prayers
 */
bool borg_play_magic(bool bored)
{
    int r, b_r = -1;
    int spell_num, b_spell_num = -1;

    /* Must use magic or prayers */
    if (!borg_can_cast())
        return false;

    /* Blind/confused */
    if (borg.trait[BI_ISBLIND] || borg.trait[BI_ISCONFUSED])
        return false;

    /* Dark */
    if (!borg.trait[BI_LIGHT])
        return false;
    if (borg_grids[borg.c.y][borg.c.x].info == BORG_DARK)
        return false;

    /* loop through spells backward */
    for (spell_num = player->class->magic.total_spells - 1; spell_num >= 0;
         spell_num--) {
        borg_magic *as = &borg_magics[spell_num];

        /* Look for the book in inventory*/
        if (borg.book_idx[as->book] < 0)
            continue;

        /* Require "learnable" status */
        if (as->status != BORG_MAGIC_OKAY)
            continue;

        /* Obtain "rating" */
        r = as->rating;

        /* Skip "boring" spells/prayers */
        if (!bored && (r <= 50))
            continue;

        /* Skip "icky" spells/prayers */
        if (r <= 0)
            continue;

        /* Skip "worse" spells/prayers */
        if (r <= b_r)
            continue;

        /* Track it */
        b_r         = r;
        b_spell_num = spell_num;
    }

    /* Study */
    if (borg.trait[BI_ISSTUDY] && (b_r > 0) && (b_spell_num >= 0)) {
        borg_magic *as = &borg_magics[b_spell_num];

        /* Debugging Info */
        borg_note(format("# Studying spell/prayer %s.", as->name));

        /* Learn the spell */
        borg_keypress('G');

        /* Specify the book */
        borg_keypress(all_letters_nohjkl[borg.book_idx[as->book]]);

        /* Specify the spell  */
        if (player_has(player, PF_CHOOSE_SPELLS)) {
            /* Specify the spell */
            borg_keypress(all_letters_nohjkl[as->book_offset]);
        }

        /* Success */
        return true;
    }

    /* Only in town */
    if (borg.trait[BI_CDEPTH] && !borg.munchkin_mode)
        return false;

    /* Only when bored */
    if (!bored)
        return false;

    /* Check each spell (backwards) */
    for (spell_num = player->class->magic.total_spells - 1; spell_num >= 0;
         spell_num--) {
        borg_magic *as = &borg_magics[spell_num];

        /* No such book */
        if (borg.book_idx[as->book] < 0)
            continue;

        /* Only try "untried" spells/prayers */
        if (as->status != BORG_MAGIC_TEST)
            continue;

        /* Spells without Borg support have no enum to pass to borg_spell(). */
        if (as->spell_enum == NO_SPELL)
            continue;

        /* some spells can't be "played with" in town */
        if (!borg_can_play_spell(as, spell_num))
            continue;

        /* Some spells should not be tested in munchkin mode */
        if (borg.munchkin_mode) {
            /* Mage types */
            if (player_has(player, PF_CHOOSE_SPELLS)
                && as->spell_enum == MAGIC_MISSILE)
                continue;

            /* Priest type */
            if (!player_has(player, PF_CHOOSE_SPELLS)
                && as->spell_enum == BLESS)
                continue;
        }

        /* Avoid repeating failed probes unless the live failure rate improves. */
        int fail_rate = spell_chance(spell_num);
        if (fail_rate > 15
            || (as->probe_fail_rate < 100
                && fail_rate + 5 > as->probe_fail_rate))
            continue;

        /* Note */
        borg_note("# Testing untried spell/prayer");

        /* Use spell or prayer */
        if (borg_spell_by_index(spell_num)) {
            as->probe_fail_rate = fail_rate;

            /* Allow spells that require selection of a monster type */
            if (as->target == BORG_SPELL_TARGET_MONSTER_TYPE) {
                /* Target Maggot */
                borg_keypress('h');
            } else if (as->target == BORG_SPELL_TARGET_IDENTIFY) {
                int target = borg_identify_target();

                if (target >= 0) {
                    borg_item *item = &borg_items[target];

                    borg_note(format("# Identifying %s.", item->desc));
                    if (target >= INVEN_WIELD && target < QUIVER_START) {
                        borg_keypress('/');
                        borg_keypress(
                            all_letters_nohjkl[target - INVEN_WIELD]);
                    } else if (target >= QUIVER_START) {
                        borg_keypress('|');
                        borg_keypress(I2D(target - QUIVER_START));
                    } else {
                        borg_keypress(all_letters_nohjkl[target]);
                    }
                }
            } else if (as->target == BORG_SPELL_TARGET_RECHARGE) {
                int target = borg_recharge_target();

                if (target >= 0) {
                    borg_item *item = &borg_items[target];

                    borg_note(format("Recharging %s with current charge of %d",
                        item->desc, item->pval));
                    borg_keypress(all_letters_nohjkl[target]);
                }
            } else if (as->target == BORG_SPELL_TARGET_BRAND_AMMO) {
                int target = borg_brand_ammo_target();

                if (target >= 0) {
                    borg_keypress('|');
                    borg_keypress(I2D(target - QUIVER_START));
                }
            } else if (as->target == BORG_SPELL_TARGET_ENCHANT_ARMOUR
                || as->target == BORG_SPELL_TARGET_ENCHANT_WEAPON) {
                int target = borg_enchant_target(spell_num);

                if (target >= 0) {
                    const struct class_spell *cspell
                        = spell_by_index(player, spell_num);
                    bool armor = false;
                    const struct effect *eff = cspell->effect;

                    while (eff != NULL) {
                        if (eff->index == EF_ENCHANT
                            && eff->subtype == ENCH_TOAC) {
                            armor = true;
                            break;
                        }
                        eff = eff->next;
                    }

                    if (armor)
                        borg_pick_armor(target);
                    else
                        borg_pick_weapon(target);
                }
            }

            /* Success */
            return true;
        }
    }

    /* Nope */
    return false;
}

#endif
