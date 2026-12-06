/* ===========================================================================
   dungeon_delve.cpp

   Dungeon Delve -- encounter engine.

   Started this as a weekend thing to test the combat math and it sort of
   became the whole game. It works. Ship it.

   TODO (someday):
     - split this file up
     - the loot thing is weird sometimes, look at it
     - save files break if you rename a hero, don't rename heroes

   -- B.R.
   =========================================================================== */

#include "dungeon_delve.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <memory>
#include <iomanip>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

/* ---------------------------------------------------------------------------
   Polymorphic descriptions and roster.
   --------------------------------------------------------------------------- */

void Hero::describe(std::ostream& out) const
{
    out << "  [Hero]     " << std::left << std::setw(13) << name
        << hp << "/" << max_hp << " HP   combatant\n";
}

void Monster::describe(std::ostream& out) const
{
    out << "  [Monster]  " << std::left << std::setw(13) << name
        << hp << "/" << max_hp << " HP   combatant, lootable\n";
}

void Merchant::describe(std::ostream& out) const
{
    out << "  [Merchant] " << std::left << std::setw(13) << name
        << "--          lootable\n";
}

void describe_as(const Describable& item, std::ostream& out)
{
    item.describe(out);
}

int inspect_combatant(const Combatant& item)
{
    return item.hp;
}

const char* inspect_lootable(const Lootable& item)
{
    return item.loot_kind();
}

void Roster::describe_all(std::ostream& out) const
{
    out << "roster.describe_all()\n";
    for (const Entity* entity : entities_)
        entity->describe(out);
}

void print_roster_demo()
{
    HeroPtr ash = make_hero("Ash", 100, 10, 3);
    MonsterPtr kobold = make_monster("Kobold", "kobold", 12, 4, 1, 6, make_bite_ability());
    MerchantPtr yarrow = make_merchant("Old Yarrow", 400, 35);

    Roster roster;
    roster.add(*ash);
    roster.add(*kobold);
    roster.add(*yarrow);
    roster.describe_all(std::cout);

    const Describable* hero_entity = static_cast<const Describable*>(
        static_cast<const Entity*>(ash.get()));
    const Describable* hero_combatant = static_cast<const Describable*>(
        static_cast<const Combatant*>(ash.get()));
    const Describable* monster_entity = static_cast<const Describable*>(
        static_cast<const Entity*>(kobold.get()));
    const Describable* monster_combatant = static_cast<const Describable*>(
        static_cast<const Combatant*>(kobold.get()));
    const Describable* monster_lootable = static_cast<const Describable*>(
        static_cast<const Lootable*>(kobold.get()));
    const Describable* merchant_entity = static_cast<const Describable*>(
        static_cast<const Entity*>(yarrow.get()));
    const Describable* merchant_lootable = static_cast<const Describable*>(
        static_cast<const Lootable*>(yarrow.get()));
    const bool one_shared_base = hero_entity == hero_combatant
        && monster_entity == monster_combatant
        && monster_entity == monster_lootable
        && merchant_entity == merchant_lootable;
    std::cout << (one_shared_base
        ? "  (one Describable subobject per entity, not two)\n"
        : "  ERROR: duplicate Describable subobject\n");
}

/* ---------------------------------------------------------------------------
   RNG. Rolled our own so the numbers are the same on every machine, which
   matters because the designers balance encounters against specific seeds.
   --------------------------------------------------------------------------- */

static unsigned g_seed = 1337u;

void dd_seed(unsigned s)
{
    g_seed = s;
}

int dd_rand()
{
    g_seed = g_seed * 1103515245u + 12345u;
    return (int)((g_seed >> 16) & 0x7FFF);
}

/* NOTE: this is inclusive on both ends. */
int dd_rand_range(int lo, int hi)
{
    if (hi <= lo) return lo;
    return lo + dd_rand() % (hi - lo + 1);
}

int roll_dice(int count, int sides)
{
    int total = 0;
    for (int i = 0; i < count; i++)
        total += dd_rand_range(1, sides);
    return total;
}

/* ---------------------------------------------------------------------------
   The loot table.

   This is a plain C array on purpose -- the content team edits it by hand in
   a text editor and they do not want it moved into a database or a map or
   anything clever. Leave it alone.
   --------------------------------------------------------------------------- */

#define LOOT_COUNT 12

static const char* LOOT_TABLE[LOOT_COUNT] = {
    "Rusted Dagger",
    "Cracked Buckler",
    "Mouldy Rations",
    "Copper Ring",
    "Tin Whistle",
    "Bent Lockpick",
    "Waterlogged Scroll",
    "Chipped Whetstone",
    "Iron Spur",
    "Glass Eye",
    "Knotted Rope",
    "Tarnished Locket"
};

static int LOOT_VALUE[LOOT_COUNT] = {
    4, 6, 1, 12, 3, 8, 15, 5, 7, 2, 3, 20
};

/* ---------------------------------------------------------------------------
   Allocation helpers.
   --------------------------------------------------------------------------- */

HeroPtr make_hero(const char* name, int hp, int strength, int armor)
{
   auto h = std::make_unique<Hero>();
    std::strncpy(h->name, name, 31);
    h->name[31] = '\0';
    h->hp       = hp;
    h->max_hp   = hp;
    h->strength = strength;
    h->armor    = armor;
    h->gold     = 0;
    h->xp       = 0;
    h->level    = 1;
    h->potions  = 2;
   return h;
}

MonsterPtr make_monster(const char* name, const char* species,
                        int hp, int strength, int armor, int gold_drop,
                        std::shared_ptr<const Ability> ability, int summon_budget)
{
    if (!ability)
        throw std::invalid_argument("a monster must have an ability");

    auto m = std::make_unique<Monster>();
    std::strncpy(m->name, name, 31);
    m->name[31] = '\0';
    std::strncpy(m->species, species, 23);
    m->species[23] = '\0';
    m->hp            = hp;
    m->max_hp        = hp;
    m->strength      = strength;
    m->armor         = armor;
    m->gold_drop     = gold_drop;
    m->ability       = std::move(ability);
    m->is_dead       = 0;
    m->summon_budget = summon_budget;
    return m;
}


MerchantPtr make_merchant(const char* name, int gold, int markup)
{
    auto mer = std::make_unique<Merchant>();
    std::strncpy(mer->name, name, 31);
    mer->name[31]       = '\0';
    mer->gold           = gold;
    mer->markup_percent = markup;
    mer->stock_count    = 0;
    for (int i = 0; i < 8; i++)
        mer->stock_tags[i] = -1;
    return mer;
}

/* ---------------------------------------------------------------------------
   Loot.
   --------------------------------------------------------------------------- */

/* Used by the display code and by the content team's export script. */
const char* loot_at(int i)
{
    if (i < 0 || i >= LOOT_COUNT) return nullptr;
    return LOOT_TABLE[i];
}

int loot_count()
{
    return LOOT_COUNT;
}

const char* roll_loot()
{
    int idx = dd_rand_range(0, LOOT_COUNT - 1);
    return LOOT_TABLE[idx];
}

int loot_value_of(const char* loot_name)
{
    if (loot_name == nullptr) return 0;

    // Build the lookup index once while leaving the content team's raw arrays
    // exactly as they are. Subsequent name lookups use std::map::find.
    static const std::map<std::string, int> loot_index = [] {
        std::map<std::string, int> index;
        for (int i = 0; i < LOOT_COUNT; ++i)
            index.emplace(LOOT_TABLE[i], LOOT_VALUE[i]);
        return index;
    }();

    const auto found = loot_index.find(loot_name);
    return found == loot_index.end() ? 0 : found->second;
}

/* ---------------------------------------------------------------------------
   Damage.
   --------------------------------------------------------------------------- */

int compute_raw_damage(int strength, int dice_count, int dice_sides)
{
    return strength + roll_dice(dice_count, dice_sides);
}

int apply_armor(int raw_damage, int armor)
{
    int out = raw_damage - armor;
    if (out < 1) out = 1;
    return out;
}

int apply_damage_to_monster(Monster& m, int incoming)
{
    int final_damage = apply_armor(incoming, m.armor);

    m.hp -= final_damage;
    if (m.hp <= 0) {
        m.hp = 0;
        m.is_dead = 1;
    }
    return final_damage;
}

int apply_damage_to_hero(Hero& h, int incoming)
{
    int final_damage = apply_armor(incoming, h.armor);

    h.hp -= final_damage;
    if (h.hp < 0) h.hp = 0;
    return final_damage;
}

/* Hero swings at a monster. Returns the damage that landed. */
int resolve_attack_on_monster(Hero& attacker, Monster& target)
{
    int raw_damage = compute_raw_damage(attacker.strength, 3, 6);
    return apply_damage_to_monster(target, raw_damage);
}

/* Monster swings at the hero. Returns the damage that landed. */
int resolve_attack_on_hero(Monster& attacker, Hero& target)
{
    int raw_damage = compute_raw_damage(attacker.strength, 2, 6);
    int final_damage = apply_damage_to_hero(target, raw_damage);
    return final_damage;
}

/* ---------------------------------------------------------------------------
   Polymorphic ability resolution. Failures are wrapped here so callers can
   add encounter context without losing the original exception.
   --------------------------------------------------------------------------- */

int resolve_ability(const Ability& ability, Monster& self, Hero& hero,
                    Wave& wave, int verbose)
{
    try {
        return ability.apply(self, hero, wave, verbose);
    } catch (const std::exception&) {
        std::throw_with_nested(AbilityResolutionError(
            std::string("ability '") + ability.describe() + "' failed for " + self.name));
    } catch (...) {
        std::throw_with_nested(AbilityResolutionError(
            std::string("ability '") + ability.describe() + "' failed for " + self.name));
    }
}

/* ---------------------------------------------------------------------------
   Bestiary lookup.
   --------------------------------------------------------------------------- */

Monster* find_in_bestiary(Bestiary& bestiary, const char* species)
{
    if (species == nullptr) return nullptr;
    auto it = bestiary.find(species);
    return it == bestiary.end() ? nullptr : raw(it->second);
}

int count_species_in_bestiary(Bestiary& bestiary, const char* species)
{
    if (species == nullptr) return 0;
    return bestiary.find(species) == bestiary.end() ? 0 : 1;
}

Bestiary build_bestiary()
{
    Bestiary b;
    auto add = [&b](MonsterPtr monster) {
        b.emplace(monster->species, std::move(monster));
    };
    add(make_monster("Kobold",      "kobold",    12,  4, 1,  6, make_bite_ability()));
    add(make_monster("Goblin",      "goblin",    10,  3, 0,  5, make_flail_ability()));
    add(make_monster("Cave Bat",    "bat",        5,  2, 0,  1, make_bite_ability()));
    add(make_monster("Hex Adept",   "adept",     14,  3, 1, 11, make_hex_ability()));
    add(make_monster("Bone Priest", "priest",    16,  4, 2, 14, make_mend_ability()));
    add(make_monster("Warg",        "warg",      18,  6, 1, 10, make_cleave_ability()));
    add(make_monster("Brood Mother","brood",     22,  5, 2, 18, make_summon_ability(), 1));
    add(make_monster("Shield Ogre", "ogre",      26,  7, 3, 21, make_guard_ability()));
    add(make_monster("Pack Leader", "packleader",20,  5, 1, 16, make_rally_ability()));
    add(make_monster("Shatter Knight", "shatter", 24, 6, 2, 22, make_shatter_ability()));
    return b;
}

MonsterPtr spawn_from_bestiary(Bestiary& bestiary, const char* species)
{
    Monster* proto = find_in_bestiary(bestiary, species);
    if (proto == nullptr) return MonsterPtr{};

    return make_monster(proto->name, proto->species, proto->max_hp,
                        proto->strength, proto->armor, proto->gold_drop,
                        proto->ability, proto->summon_budget);
}

/* ---------------------------------------------------------------------------
   Encounter waves.
   --------------------------------------------------------------------------- */

int wave_is_cleared(Wave& wave)
{
    for (size_t i = 0; i < wave.size(); i++) {
        if (!wave[i]->is_dead) return 0;
    }
    return 1;
}

int living_in_wave(Wave& wave)
{
    int n = 0;
    for (size_t i = 0; i < wave.size(); i++) {
        if (!wave[i]->is_dead) n++;
    }
    return n;
}

/* The outer layer handles a failure after resolve_ability has wrapped it.
   Keeping this outside the loop leaves the dispatch path as one virtual call. */
static int resolve_ability_safely(const Ability& ability, Monster& self,
                                  Hero& hero, Wave& wave, int verbose) noexcept
{
    try {
        return resolve_ability(ability, self, hero, wave, verbose);
    } catch (const AbilityResolutionError& error) {
        if (verbose)
            std::printf("  %s's %s failed: %s\n", self.name,
                        ability.describe(), error.what());
        return 0;
    }
}

/* Every living monster in the wave takes its turn against the hero.
   Returns the total damage the wave dealt this round. */
int run_monster_round(Wave& wave, Hero& hero, int verbose,
                      std::vector<std::string>* acted_names)
{
    int total = 0;

<<<<<<< HEAD
    // Index-based traversal remains valid if a summon grows and reallocates the wave.
    for (size_t i = 0; i < wave.size(); ++i) {
=======
    for (size_t i = 0; i < wave.size(); i++) {
>>>>>>> origin/main
        Monster* m = raw(wave[i]);

        if (m->is_dead) continue;
        if (hero.hp <= 0) break;

        if (acted_names != nullptr)
            acted_names->push_back(std::string(m->name));

        total += resolve_ability_safely(*m->ability, *m, hero, wave, verbose);
    }

    return total;
}

/* Hero attacks the first living monster. */
int run_hero_round(Wave& wave, Hero& hero, int verbose)
{
    for (size_t i = 0; i < wave.size(); i++) {
        Monster* m = raw(wave[i]);

        if (m->is_dead) continue;

        int dealt = resolve_attack_on_monster(hero, *m);

        if (verbose) {
            std::printf("  %s strikes %s ........... %d damage\n",
                        hero.name, m->name, dealt);
            if (m->is_dead)
                std::printf("  %s falls.\n", m->name);
        }

        return dealt;
    }

    return 0;
}

/* ---------------------------------------------------------------------------
   The encounter loop.
   --------------------------------------------------------------------------- */

int run_encounter(Hero& hero, Wave& wave, int verbose)
{
    int round = 1;

    if (verbose) {
        std::printf("\n");
        std::printf("--- ENCOUNTER: %d monster(s) ---\n", living_in_wave(wave));
    }

    while (hero.hp > 0 && !wave_is_cleared(wave) && round <= 40) {

        if (verbose)
            std::printf("\n[round %d]\n", round);

        run_hero_round(wave, hero, verbose);

        if (wave_is_cleared(wave)) break;

        run_monster_round(wave, hero, verbose, nullptr);

        round++;
    }

    if (hero.hp <= 0) {
        if (verbose) std::printf("\n%s has fallen.\n", hero.name);
        return 0;
    }

    int gold = 0;
    for (size_t i = 0; i < wave.size(); i++) {
        if (wave[i]->is_dead)
            gold += wave[i]->gold_drop;
    }

    hero.gold += gold;
    hero.xp   += gold * 2;

    const char* drop = roll_loot();

    if (verbose) {
        std::printf("\nWave cleared.\n");
        std::printf("  gold ...... %d\n", gold);
        std::printf("  loot ...... %s (worth %d)\n", drop, loot_value_of(drop));
    }

    return 1;
}

/* ---------------------------------------------------------------------------
   Levelling.
   --------------------------------------------------------------------------- */

int xp_for_next_level(int level)
{
    return level * 100;
}

void check_level_up(Hero& h, int verbose)
{
    while (h.xp >= xp_for_next_level(h.level)) {
        h.xp -= xp_for_next_level(h.level);
        h.level++;
        h.max_hp   += 10;
        h.hp        = h.max_hp;
        h.strength += 2;

        if (verbose)
            std::printf("\n*** %s reaches level %d ***\n", h.name, h.level);
    }
}

/* ---------------------------------------------------------------------------
   The merchant.
   --------------------------------------------------------------------------- */

int merchant_price(Merchant& mer, int base_value)
{
    return base_value + (base_value * mer.markup_percent) / 100;
}

void visit_merchant(Merchant& mer, Hero& hero, int verbose)
{
    int potion_price = merchant_price(mer, 15);

    if (verbose) {
        std::printf("\n--- %s's stall ---\n", mer.name);
        std::printf("  potion ..... %d gold (you have %d)\n",
                    potion_price, hero.gold);
    }

    while (hero.gold >= potion_price && hero.potions < 5) {
        hero.gold -= potion_price;
        hero.potions++;
        mer.gold  += potion_price;
        if (verbose)
            std::printf("  bought a potion. potions=%d gold=%d\n",
                        hero.potions, hero.gold);
    }
}

void quaff_potion(Hero& h, int verbose)
{
    if (h.potions <= 0) return;
    h.potions--;
    int healed = roll_dice(3, 6);
    h.hp += healed;
    if (h.hp > h.max_hp) h.hp = h.max_hp;
    if (verbose)
        std::printf("  %s drinks a potion ....... +%d HP\n", h.name, healed);
}

/* ---------------------------------------------------------------------------
   Save and load. Plain text, one field per line, order matters.
   Renaming a hero breaks old saves. Don't rename heroes.
   --------------------------------------------------------------------------- */

int save_hero(Hero& h, const char* path)
{
    FILE* f = std::fopen(path, "w");
    if (f == nullptr) return 0;

    std::fprintf(f, "%s\n", h.name);
    std::fprintf(f, "%d\n", h.hp);
    std::fprintf(f, "%d\n", h.max_hp);
    std::fprintf(f, "%d\n", h.strength);
    std::fprintf(f, "%d\n", h.armor);
    std::fprintf(f, "%d\n", h.gold);
    std::fprintf(f, "%d\n", h.xp);
    std::fprintf(f, "%d\n", h.level);
    std::fprintf(f, "%d\n", h.potions);

    std::fclose(f);
    return 1;
}

HeroPtr load_hero(const char* path)
{
    FILE* f = std::fopen(path, "r");
    if (f == nullptr) return HeroPtr{};

   auto h = std::make_unique<Hero>();
    char line[64];

   if (std::fgets(line, 64, f) == nullptr) { std::fclose(f); return HeroPtr{}; }
    size_t n = std::strlen(line);
    if (n > 0 && line[n - 1] == '\n') line[n - 1] = '\0';
    std::strncpy(h->name, line, 31);
    h->name[31] = '\0';

    std::fscanf(f, "%d", &h->hp);
    std::fscanf(f, "%d", &h->max_hp);
    std::fscanf(f, "%d", &h->strength);
    std::fscanf(f, "%d", &h->armor);
    std::fscanf(f, "%d", &h->gold);
    std::fscanf(f, "%d", &h->xp);
    std::fscanf(f, "%d", &h->level);
    std::fscanf(f, "%d", &h->potions);

    std::fclose(f);
    return h;
}

/* ---------------------------------------------------------------------------
   Display. Printing is done wherever it is convenient.
   --------------------------------------------------------------------------- */

void print_banner()
{
    for (int i = 0; i < 64; i++) std::printf("=");
    std::printf("\n");
    std::printf("  D U N G E O N   D E L V E\n");
    for (int i = 0; i < 64; i++) std::printf("=");
    std::printf("\n");
}

void print_hero(Hero& h)
{
    std::printf("\n%s  --  level %d\n", h.name, h.level);
    std::printf("  HP ......... %d / %d\n", h.hp, h.max_hp);
    std::printf("  STR ........ %d\n", h.strength);
    std::printf("  ARMOR ...... %d\n", h.armor);
    std::printf("  GOLD ....... %d\n", h.gold);
    std::printf("  XP ......... %d / %d\n", h.xp, xp_for_next_level(h.level));
    std::printf("  POTIONS .... %d\n", h.potions);
}

void print_wave(Wave& wave)
{
    std::printf("\nWave:\n");
    for (size_t i = 0; i < wave.size(); i++) {
        std::printf("  %-14s %-11s %3d/%-3d HP  str %-2d  armor %-2d  %s\n",
                    wave[i]->name, wave[i]->species,
                    wave[i]->hp, wave[i]->max_hp,
                    wave[i]->strength, wave[i]->armor,
                    wave[i]->ability->describe());
    }
}

void print_bestiary(Bestiary& bestiary)
{
    std::printf("\nBestiary (%d entries):\n", (int)bestiary.size());
    for (const auto& entry : bestiary) {
        const Monster& monster = *entry.second;
        std::printf("  %-14s %-11s %3d HP  str %-2d  armor %-2d  gold %-3d  %s\n",
                    monster.name, monster.species,
                    monster.max_hp, monster.strength,
                    monster.armor, monster.gold_drop,
                    monster.ability->describe());
    }
}

void print_loot_table()
{
    std::printf("\nLoot table (%d entries):\n", LOOT_COUNT);
    for (int i = 0; i < LOOT_COUNT; i++)
        std::printf("  %-22s %3d gold\n", LOOT_TABLE[i], LOOT_VALUE[i]);
}

/* ---------------------------------------------------------------------------
   The campaign.
   --------------------------------------------------------------------------- */

Wave build_wave(Bestiary& bestiary, const char* a, const char* b, const char* c)
{
    Wave wave;

    if (a != nullptr) {
        MonsterPtr m = spawn_from_bestiary(bestiary, a);
        if (raw(m) != nullptr) wave.push_back(std::move(m));
    }
    if (b != nullptr) {
        MonsterPtr m = spawn_from_bestiary(bestiary, b);
        if (raw(m) != nullptr) wave.push_back(std::move(m));
    }
    if (c != nullptr) {
        MonsterPtr m = spawn_from_bestiary(bestiary, c);
        if (raw(m) != nullptr) wave.push_back(std::move(m));
    }

    return wave;
}

int run_campaign(int verbose)
{
    print_banner();

    Bestiary    bestiary = build_bestiary();
    HeroPtr     hero_owner = make_hero("Ash", 100, 10, 3);
    MerchantPtr yarrow_owner = make_merchant("Old Yarrow", 400, 35);

    Hero&     hero = *hero_owner;          /* non-owning alias for readability */
    Merchant& yarrow = *yarrow_owner;      /* non-owning alias for readability */

    if (verbose) {
        print_hero(hero);
        print_bestiary(bestiary);
        print_loot_table();
    }

    const char* script[6][3] = {
        { "bat",        "bat",     nullptr      },
        { "goblin",     "kobold",  nullptr      },
        { "adept",      "goblin",  "bat"        },
        { "warg",       "kobold",  nullptr      },
        { "brood",      "goblin",  "bat"        },
        { "ogre",       "priest",  "packleader" }
    };

    int cleared = 0;

    for (int stage = 0; stage < 6; stage++) {

        Wave wave = build_wave(bestiary,
                               script[stage][0],
                               script[stage][1],
                               script[stage][2]);

        if (verbose) {
            std::printf("\n");
            for (int i = 0; i < 64; i++) std::printf("-");
            std::printf("\nSTAGE %d\n", stage + 1);
            print_wave(wave);
        }

        if (hero.hp < hero.max_hp / 3)
            quaff_potion(hero, verbose);

        int survived = run_encounter(hero, wave, verbose);

        if (!survived) {
            if (verbose) std::printf("\nRun over at stage %d.\n", stage + 1);
            return cleared;
        }

        cleared++;
        check_level_up(hero, verbose);

        if (stage == 2)
            visit_merchant(yarrow, hero, verbose);

        if (verbose) print_hero(hero);
    }

    if (verbose) {
        std::printf("\n");
        for (int i = 0; i < 64; i++) std::printf("=");
        std::printf("\n  %s clears the delve with %d gold.\n",
                    hero.name, hero.gold);
        for (int i = 0; i < 64; i++) std::printf("=");
        std::printf("\n");
    }

    save_hero(hero, "ash.save");

    return cleared;
}

/* ---------------------------------------------------------------------------
   main
   --------------------------------------------------------------------------- */

#ifndef DD_NO_MAIN
int main(int argc, char** argv)
{
    unsigned seed = 1337u;
    int verbose = 1;

    for (int i = 1; i < argc; i++) {
        if (std::strcmp(argv[i], "--quiet") == 0) {
            verbose = 0;
        } else if (std::strcmp(argv[i], "--seed") == 0 && i + 1 < argc) {
            seed = (unsigned)std::atoi(argv[i + 1]);
            i++;
        }
    }

    dd_seed(seed);

    print_roster_demo();
    int cleared = run_campaign(verbose);

    std::printf("\nstages cleared: %d / 6\n", cleared);
    return 0;
}
#endif
