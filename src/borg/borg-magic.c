/**
 * \file  borg-magic.c
 * \brief The basic magic definitions and routines to cast spells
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

#include "borg-magic.h"

#ifdef ALLOW_BORG

#include "../effect-handler.h"
#include "../effects.h"
#include "../player-spell.h"
#include "../player-timed.h"
#include "../project.h"
#include "../trap.h"
#include "../ui-menu.h"

#include "borg.h"
#include "borg-cave.h"
#include "borg-cave-view.h"
#include "borg-init.h"
#include "borg-io.h"
#include "borg-trait.h"

/*
 * Spell info - individualized for class by spell number
*/

borg_magic *borg_magics = NULL;


static borg_spell_rating borg_spell_ratings_MAGE[] =
{
    { "Magic Missile", 95, MAGIC_MISSILE },
    { "Light Room", 65, LIGHT_ROOM },
    { "Phase Door", 95, PHASE_DOOR },
    { "Fire Ball", 75, FIRE_BALL },
    { "Recharging", 65, RECHARGING },
    { "Identify Rune", 95, IDENTIFY_RUNE },
    { "Treasure Detection", 5, TREASURE_DETECTION }, /* borg never uses this */
    { "Frost Bolt", 75, FROST_BOLT },
    { "Disable Traps, Destroy Doors", 95, DISABLE_TRAPS_DESTROY_DOORS },
    { "Teleport Self", 95, TELEPORT_SELF },
    { "Teleport Other", 75, TELEPORT_OTHER },
    { "Resist Cold", 85, RESIST_COLD_SPELL },
    { "Resist Fire", 85, RESIST_FIRE_SPELL },
    { "Shield", 85, SHIELD_SPELL },
    { "Door Creation", 65, DOOR_CREATION },
    { "Teleport Level", 65, TELEPORT_LEVEL },
    { "Detection", 95, DETECTION },
    { "Shock Wave", 85, SHOCK_WAVE },
    { "Explosion", 85, EXPLOSION },
    { "Banishment", 75, BANISHMENT },
    { "Mass Banishment", 65, MASS_BANISHMENT },
    { "Mana Storm", 75, MANA_STORM },
    { "Lightning Bolt", 85, LIGHTNING_BOLT },
    { "Fire Bolt", 85, FIRE_BOLT },
    { "Acid Bolt", 85, ACID_BOLT },
    { "Frost Ball", 80, FROST_BALL },
    { "Acid Ball", 80, ACID_BALL },
    { "Cloud Kill", 75, CLOUD_KILL }
};
static borg_spell_rating borg_spell_ratings_SHARED_FALLBACK[] =
{
    { "Minor Healing", 65, MINOR_HEALING },
    { "Remove Hunger", 85, REMOVE_HUNGER },
    { "Stinking Cloud", 95, STINKING_CLOUD },
    { "Slow Monster", 65, SLOW_MONSTER },
    { "Cure Poison", 55, CURE_POISON },
    { "Resist Poison", 60, RESIST_POISON },
    { "Turn Stone to Mud", 80, TURN_STONE_TO_MUD },
    { "Sense Surroundings", 80, SENSE_SURROUNDINGS },
    { "Meteor Swarm", 90, METEOR_SWARM },
    { "Rift", 90, RIFT },
    { "Ice Storm", 85, ICE_STORM }
};

static borg_spell_rating borg_spell_ratings_PRIEST[] =
{
    { "Call Light", 65, CALL_LIGHT },
    { "Detect Evil", 85, DETECT_EVIL },
    { "Cure Serious Wounds", 65, CURE_SERIOUS_WOUNDS },
    { "Cure Critical Wounds", 75, CURE_CRITICAL_WOUNDS },
    { "Cure Mortal Wounds", 85, CURE_MORTAL_WOUNDS },
    { "Bless", 85, BLESS },
    { "Sense Invisible", 75, SENSE_INVISIBLE },
    { "Heroism", 75, HEROISM },
    { "Orb of Draining", 95, ORB_OF_DRAINING },
    { "Spear of Light", 75, SPEAR_OF_LIGHT },
    { "Dispel Undead", 65, DISPEL_UNDEAD },
    { "Dispel Evil", 65, DISPEL_EVIL },
    { "Protection from Evil", 85, PROTECTION_FROM_EVIL },
    { "Remove Curse", 85, REMOVE_CURSE },
    { "Portal", 85, PORTAL },
    { "Remembrance", 75, REMEMBRANCE },
    { "Word of Recall", 95, WORD_OF_RECALL },
    { "Healing", 95, HEALING },
    { "Restoration", 75, RESTORATION },
    { "Clairvoyance", 85, CLAIRVOYANCE },
    { "Enchant Weapon", 75, ENCHANT_WEAPON },
    { "Enchant Armour", 75, ENCHANT_ARMOUR },
    { "Glyph of Warding", 95, GLYPH_OF_WARDING },
    { "Banish Evil", 85, BANISH_EVIL },
    { "Word of Destruction", 75, WORD_OF_DESTRUCTION },
    { "Holy Word", 85, HOLY_WORD }
};
static borg_spell_rating borg_spell_ratings_PALADIN[] =
{
    { "Bless", 95, BLESS },
    { "Detect Evil", 85, DETECT_EVIL },
    { "Call Light", 85, CALL_LIGHT },
    { "Minor Healing", 95, MINOR_HEALING },
    { "Cure Serious Wounds", 85, CURE_SERIOUS_WOUNDS },
    { "Cure Critical Wounds", 90, CURE_CRITICAL_WOUNDS },
    { "Cure Mortal Wounds", 95, CURE_MORTAL_WOUNDS },
    { "Sense Invisible", 65, SENSE_INVISIBLE },
    { "Heroism", 85, HEROISM },
    { "Protection from Evil", 85, PROTECTION_FROM_EVIL },
    { "Remove Curse", 65, REMOVE_CURSE },
    { "Word of Recall", 95, WORD_OF_RECALL },
    { "Healing", 95, HEALING },
    { "Clairvoyance", 85, CLAIRVOYANCE },
    { "Enchant Weapon", 75, ENCHANT_WEAPON },
    { "Enchant Armour", 85, ENCHANT_ARMOUR }
};
static borg_spell_rating borg_spell_ratings_ROGUE[] =
{
    { "Phase Door", 95, PHASE_DOOR },
    { "Object Detection", 55, OBJECT_DETECTION },
    { "Detect Stairs", 55, DETECT_STAIRS },
    { "Recharging", 85, RECHARGING },
    { "Teleport Self", 95, TELEPORT_SELF },
    { "Teleport Other", 85, TELEPORT_OTHER },
    { "Teleport Level", 75, TELEPORT_LEVEL },
    { "Spear of Light", 75, SPEAR_OF_LIGHT },
    { "Heroism", 75, HEROISM },
    { "Berserker", 75, BERSERK_STRENGTH },
    { "Resist Cold", 75, RESIST_COLD_SPELL },
    { "Resist Fire", 75, RESIST_FIRE_SPELL },
    { "Shield", 75, SHIELD_SPELL }
};
static borg_spell_rating borg_spell_ratings_RANGER[] =
{
    { "Remove Hunger", 95, REMOVE_HUNGER },
    { "Resist Poison", 85, RESIST_POISON },
    { "Turn Stone to Mud", 85, TURN_STONE_TO_MUD },
    { "Sense Surroundings", 75, SENSE_SURROUNDINGS },
    { "Haste Self", 95, HASTE_SELF },
    { "Spear of Light", 75, SPEAR_OF_LIGHT },
    { "Heroism", 85, HEROISM },
    { "Berserker", 75, BERSERK_STRENGTH },
    { "Resist Cold", 85, RESIST_COLD_SPELL },
    { "Resist Fire", 85, RESIST_FIRE_SPELL },
    { "Shield", 85, SHIELD_SPELL }
};

/* Get the stat used for casting spells from the first live spell record. */
int borg_spell_stat(void)
{
    const struct class_magic *magic = &player->class->magic;
    int book_num;

    for (book_num = 0; book_num < magic->num_books; book_num++) {
        const struct class_book *book = &magic->books[book_num];
        int spell_num;

        for (spell_num = 0; spell_num < book->num_spells; spell_num++) {
            const struct class_spell *spell = &book->spells[spell_num];

            if (spell->realm)
                return spell->realm->stat;
        }
    }

    return -1;
}

/*
 * Does this player cast spells
 */
bool borg_can_cast(void)
{
    return player->class->magic.total_spells != 0;
}

/*
 * get the level at which Heroism (spell) grants Heroism (effect)
 * In this fork only Rogues and Rangers have the spell and it always
 * grants heroism.
 */
int borg_heroism_level(void)
{
    return 0;
}

/*
 * find the index in the books array given the books sval
 */
int borg_get_book_num(int sval)
{
    if (!borg_can_cast())
        return -1;

    for (int book_num = 0; book_num < player->class->magic.num_books;
         book_num++) {
        if (player->class->magic.books[book_num].sval == sval)
            return book_num;
    }
    return -1;
}

/*
 * is this a dungeon book (not a basic book)
 */
bool borg_is_dungeon_book(int tval, int sval)
{
    switch (tval) {
    case TV_PRAYER_BOOK:
    case TV_MAGIC_BOOK:
    case TV_NATURE_BOOK:
    case TV_SHADOW_BOOK:
    case TV_OTHER_BOOK:
        break;
    default:
        return false;
    }

    /* keep track of if this is a book from the dungeon */
    for (int i = 0; i < player->class->magic.num_books; i++) {
        struct class_book book = player->class->magic.books[i];
        if (tval == book.tval && sval == book.sval && book.dungeon)
            return true;
    }

    return false;
}

/*
 * Find the magic structure given a book/entry
 */
borg_magic *borg_get_spell_entry(int book, int entry)
{
    int entry_in_book = 0;

    for (int spell_num = 0; spell_num < player->class->magic.total_spells;
         spell_num++) {
        if (borg_magics[spell_num].book == book) {
            if (entry_in_book == entry)
                return &borg_magics[spell_num];
            entry_in_book++;
        }
    }
    return NULL;
}

static int borg_spell_entry_attack_damage(int spell_num);

/*
 * Rank learned records sharing an attack action, such as the town and dungeon
 * book versions of Dispel Evil.  Attack casts accept at most 25% failure.
 */
static bool borg_attack_entry_preferred(int spell_num, int other)
{
    int  damage       = borg_spell_entry_attack_damage(spell_num);
    int  other_damage = borg_spell_entry_attack_damage(other);
    int  fail, other_fail;
    bool usable, other_usable;

    /* Keep book order for actions that do not deal damage */
    if (damage <= 0 || other_damage <= 0)
        return false;

    fail         = spell_chance(spell_num);
    other_fail   = spell_chance(other);
    usable       = fail <= 25
                   && borg_magics[spell_num].power <= borg.trait[BI_CURSP];
    other_usable = other_fail <= 25
                   && borg_magics[other].power <= borg.trait[BI_CURSP];

    if (usable != other_usable)
        return usable;

    if (damage * (100 - fail) != other_damage * (100 - other_fail))
        return damage * (100 - fail) > other_damage * (100 - other_fail);

    return borg_magics[spell_num].power < borg_magics[other].power;
}

/*
 * Find the spell index for a given spell
 */
static int borg_get_spell_number(const enum borg_spells spell)
{
    int first_match = -1;
    int best        = -1;

    if (spell == NO_SPELL)
        return -1;

    /* The borg must be able to "cast" spells */
    if (borg_magics == NULL)
        return -1;

    int total_spells = player->class->magic.total_spells;
    for (int spell_num = 0; spell_num < total_spells; spell_num++) {
        borg_magic *as = &borg_magics[spell_num];

        if (as->spell_enum != spell)
            continue;

        if (first_match < 0)
            first_match = spell_num;

        if (borg.book_idx[as->book] >= 0
            && as->status >= BORG_MAGIC_TEST
            && (best < 0 || borg_attack_entry_preferred(spell_num, best)))
            best = spell_num;
    }

    return best >= 0 ? best : first_match;
}

/*
 * Find the power (cost in sp) value for a given spell
 */
int borg_get_spell_power(const enum borg_spells spell)
{
    int spell_num = borg_get_spell_number(spell);
    if (spell_num < 0)
        return -1;

    borg_magic *as = &borg_magics[spell_num];

    return as->power;
}

/*
 * Estimate the average damage of the first live attack effect of a spell
 * record.
 */
static int borg_spell_entry_attack_damage(int spell_num)
{
    const struct class_spell *cspell;

    if (spell_num < 0)
        return 0;

    cspell = spell_by_index(player, spell_num);
    if (cspell == NULL)
        return 0;

    for (const struct effect *eff = cspell->effect;
         eff != NULL;
         eff = eff->next) {
        if (eff->dice
            && (eff->index == EF_BOLT
                || eff->index == EF_BOLT_OR_BEAM
                || eff->index == EF_BOLT_STATUS
                || eff->index == EF_BOLT_AWARE
                || eff->index == EF_BEAM
                || eff->index == EF_BALL
                || eff->index == EF_LINE
                || eff->index == EF_SWARM
                || eff->index == EF_TOUCH_AWARE
                || eff->index == EF_PROJECT_LOS
                || eff->index == EF_PROJECT_LOS_AWARE)) {
            random_value value;
            int damage
                = dice_evaluate(eff->dice, player->lev, AVERAGE, &value);

            if (eff->index == EF_SWARM) {
                int projectiles = value.m_bonus;

                /* A swarm's m_bonus is its projectile count, not damage. */
                value.m_bonus = 0;
                return randcalc(value, player->lev, AVERAGE) * projectiles;
            }

            return damage;
        }
    }

    return 0;
}

int borg_get_spell_attack_damage(const enum borg_spells spell)
{
    return borg_spell_entry_attack_damage(borg_get_spell_number(spell));
}

/*
 * Estimate the live radius of the first ball or swarm effect for a spell.
 */
int borg_get_spell_attack_radius(const enum borg_spells spell)
{
    int spell_num = borg_get_spell_number(spell);
    const struct class_spell *cspell;

    if (spell_num < 0)
        return 0;

    cspell = spell_by_index(player, spell_num);
    if (cspell == NULL)
        return 0;

    for (const struct effect *eff = cspell->effect;
         eff != NULL;
         eff = eff->next) {
        if (eff->index == EF_SWARM)
            return eff->radius;

        if (eff->index == EF_BALL) {
            int radius = eff->radius ? eff->radius : 2;

            if (eff->other > 0)
                radius += player->lev / eff->other;
            return radius;
        }
    }

    return 0;
}

/*
 * Estimate the live chance that a bolt-or-beam spell fires as a beam.
 */
int borg_get_spell_attack_beam_chance(const enum borg_spells spell)
{
    int spell_num = borg_get_spell_number(spell);
    const struct class_spell *cspell;

    if (spell_num < 0)
        return -1;

    cspell = spell_by_index(player, spell_num);
    if (cspell == NULL)
        return -1;

    for (const struct effect *eff = cspell->effect;
         eff != NULL;
         eff = eff->next) {
        if (eff->index == EF_BOLT_OR_BEAM) {
            int chance = player_has(player, PF_BEAM)
                             ? player->lev
                             : player->lev / 2;

            chance += eff->other;
            return MAX(0, MIN(chance, 100));
        }
    }

    return -1;
}

/*
 * Determine if borg can cast a given spell (when fully rested)
 */
static bool borg_spell_entry_legal(int spell_num)
{
    if (spell_num < 0)
        return false;

    borg_magic *as = &borg_magics[spell_num];

    /* The book must be possessed */
    if (borg.book_idx[as->book] < 0)
        return false;

    /* The spell must be "known" */
    if (borg_magics[spell_num].status < BORG_MAGIC_TEST)
        return false;

    /* The spell must be affordable (when rested) */
    if (borg_magics[spell_num].power > borg.trait[BI_MAXSP])
        return false;

    /* Success */
    return true;
}

bool borg_spell_legal(const enum borg_spells spell)
{
    return borg_spell_entry_legal(borg_get_spell_number(spell));
}

/*
 * Check base casting requirements without mana-reserve policy: teleport
 * selection computes the reserve and must not recurse through that policy.
 */
static bool borg_spell_entry_ready(int spell_num)
{
    if (spell_num < 0 || borg_magics == NULL
        || spell_num >= player->class->magic.total_spells)
        return false;

    if (no_light(player) || !borg_spell_entry_legal(spell_num)
        || borg.trait[BI_ISBLIND] || borg.trait[BI_ISCONFUSED]
        || borg_magics[spell_num].power > borg.trait[BI_CURSP])
        return false;

    return true;
}

static bool borg_spell_entry_preferred(
    int spell_num, int fail_rate, int target, int target_fail)
{
    if (target < 0)
        return true;

    if (borg_magics[spell_num].power != borg_magics[target].power)
        return borg_magics[spell_num].power < borg_magics[target].power;

    if (fail_rate != target_fail)
        return fail_rate < target_fail;

    return borg_magics[spell_num].rating > borg_magics[target].rating;
}

static bool borg_spell_entry_okay(int spell_num);

static bool borg_spell_entry_failure_allowed(
    int spell_num, int allow_fail, int *fail_rate)
{
    int rate = spell_chance(spell_num);

    if (rate > allow_fail)
        return false;

    if (fail_rate != NULL)
        *fail_rate = rate;

    return true;
}

static bool borg_spell_entry_eligible(const struct class_spell *cspell,
    int spell_num, int allow_fail, int *fail_rate)
{
    return cspell != NULL && borg_spell_entry_okay(spell_num)
           && borg_spell_entry_failure_allowed(
               spell_num, allow_fail, fail_rate);
}

/*
 * Estimate the effective healing from a live spell at the current wound
 * level, including percentage healing and the effect's fixed minimum.
 */
static int borg_spell_healing_amount(
    const struct class_spell *cspell, int missing_hp)
{
    const struct effect *eff;

    if (cspell == NULL || missing_hp <= 0)
        return 0;

    for (eff = cspell->effect; eff != NULL; eff = eff->next) {
        if (eff->index == EF_HEAL_HP) {
            random_value value = { 0, 0, 0, 0 };
            int healing = 0;
            int64_t percentage_healing;

            if (eff->dice)
                healing = dice_evaluate(
                    eff->dice, player->lev, AVERAGE, &value);

            percentage_healing
                = ((int64_t)missing_hp * value.m_bonus) / 100;
            if (percentage_healing > healing)
                healing = (percentage_healing > missing_hp)
                    ? missing_hp : (int)percentage_healing;
            if (healing > missing_hp)
                healing = missing_hp;

            return healing;
        }
    }

    return 0;
}

/*
 * Choose the smallest live healing action that covers the missing HP.
 */
enum borg_spells borg_choose_healing_spell(int missing_hp, int allow_fail)
{
    static const enum borg_spells healing_spells[] = {
        MINOR_HEALING,
        CURE_SERIOUS_WOUNDS,
        CURE_CRITICAL_WOUNDS,
        CURE_MORTAL_WOUNDS,
        HEALING
    };

    enum borg_spells fallback = NO_SPELL;
    int fallback_healing = 0;
    int fallback_power = 999;
    int fallback_fail = 100;

    if (missing_hp <= 0)
        return NO_SPELL;

    for (size_t i = 0; i < N_ELEMENTS(healing_spells); i++) {
        enum borg_spells spell = healing_spells[i];
        int spell_num = borg_get_spell_number(spell);
        int fail_rate;
        int healing;
        int power;

        if (spell_num < 0 || !borg_spell_okay_fail(spell, allow_fail))
            continue;

        healing = borg_spell_healing_amount(
            spell_by_index(player, spell_num), missing_hp);
        if (healing <= 0)
            continue;

        fail_rate = borg_spell_fail_rate(spell);
        power = borg_magics[spell_num].power;

        if (fallback == NO_SPELL
            || (healing >= missing_hp && fallback_healing < missing_hp)
            || (healing < missing_hp && fallback_healing < missing_hp
                && healing > fallback_healing)
            || (healing == fallback_healing
                && (power < fallback_power
                    || (power == fallback_power
                        && fail_rate < fallback_fail)))) {
            fallback = spell;
            fallback_healing = healing;
            fallback_power = power;
            fallback_fail = fail_rate;
        }
    }

    return fallback;
}

/*
 * Choose the exact live spell entry that best covers the missing HP.
 */
int borg_choose_healing_spell_entry(int missing_hp, int allow_fail)
{
    int target = -1;
    int target_healing = 0;
    int target_power = 999;
    int target_fail = 100;

    if (missing_hp <= 0)
        return -1;

    for (int spell_num = 0;
         spell_num < player->class->magic.total_spells;
         spell_num++) {
        const struct class_spell *cspell = spell_by_index(player, spell_num);
        int fail_rate;
        int healing;

        if (!borg_spell_entry_eligible(
                cspell, spell_num, allow_fail, &fail_rate))
            continue;

        healing = borg_spell_healing_amount(cspell, missing_hp);
        if (healing <= 0)
            continue;

        if (target < 0
            || (healing >= missing_hp && target_healing < missing_hp)
            || (healing < missing_hp && target_healing < missing_hp
                && healing > target_healing)
            || (healing == target_healing
                && (cspell->smana < target_power
                    || (cspell->smana == target_power
                        && fail_rate < target_fail)))) {
            target = spell_num;
            target_healing = healing;
            target_power = cspell->smana;
            target_fail = fail_rate;
        }
    }

    return target;
}

/*
 * Choose an exact live teleport spell entry.  Short-range teleports are
 * selected for phase-only use; otherwise the largest range/effect and lowest
 * mana cost are preferred.
 */
int borg_choose_teleport_spell_entry(int allow_fail, bool phase_only)
{
    int target = -1;
    int target_range = -1;
    int target_power = 999;

    for (int spell_num = 0;
         spell_num < player->class->magic.total_spells;
         spell_num++) {
        const struct class_spell *cspell = spell_by_index(player, spell_num);
        const struct effect *eff;
        int range = 0;

        if (cspell == NULL || !borg_spell_entry_ready(spell_num)
            || !borg_spell_entry_failure_allowed(
                spell_num, allow_fail, NULL))
            continue;

        eff = cspell->effect;
        while (eff != NULL) {
            if (eff->index == EF_TELEPORT && eff->dice) {
                range = dice_evaluate(
                    eff->dice, player->lev, AVERAGE, NULL);
                break;
            }
            eff = eff->next;
        }

        if (range <= 0)
            continue;

        if (phase_only) {
            if (range > 10)
                continue;
            if (target < 0 || cspell->smana < target_power
                || (cspell->smana == target_power && range > target_range)) {
                target = spell_num;
                target_range = range;
                target_power = cspell->smana;
            }
        } else if (target < 0
                   || range > target_range
                   || (range == target_range
                       && cspell->smana < target_power)) {
            target = spell_num;
            target_range = range;
            target_power = cspell->smana;
        }
    }

    return target;
}

/*
 * Choose an exact live spell entry that cures a timed condition.
 */
static int borg_choose_cure_spell_entry(int timed_effect, int allow_fail)
{
    int target = -1;
    int target_power = 999;
    bool target_complete = false;

    for (int spell_num = 0;
         spell_num < player->class->magic.total_spells;
         spell_num++) {
        const struct class_spell *cspell = spell_by_index(player, spell_num);
        const struct effect *eff;

        if (!borg_spell_entry_eligible(
                cspell, spell_num, allow_fail, NULL))
            continue;

        eff = cspell->effect;
        while (eff != NULL) {
            if ((eff->index == EF_CURE
                    || eff->index == EF_TIMED_DEC)
                && eff->subtype == timed_effect) {
                bool complete = eff->index == EF_CURE;

                if (target < 0
                    || (complete && !target_complete)
                    || (complete == target_complete
                        && (cspell->smana < target_power
                            || (cspell->smana == target_power
                                && borg_magics[spell_num].rating
                                    > borg_magics[target].rating)))) {
                    target = spell_num;
                    target_power = cspell->smana;
                    target_complete = complete;
                }
                break;
            }
            eff = eff->next;
        }
    }

    return target;
}

/*
 * Cast the best currently eligible live spell for a timed cure.
 */
bool borg_cast_cure_spell(int timed_effect, int allow_fail)
{
    int spell_num = borg_choose_cure_spell_entry(timed_effect, allow_fail);

    return spell_num >= 0 && borg_spell_by_index(spell_num);
}

/*
 * Choose the cheapest eligible live spell with a matching effect.
 */
static int borg_choose_spell_entry_with_effect(
    uint16_t effect, int subtype, int allow_fail)
{
    int target = -1;
    int target_fail = 100;

    for (int spell_num = 0;
         spell_num < player->class->magic.total_spells;
         spell_num++) {
        const struct class_spell *cspell = spell_by_index(player, spell_num);
        int fail_rate;

        if (!borg_spell_entry_eligible(
                cspell, spell_num, allow_fail, &fail_rate))
            continue;

        for (const struct effect *eff = cspell->effect;
             eff != NULL;
             eff = eff->next) {
            if (eff->index != effect
                || (subtype >= 0 && eff->subtype != subtype))
                continue;

            if (borg_spell_entry_preferred(
                    spell_num, fail_rate, target, target_fail)) {
                target = spell_num;
                target_fail = fail_rate;
            }
            break;
        }
    }

    return target;
}

/*
 * Choose an exact live spell entry that restores a stat or experience.
 */
static int borg_choose_restore_stat_spell_entry(int stat, int allow_fail)
{
    int subtype = (stat >= STAT_STR && stat <= STAT_CON) ? stat : -1;
    return borg_choose_spell_entry_with_effect(
        EF_RESTORE_STAT, subtype, allow_fail);
}

static int borg_choose_restore_exp_spell_entry(int allow_fail)
{
    return borg_choose_spell_entry_with_effect(
        EF_RESTORE_EXP, -1, allow_fail);
}

bool borg_cast_restore_stat_spell(int stat, int allow_fail)
{
    int spell_num = borg_choose_restore_stat_spell_entry(stat, allow_fail);

    return spell_num >= 0 && borg_spell_by_index(spell_num);
}

bool borg_cast_restore_exp_spell(int allow_fail)
{
    int spell_num = borg_choose_restore_exp_spell_entry(allow_fail);

    return spell_num >= 0 && borg_spell_by_index(spell_num);
}

bool borg_spell_restores_stat_legal(int stat)
{
    for (int spell_num = 0;
         spell_num < player->class->magic.total_spells;
         spell_num++) {
        const struct class_spell *cspell = spell_by_index(player, spell_num);

        if (cspell == NULL || !borg_spell_entry_legal(spell_num))
            continue;

        for (const struct effect *eff = cspell->effect;
             eff != NULL;
             eff = eff->next) {
            if (eff->index == EF_RESTORE_STAT
                && (stat < STAT_STR || stat > STAT_CON
                    || eff->subtype == stat))
                return true;
        }
    }

    return false;
}

bool borg_spell_restores_exp_legal(void)
{
    for (int spell_num = 0;
         spell_num < player->class->magic.total_spells;
         spell_num++) {
        const struct class_spell *cspell = spell_by_index(player, spell_num);

        if (cspell == NULL || !borg_spell_entry_legal(spell_num))
            continue;

        for (const struct effect *eff = cspell->effect;
             eff != NULL;
             eff = eff->next) {
            if (eff->index == EF_RESTORE_EXP)
                return true;
        }
    }

    return false;
}

/*
 * Choose an exact live spell entry that grants a timed increase.
 */
int borg_choose_timed_inc_spell_entry(int timed_effect, int allow_fail)
{
    return borg_choose_spell_entry_with_effect(
        EF_TIMED_INC, timed_effect, allow_fail);
}

bool borg_cast_timed_inc_spell(int timed_effect, int allow_fail)
{
    int spell_num
        = borg_choose_timed_inc_spell_entry(timed_effect, allow_fail);

    return spell_num >= 0 && borg_spell_by_index(spell_num);
}

/*
 * Choose an exact live spell entry that grants all five resistances.
 */
int borg_choose_resistance_spell_entry(int allow_fail)
{
    int target = -1;
    int target_fail = 100;
    static const int resistances[] = {
        TMD_OPP_ACID, TMD_OPP_ELEC, TMD_OPP_FIRE,
        TMD_OPP_COLD, TMD_OPP_POIS
    };

    for (int spell_num = 0;
         spell_num < player->class->magic.total_spells;
         spell_num++) {
        const struct class_spell *cspell = spell_by_index(player, spell_num);
        int fail_rate;
        bool complete = true;

        if (!borg_spell_entry_eligible(
                cspell, spell_num, allow_fail, &fail_rate))
            continue;

        for (size_t i = 0; i < N_ELEMENTS(resistances); i++) {
            bool found = false;

            for (const struct effect *eff = cspell->effect;
                 eff != NULL;
                 eff = eff->next) {
                if (eff->index == EF_TIMED_INC
                    && eff->subtype == resistances[i]) {
                    found = true;
                    break;
                }
            }

            if (!found) {
                complete = false;
                break;
            }
        }

        if (!complete)
            continue;

        if (borg_spell_entry_preferred(
                spell_num, fail_rate, target, target_fail)) {
            target = spell_num;
            target_fail = fail_rate;
        }
    }

    return target;
}

/*
 * check a spell for a given effect
 */
static bool borg_class_spell_has_effect(
    const struct class_spell *cspell, uint16_t effect, int subtype)
{
    const struct effect *eff = cspell->effect;
    while (eff != NULL) {
        if (eff->index == effect
            && (subtype < 0 || eff->subtype == subtype))
            return true;
        eff = eff->next;
    }
    return false;
}

static bool borg_spell_has_effect(int spell_num, uint16_t effect)
{
    const struct class_spell *cspell = spell_by_index(player, spell_num);
    return borg_class_spell_has_effect(cspell, effect, -1);
}

/*
 * Get the mana reserve used by spell availability and attack scoring.
 */
int borg_get_mana_reserve(void)
{
    /* Low-level spellcasters should not reserve mana yet. */
    if (borg.trait[BI_CLEVEL] < 35)
        return 0;

    /* Reserve the live cost of the best available teleport escape. */
    int spell_num = borg_choose_teleport_spell_entry(50, false);
    if (spell_num >= 0)
        return borg_magics[spell_num].power;

    return 0;
}

/*
 * Determine if borg can cast a specific spell entry right now
 */
static bool borg_spell_entry_okay(int spell_num)
{
    if (!borg_spell_entry_ready(spell_num))
        return false;

    borg_magic *as = &borg_magics[spell_num];

    int reserve_mana = borg_get_mana_reserve();

    /* Do not cut into reserve mana (for final teleport) */
    if (borg.trait[BI_CURSP] - as->power < reserve_mana) {
        /* nourishing spells okay */
        if (borg_spell_has_effect(spell_num, EF_NOURISH))
            return true;

        /* okay to run away */
        if (borg_spell_has_effect(spell_num, EF_TELEPORT))
            return true;

        /* Magic Missile OK */
        if (MAGIC_MISSILE == as->spell_enum && borg.trait[BI_CDEPTH] <= 35)
            return true;

        /* others are rejected */
        return false;
    }

    /* Success */
    return true;
}

/*
 * Determine if borg can cast a given spell (right now)
 */
bool borg_spell_okay(const enum borg_spells spell)
{
    return borg_spell_entry_okay(borg_get_spell_number(spell));
}

/*
 * fail rate on a spell
 */
int borg_spell_fail_rate(const enum borg_spells spell)
{
    int chance, minfail;

    int spell_num = borg_get_spell_number(spell);
    if (spell_num < 0)
        return 100;

    borg_magic *as = &borg_magics[spell_num];

    /* Access the spell  */
    chance = as->sfail;

    /* Reduce failure rate by "effective" level adjustment */
    chance -= 3 * (borg.trait[BI_CLEVEL] - as->level);

    /* Reduce failure rate by stat adjustment */
    chance -= borg.trait[BI_FAIL1];

    /* Fear makes the failrate higher */
    if (borg.trait[BI_ISAFRAID])
        chance += 20;

    /* Extract the minimum failure rate */
    minfail = borg.trait[BI_FAIL2];

    /* Non mage characters never get too good */
    if (!player_has(player, PF_ZERO_FAIL)) {
        if (minfail < 5)
            minfail = 5;
    }

    /* Minimum failure rate and max */
    if (chance < minfail)
        chance = minfail;
    if (chance > 50)
        chance = 50;

    /* Stunning makes spells harder */
    if (borg.trait[BI_ISHEAVYSTUN])
        chance += 25;
    if (borg.trait[BI_ISSTUN])
        chance += 15;

    /* Amnesia makes it harder */
    if (borg.trait[BI_ISFORGET])
        chance *= 2;

    /* Always a 5 percent chance of working */
    if (chance > 95)
        chance = 95;

    /* Return the chance */
    return (chance);
}

/*
 * Get the core spell failure rate at current mana, including overexertion.
 */
int borg_spell_fail_rate_current(const enum borg_spells spell)
{
    int spell_num = borg_get_spell_number(spell);

    if (spell_num < 0)
        return 100;

    return spell_chance(spell_num);
}

/*
 * same as borg_spell_okay with a fail % check
 */
bool borg_spell_okay_fail(const enum borg_spells spell, int allow_fail)
{
    if (borg_spell_fail_rate(spell) > allow_fail)
        return false;
    return borg_spell_okay(spell);
}

/*
 * Same as borg_spell with a fail % check
 */
bool borg_spell_fail(const enum borg_spells spell, int allow_fail)
{
    if (borg_spell_fail_rate(spell) > allow_fail)
        return false;
    return borg_spell(spell);
}

/*
 * Same as borg_spell_legal with a fail % check
 */
bool borg_spell_legal_fail(const enum borg_spells spell, int allow_fail)
{
    if (borg_spell_fail_rate(spell) > allow_fail)
        return false;
    return borg_spell_legal(spell);
}

/*
 * Attempt to cast a specific spell entry
 */
bool borg_spell_by_index(int spell_num)
{
    int i;

    if (!borg_spell_entry_okay(spell_num))
        return false;

    borg_magic *as = &borg_magics[spell_num];

    /* Look for the book */
    i = borg.book_idx[as->book];

    /* Paranoia */
    if (i < 0)
        return false;

    /* Debugging Info */
    borg_note(format("# Casting %s (%d,%d).", as->name, i, as->book_offset));

    /* Cast a spell */
    borg_keypress('m');
    borg_keypress(all_letters_nohjkl[i]);
    borg_keypress(all_letters_nohjkl[as->book_offset]);

    /* increment the spell counter */
    as->times++;

    /* Success */
    return true;
}

/*
 * Attempt to cast a spell
 */
bool borg_spell(const enum borg_spells spell)
{
    return borg_spell_by_index(borg_get_spell_number(spell));
}

/*
 * Cheat the "spell" info for a single book
 */
static void borg_cheat_spell(int book_num)
{
    struct class_book *book = &player->class->magic.books[book_num];
    for (int spell_num = 0; spell_num < book->num_spells; spell_num++) {
        struct class_spell *cspell = &book->spells[spell_num];
        borg_magic *as = &borg_magics[cspell->sidx];

        /* Note "forgotten" spells */
        if (player->spell_flags[cspell->sidx] & PY_SPELL_FORGOTTEN) {
            /* Forgotten */
            as->status = BORG_MAGIC_LOST;
        }

        /* Note "difficult" spells */
        else if (borg.trait[BI_CLEVEL] < as->level) {
            /* Unknown */
            as->status = BORG_MAGIC_HIGH;
        }

        /* Note "Unknown" spells */
        else if (!(player->spell_flags[cspell->sidx] & PY_SPELL_LEARNED)) {
            /* UnKnown */
            as->status = BORG_MAGIC_OKAY;
        }

        /* Note "untried" spells */
        else if (!(player->spell_flags[cspell->sidx] & PY_SPELL_WORKED)) {
            /* Untried */
            as->status = BORG_MAGIC_TEST;
        }

        /* Note "known" spells */
        else {
            /* Known */
            as->status = BORG_MAGIC_KNOW;
        }
    }
}

/*
 * Cheat the "spell" info
 */
void borg_cheat_spells(void)
{
    int i;

    /* Assume no books */
    for (i = 0; i < 9; i++)
        borg.book_idx[i] = -1;

    /* Scan the pack */
    for (i = 0; i < z_info->pack_size; i++) {
        int        book_num;
        borg_item *item = &borg_items[i];

        for (book_num = 0; book_num < player->class->magic.num_books;
            book_num++) {
            struct class_book book = player->class->magic.books[book_num];
            if (item->tval == book.tval && item->sval == book.sval) {
                /* Note book locations */
                borg.book_idx[book_num] = i;
                break;
            }
        }
    }

    /* only browse spells if casting is possible */
    if (!borg_can_cast())
        return;

    /* Spellbook commands are unavailable in darkness. */
    if (no_light(player))
        return;

    for (int book_idx = 0; book_idx < 8; book_idx++)         {
        /* Look for the book */
        i = borg.book_idx[book_idx];

        /* Cheat the "spell" screens (all of them) */
        if (i >= 0)
            /* Cheat that page */
            borg_cheat_spell(book_idx);
    }

    return;
}


/*
 * Get the offset in the book this spell is so you can cast it (book) (offset)
 */
static int borg_get_book_offset(int index)
{
    int                       book = 0, count = 0;
    const struct class_magic *magic = &player->class->magic;

    /* Check index validity */
    if (index < 0 || index >= magic->total_spells)
        return -1;

    /* Find the book, count the spells in previous books */
    while (count + magic->books[book].num_spells - 1 < index)
        count += magic->books[book++].num_spells;

    /* Find the spell */
    return index - count;
}

/*
 * Some spells have a different name in this fork than the one the borg
 * knows them by.
 */
static const struct {
    const char *name;
    const char *borg_name;
} borg_spell_aliases[] = {
    { "Light Area", "Light Room" },
    { "Lesser Recharging", "Recharging" },
    { "Greater Recharging", "Recharging" },
    { "Enchant Armor", "Enchant Armour" },
    { "Cure Light Wounds", "Minor Healing" },
    { "Heal", "Healing" },
    { "Blink", "Phase Door" }
};

static struct {
    const borg_spell_rating *ratings;
    size_t                   count;
} borg_rating_tables[4];
static size_t borg_rating_table_count;

static const struct {
    uint16_t         effect;
    int              subtype;
    uint8_t          rating;
    enum borg_spells spell;
} borg_spell_effect_ratings[] = {
    { EF_GLYPH, GLYPH_WARDING, 95, GLYPH_OF_WARDING },
    { EF_BRAND_AMMO, -1, 70, BRAND_AMMUNITION },
    { EF_BRAND_WEAPON, -1, 70, BRAND_WEAPON },
    { EF_ENCHANT, ENCH_TOBOTH, 75, ENCHANT_WEAPON },
    { EF_ENCHANT, ENCH_TOAC, 75, ENCHANT_ARMOUR },
    { EF_IDENTIFY, -1, 95, IDENTIFY_RUNE },
    { EF_REMOVE_CURSE, -1, 85, REMOVE_CURSE },
    { EF_RECHARGE, -1, 65, RECHARGING },
    { EF_TELEPORT_LEVEL, -1, 75, TELEPORT_LEVEL },
    { EF_RECALL, -1, 95, WORD_OF_RECALL },
    { EF_LIGHT_LEVEL, -1, 85, CLAIRVOYANCE },
    { EF_MAP_AREA, -1, 80, SENSE_SURROUNDINGS },
    { EF_READ_MINDS, -1, 85, READ_MINDS },
    { EF_DETECT_STAIRS, -1, 55, DETECT_STAIRS },
    { EF_DETECT_EVIL, -1, 85, DETECT_EVIL },
    { EF_DETECT_INVISIBLE_MONSTERS, -1, 85, DETECT_INVISIBLE_MONSTERS },
    { EF_BANISH, -1, 75, BANISHMENT },
    { EF_MASS_BANISH, -1, 65, MASS_BANISHMENT },
    { EF_DESTRUCTION, -1, 75, WORD_OF_DESTRUCTION },
    { EF_TIMED_INC, TMD_BLESSED, 85, BLESS },
    { EF_TIMED_INC, TMD_FAST, 90, HASTE_SELF },
    { EF_TIMED_INC, TMD_HERO, 80, HEROISM },
    { EF_TIMED_INC, TMD_SHERO, 75, BERSERK_STRENGTH },
    { EF_TIMED_INC, TMD_SINVIS, 70, SENSE_INVISIBLE },
    { EF_TIMED_INC, TMD_PROTEVIL, 85, PROTECTION_FROM_EVIL },
    { EF_TIMED_INC, TMD_SHIELD, 80, SHIELD_SPELL },
    { EF_TIMED_INC, TMD_OPP_POIS, 75, RESIST_POISON },
    { EF_TIMED_INC, TMD_OPP_FIRE, 80, RESIST_FIRE_SPELL },
    { EF_TIMED_INC, TMD_OPP_COLD, 80, RESIST_COLD_SPELL },
    { EF_TIMED_INC, TMD_TRAPSAFE, 70, TRAP_SAFETY },
    { EF_CREATE_STAIRS, -1, 75, STAIR_CREATION },
    { EF_CURE, TMD_AFRAID, 75, REMOVE_FEAR },
    { EF_CURE, TMD_POISONED, 75, CURE_POISON },
    { EF_TIMED_DEC, TMD_POISONED, 55, CURE_POISON },
    { EF_BOLT_STATUS, PROJ_AWAY_ALL, 75, TELEPORT_OTHER },
    { EF_BOLT_STATUS, PROJ_MON_SLOW, 65, SLOW_MONSTER },
    { EF_BOLT_AWARE, PROJ_TURN_ALL, 65, FRIGHTEN },
    { EF_BOLT_AWARE, PROJ_MON_CONF, 55, CONFUSE_MONSTER },
    { EF_BALL, PROJ_MON_CONF, 65, BEDLAM },
    { EF_BOLT_STATUS, PROJ_MON_POLY, 75, POLYMORPH_OTHER },
    { EF_BOLT_AWARE, PROJ_MON_HOLD, 55, HOLD_MONSTER },
    { EF_BOLT_OR_BEAM, PROJ_NETHER, 85, NETHER_BOLT },
    { EF_BOLT_OR_BEAM, PROJ_CHAOS, 85, UNLEASH_CHAOS },
    { EF_BOLT, PROJ_MON_DRAIN, 85, ANNIHILATE },
    { EF_BALL, PROJ_HOLY_ORB, 95, ORB_OF_DRAINING },
    { EF_EARTHQUAKE, -1, 65, QUAKE },
    { EF_TOUCH_AWARE, PROJ_SLEEP_ALL, 70, SANCTUARY },
    { EF_PROJECT_LOS, PROJ_SLEEP_ALL, 80, MASS_SLEEP },
    { EF_PROJECT_LOS_AWARE, PROJ_SLEEP_ALL, 80, MASS_SLEEP },
    { EF_PROJECT_LOS_AWARE, PROJ_TURN_UNDEAD, 65, TURN_UNDEAD },
    { EF_PROJECT_LOS_AWARE, PROJ_DISP_UNDEAD, 65, DISPEL_UNDEAD },
    { EF_PROJECT_LOS_AWARE, PROJ_DISP_EVIL, 65, DISPEL_EVIL },
    { EF_PROJECT_LOS_AWARE, PROJ_AWAY_EVIL, 85, BANISH_EVIL },
    { EF_PROJECT_LOS_AWARE, PROJ_TURN_ALL, 65, HOWL_OF_THE_DAMNED }
};

static void borg_add_rating_table(
    size_t *n, const borg_spell_rating *ratings, size_t count)
{
    borg_rating_tables[*n].ratings = ratings;
    borg_rating_tables[*n].count   = count;
    (*n)++;
}

/*
 * Find the borg's rating for a spell by name.  Tables are searched in the
 * order they were added so the class's own table wins.
 */
static const borg_spell_rating *borg_find_spell_rating(const char *name)
{
    for (size_t a = 0; a < N_ELEMENTS(borg_spell_aliases); a++) {
        if (streq(name, borg_spell_aliases[a].name)) {
            name = borg_spell_aliases[a].borg_name;
            break;
        }
    }

    for (size_t t = 0; t < borg_rating_table_count; t++) {
        for (size_t i = 0; i < borg_rating_tables[t].count; i++) {
            if (streq(name, borg_rating_tables[t].ratings[i].name))
                return &borg_rating_tables[t].ratings[i];
        }
    }
    return NULL;
}

static bool borg_find_spell_effect_rating(const struct class_spell *spell,
    uint8_t *rating, enum borg_spells *spell_enum)
{
    bool detects_objects
        = borg_class_spell_has_effect(spell, EF_DETECT_ORE, -1)
        || borg_class_spell_has_effect(spell, EF_SENSE_GOLD, -1)
        || borg_class_spell_has_effect(spell, EF_DETECT_GOLD, -1)
        || borg_class_spell_has_effect(spell, EF_SENSE_OBJECTS, -1)
        || borg_class_spell_has_effect(spell, EF_DETECT_OBJECTS, -1);

    /* Route live projectile effects to the Borg's existing attack actions.
     * Name aliases are unnecessary when the projection subtype is explicit.
     */
    if (borg_class_spell_has_effect(spell, EF_BOLT_OR_BEAM, PROJ_MISSILE)) {
        *rating = 75;
        *spell_enum = MAGIC_MISSILE;
        return true;
    }
    if (borg_class_spell_has_effect(spell, EF_BOLT_OR_BEAM, PROJ_COLD)) {
        *rating = 75;
        *spell_enum = FROST_BOLT;
        return true;
    }
    if (borg_class_spell_has_effect(spell, EF_BOLT_OR_BEAM, PROJ_FIRE)) {
        *rating = 85;
        *spell_enum = FIRE_BOLT;
        return true;
    }
    if (borg_class_spell_has_effect(spell, EF_BOLT_OR_BEAM, PROJ_ACID)) {
        *rating = 85;
        *spell_enum = ACID_BOLT;
        return true;
    }
    if (borg_class_spell_has_effect(spell, EF_BEAM, PROJ_ELEC)) {
        *rating = 85;
        *spell_enum = LIGHTNING_BOLT;
        return true;
    }
    if (borg_class_spell_has_effect(spell, EF_BEAM, PROJ_GRAVITY)) {
        *rating = 85;
        *spell_enum = RIFT;
        return true;
    }
    if (borg_class_spell_has_effect(spell, EF_BALL, PROJ_POIS)) {
        for (const struct effect *eff = spell->effect;
             eff != NULL;
             eff = eff->next) {
            if (eff->index == EF_BALL
                && eff->subtype == PROJ_POIS) {
                if (eff->radius >= 3) {
                    *rating = 85;
                    *spell_enum = CLOUD_KILL;
                } else {
                    *rating = 85;
                    *spell_enum = STINKING_CLOUD;
                }
                return true;
            }
        }
        return true;
    }
    if (borg_class_spell_has_effect(spell, EF_BALL, PROJ_COLD)) {
        *rating = 85;
        *spell_enum = FROST_BALL;
        return true;
    }
    if (borg_class_spell_has_effect(spell, EF_BALL, PROJ_FIRE)) {
        *rating = 85;
        *spell_enum = FIRE_BALL;
        return true;
    }
    if (borg_class_spell_has_effect(spell, EF_BALL, PROJ_ACID)) {
        *rating = 85;
        *spell_enum = ACID_BALL;
        return true;
    }
    if (borg_class_spell_has_effect(spell, EF_BALL, PROJ_ICE)) {
        *rating = 85;
        *spell_enum = ICE_STORM;
        return true;
    }
    if (borg_class_spell_has_effect(spell, EF_BALL, PROJ_SOUND)) {
        *rating = 85;
        *spell_enum = SHOCK_WAVE;
        return true;
    }
    if (borg_class_spell_has_effect(spell, EF_BALL, PROJ_SHARD)) {
        *rating = 85;
        *spell_enum = EXPLOSION;
        return true;
    }
    if (borg_class_spell_has_effect(spell, EF_BALL, PROJ_MANA)) {
        *rating = 85;
        *spell_enum = MANA_STORM;
        return true;
    }
    if (borg_class_spell_has_effect(spell, EF_SWARM, PROJ_METEOR)) {
        *rating = 85;
        *spell_enum = METEOR_SWARM;
        return true;
    }
    if (borg_class_spell_has_effect(spell, EF_LINE, PROJ_LIGHT_WEAK)) {
        *rating = 85;
        *spell_enum = SPEAR_OF_LIGHT;
        return true;
    }
    if (borg_class_spell_has_effect(spell, EF_LINE, PROJ_KILL_WALL)) {
        *rating = 75;
        *spell_enum = TURN_STONE_TO_MUD;
        return true;
    }

    if (borg_class_spell_has_effect(spell, EF_DETECT_VISIBLE_MONSTERS, -1)
        && detects_objects) {
        *rating     = 95;
        *spell_enum = DETECTION;
        return true;
    }

    if (borg_class_spell_has_effect(spell, EF_DETECT_TRAPS, -1)
        && borg_class_spell_has_effect(spell, EF_DETECT_DOORS, -1)
        && borg_class_spell_has_effect(spell, EF_DETECT_STAIRS, -1)) {
        *rating     = 85;
        *spell_enum = FIND_TRAPS_DOORS_STAIRS;
        return true;
    }

    if (detects_objects) {
        *rating     = 55;
        *spell_enum = OBJECT_DETECTION;
        return true;
    }

    if (borg_class_spell_has_effect(spell, EF_DETECT_VISIBLE_MONSTERS, -1)) {
        *rating = 85;
        *spell_enum
            = borg_class_spell_has_effect(
                  spell, EF_DETECT_INVISIBLE_MONSTERS, -1)
            ? REVEAL_MONSTERS
            : DETECT_MONSTERS;
        return true;
    }

    if (borg_class_spell_has_effect(spell, EF_LIGHT_AREA, -1)
        && borg_class_spell_has_effect(
            spell, EF_SPHERE, PROJ_LIGHT_WEAK)) {
        *rating     = 65;
        *spell_enum = CALL_LIGHT;
        return true;
    }

    if (borg_class_spell_has_effect(spell, EF_TIMED_INC, TMD_OPP_ACID)
        && borg_class_spell_has_effect(spell, EF_TIMED_INC, TMD_OPP_ELEC)
        && borg_class_spell_has_effect(spell, EF_TIMED_INC, TMD_OPP_FIRE)
        && borg_class_spell_has_effect(spell, EF_TIMED_INC, TMD_OPP_COLD)
        && borg_class_spell_has_effect(spell, EF_TIMED_INC, TMD_OPP_POIS)) {
        *rating     = 90;
        *spell_enum = RESISTANCE;
        return true;
    }
    if (borg_class_spell_has_effect(spell, EF_TIMED_INC, TMD_OPP_FIRE)
        && borg_class_spell_has_effect(spell, EF_TIMED_INC, TMD_OPP_COLD)) {
        *rating     = 85;
        *spell_enum = RESIST_HEAT_AND_COLD;
        return true;
    }

    if (borg_class_spell_has_effect(spell, EF_HEAL_HP, -1)
        && borg_class_spell_has_effect(spell, EF_CURE, TMD_AFRAID)) {
        if (borg_class_spell_has_effect(spell, EF_TIMED_INC, TMD_SHERO)) {
            *rating     = 75;
            *spell_enum = BERSERK_STRENGTH;
            return true;
        }
        if (borg_class_spell_has_effect(spell, EF_TIMED_INC, TMD_HERO)) {
            *rating     = 80;
            *spell_enum = HEROISM;
            return true;
        }
    }

    if (borg_class_spell_has_effect(
            spell, EF_PROJECT_LOS_AWARE, PROJ_DISP_EVIL)
        && borg_class_spell_has_effect(spell, EF_HEAL_HP, -1)
        && borg_class_spell_has_effect(spell, EF_CURE, TMD_AFRAID)
        && borg_class_spell_has_effect(spell, EF_CURE, TMD_POISONED)
        && borg_class_spell_has_effect(spell, EF_CURE, TMD_STUN)
        && borg_class_spell_has_effect(spell, EF_CURE, TMD_CUT)) {
        *rating     = 85;
        *spell_enum = HOLY_WORD;
        return true;
    }

    if (borg_class_spell_has_effect(spell, EF_HEAL_HP, -1)) {
        int reference_wounds
            = (player->mhp > 1) ? player->mhp / 2 : 1;
        int healing
            = borg_spell_healing_amount(spell, reference_wounds);

        if (healing > 0
            && !borg_class_spell_has_effect(spell, EF_TIMED_INC, TMD_HERO)
            && !borg_class_spell_has_effect(spell, EF_TIMED_INC, TMD_SHERO)) {
            if (healing >= 100) {
                *rating = 95;
                *spell_enum = HEALING;
            } else if (healing >= 45) {
                *rating = 85;
                *spell_enum = CURE_MORTAL_WOUNDS;
            } else if (healing >= 27) {
                *rating = 75;
                *spell_enum = CURE_CRITICAL_WOUNDS;
            } else if (healing >= 20) {
                *rating = 65;
                *spell_enum = CURE_SERIOUS_WOUNDS;
            } else {
                *rating = 65;
                *spell_enum = MINOR_HEALING;
            }
            return true;
        }
    }

    if (borg_class_spell_has_effect(spell, EF_RESTORE_STAT, STAT_STR)
        && borg_class_spell_has_effect(spell, EF_RESTORE_STAT, STAT_INT)
        && borg_class_spell_has_effect(spell, EF_RESTORE_STAT, STAT_WIS)
        && borg_class_spell_has_effect(spell, EF_RESTORE_STAT, STAT_DEX)
        && borg_class_spell_has_effect(spell, EF_RESTORE_STAT, STAT_CON)) {
        *rating     = 75;
        *spell_enum = RESTORATION;
        return true;
    }

    if (borg_class_spell_has_effect(spell, EF_TOUCH, PROJ_KILL_DOOR)
        && borg_class_spell_has_effect(spell, EF_TOUCH, PROJ_KILL_TRAP)) {
        *rating     = 95;
        *spell_enum = DISABLE_TRAPS_DESTROY_DOORS;
        return true;
    }

    for (size_t i = 0; i < N_ELEMENTS(borg_spell_effect_ratings); i++) {
        const uint16_t effect  = borg_spell_effect_ratings[i].effect;
        const int      subtype = borg_spell_effect_ratings[i].subtype;
        if (borg_class_spell_has_effect(spell, effect, subtype)) {
            *rating     = borg_spell_effect_ratings[i].rating;
            *spell_enum = borg_spell_effect_ratings[i].spell;
            return true;
        }
    }

    if (borg_class_spell_has_effect(spell, EF_TOUCH, PROJ_MAKE_DOOR)) {
        *rating     = 65;
        *spell_enum = DOOR_CREATION;
        return true;
    }

    if (borg_class_spell_has_effect(spell, EF_RESTORE_EXP, -1)) {
        *rating     = 75;
        *spell_enum = REMEMBRANCE;
        return true;
    }
    return false;
}

/*
 * initialize the spell data
 */
static void borg_init_spell(borg_magic *spells, int spell_num)
{
    borg_magic               *spell  = &spells[spell_num];
    const struct class_spell *cspell = spell_by_index(player, spell_num);
    const borg_spell_rating  *rating = borg_find_spell_rating(cspell->name);
    uint8_t                   effect_rating;
    enum borg_spells          effect_spell;
    bool                      has_effect_rating
        = !rating && borg_find_spell_effect_rating(
                         cspell, &effect_rating, &effect_spell);

    /* Spells the borg has no code for get no rating and are never cast */
    spell->rating = rating ? rating->rating : (has_effect_rating ? effect_rating : 0);
    spell->name         = cspell->name;
    spell->spell_enum
        = rating ? rating->spell_enum : (has_effect_rating ? effect_spell : NO_SPELL);
    spell->level        = cspell->slevel;
    spell->book_offset  = borg_get_book_offset(cspell->sidx);
    spell->effect_index = cspell->effect->index;
    spell->power        = cspell->smana;
    spell->sfail        = cspell->sfail;
    spell->status       = spell_okay_to_cast(player, spell_num);
    spell->times        = 0;
    spell->probe_fail_rate = 100;
    spell->book         = cspell->bidx;
    spell->target       = BORG_SPELL_TARGET_NONE;

    if (spell_needs_aim(spell_num))
        spell->target = BORG_SPELL_TARGET_AIM;
    else if (borg_class_spell_has_effect(cspell, EF_IDENTIFY, -1))
        spell->target = BORG_SPELL_TARGET_IDENTIFY;
    else if (borg_class_spell_has_effect(cspell, EF_RECHARGE, -1))
        spell->target = BORG_SPELL_TARGET_RECHARGE;
    else if (borg_class_spell_has_effect(cspell, EF_BRAND_AMMO, -1))
        spell->target = BORG_SPELL_TARGET_BRAND_AMMO;
    else if (borg_class_spell_has_effect(cspell, EF_ENCHANT, ENCH_TOAC))
        spell->target = BORG_SPELL_TARGET_ENCHANT_ARMOUR;
    else if (borg_class_spell_has_effect(cspell, EF_ENCHANT, -1))
        spell->target = BORG_SPELL_TARGET_ENCHANT_WEAPON;
    else if (borg_class_spell_has_effect(cspell, EF_BANISH, -1))
        spell->target = BORG_SPELL_TARGET_MONSTER_TYPE;
}

/*
 * Prepare a book
 */
void borg_prepare_book_info(void)
{
    size_t n = 0;

    switch (player->class->cidx) {
    case CLASS_MAGE:
        borg_add_rating_table(&n, borg_spell_ratings_MAGE,
            N_ELEMENTS(borg_spell_ratings_MAGE));
        borg_add_rating_table(&n, borg_spell_ratings_SHARED_FALLBACK,
            N_ELEMENTS(borg_spell_ratings_SHARED_FALLBACK));
        break;
    case CLASS_ROGUE:
        borg_add_rating_table(&n, borg_spell_ratings_ROGUE,
            N_ELEMENTS(borg_spell_ratings_ROGUE));
        borg_add_rating_table(&n, borg_spell_ratings_MAGE,
            N_ELEMENTS(borg_spell_ratings_MAGE));
        borg_add_rating_table(&n, borg_spell_ratings_SHARED_FALLBACK,
            N_ELEMENTS(borg_spell_ratings_SHARED_FALLBACK));
        break;
    case CLASS_RANGER:
        borg_add_rating_table(&n, borg_spell_ratings_RANGER,
            N_ELEMENTS(borg_spell_ratings_RANGER));
        borg_add_rating_table(&n, borg_spell_ratings_MAGE,
            N_ELEMENTS(borg_spell_ratings_MAGE));
        borg_add_rating_table(&n, borg_spell_ratings_SHARED_FALLBACK,
            N_ELEMENTS(borg_spell_ratings_SHARED_FALLBACK));
        break;
    case CLASS_PRIEST:
        borg_add_rating_table(&n, borg_spell_ratings_PRIEST,
            N_ELEMENTS(borg_spell_ratings_PRIEST));
        borg_add_rating_table(&n, borg_spell_ratings_PALADIN,
            N_ELEMENTS(borg_spell_ratings_PALADIN));
        borg_add_rating_table(&n, borg_spell_ratings_MAGE,
            N_ELEMENTS(borg_spell_ratings_MAGE));
        borg_add_rating_table(&n, borg_spell_ratings_SHARED_FALLBACK,
            N_ELEMENTS(borg_spell_ratings_SHARED_FALLBACK));
        break;
    case CLASS_PALADIN:
        borg_add_rating_table(&n, borg_spell_ratings_PALADIN,
            N_ELEMENTS(borg_spell_ratings_PALADIN));
        borg_add_rating_table(&n, borg_spell_ratings_PRIEST,
            N_ELEMENTS(borg_spell_ratings_PRIEST));
        borg_add_rating_table(&n, borg_spell_ratings_MAGE,
            N_ELEMENTS(borg_spell_ratings_MAGE));
        borg_add_rating_table(&n, borg_spell_ratings_SHARED_FALLBACK,
            N_ELEMENTS(borg_spell_ratings_SHARED_FALLBACK));
        break;
    default:
        break;
    }
    borg_rating_table_count = n;

    if (borg_magics) {
        mem_free(borg_magics);
        borg_magics = NULL;
    }

    if (player->class->magic.total_spells == 0)
        return;

    borg_magics
        = mem_zalloc(player->class->magic.total_spells * sizeof(borg_magic));

    for (int spell = 0; spell < player->class->magic.total_spells; spell++) {
        borg_init_spell(borg_magics, spell);
    }
}

#endif
