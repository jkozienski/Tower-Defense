#pragma once
#include <algorithm>
#include <array>
#include <cmath>

enum class Difficulty { Easy, Medium, Hard };

enum class Element { None, Fire, Ice, Poison, Lightning };

enum class TrapKind { Slow, Barricade, Spike, Poison, Mine, Freeze, Count };

namespace balance {
namespace crystals {
inline constexpr int interval = 5;
// Exact half-point units for Easy, Medium and Hard.
inline constexpr std::array multipliers{2u,3u,4u};
inline constexpr unsigned denominator = 2;
}
namespace elements {
inline constexpr float burnSeconds = 4, poisonSeconds = 6, chillSeconds = 3;
inline constexpr float freezeSeconds = 1.5f, thawImmunity = 2, bossControl = 0.35f;
inline constexpr float chillSlow = 0.25f, shockSeconds = 3, shockBonus = 0.10f;
inline constexpr int freezeStacks = 3, poisonStacks = 5;
inline constexpr float period = 0.5f, chainRadius = 112;
inline constexpr int chainJumps = 2;
// Base HP per tick or secondary lightning hit.
inline constexpr int fireDamage = 2, poisonDamage = 1, chainDamage = 3;
}
namespace reactions {
inline constexpr double cooldown = 1, shatter = 1, thermal = .5, overload = .75;
inline constexpr double physicalBonus = .25, conductSeconds = 4;
inline constexpr double venomBonus = .25, venomExtension = 3;
inline constexpr int toxicHp = 8, trapImpactHp = 4, chainTargets = 3;
inline constexpr float radius = 112;
}
struct TrapSpec {
    const char* name;
    int price;
    float cooldown;
    int damage;
    float duration;
    int hp;
    float radius;
    int waves; // 0 for HP-based structures
};
// Seconds, HP and logical pixels. Poison damage is per tick.
inline constexpr std::array<TrapSpec,static_cast<std::size_t>(TrapKind::Count)> traps{{
    {"Slow Trap",40,0,0,0,0,0,1},
    {"Barricade",75,0,0,0,12,0,0},
    {"Spike Trap",60,1.15f,8,0,0,0,2},
    {"Poison Trap",90,1.5f,elements::poisonDamage,elements::poisonSeconds,0,0,2},
    {"Explosive Mine",50,0,28,0,0,112,1},
    {"Freeze Trap",120,4.5f,0,elements::freezeSeconds,0,0,2}
}};
constexpr const TrapSpec& trap(TrapKind k) { return traps[static_cast<std::size_t>(k)]; }
inline constexpr float slowFactor = 0.55f;
inline constexpr float poisonPeriod = elements::period;
inline constexpr float barricadeHitPeriod = 0.5f;
inline constexpr float queueSpacing = 46.f;

struct TowerStats { int price, damage, radius, delayMs; };
inline constexpr std::array<TowerStats,3> towers{{
    {50,3,120,425}, {125,13,176,758}, {225,7,158,200}
}};
inline constexpr float projectileSpeed = 700.f;
inline constexpr float towerTurnDegreesPerSecond = 720.f;
// Placement distances use logical pixels in the fixed SFML view.
inline constexpr float snapRadius = 34.f;
inline constexpr float snapHysteresis = 3.f;
inline constexpr float previewResponse = 46.f; // exponential decay per second
inline constexpr double tick = 1.0/120;
inline constexpr int breakSeconds = 30;
struct Profile {
    int hp, money, waveReward;
    int lengthMin, lengthMax, sitesMin, sitesMax, turnsMin, turnsMax;
    int count, speed, speedCap;
    double hpScale, growth, countGrowth;
};
inline constexpr std::array<Profile,3> profiles{{
    {14,520,22, 49,60,60,100,10,14, 7,140,185, 1.02,0.135,1.75},
    {10,500,20, 41,48,48,82,6,12,   8,150,195, 1.03,0.14,1.8},
    {8,490,18, 36,40,42,70,6,8,    8,152,205, 1.03,0.14,1.8}
}};
constexpr const Profile& profile(Difficulty level) { return profiles[static_cast<std::size_t>(level)]; }
struct EnemyStats { int hp, coins, score; float spacing; };
// Spawn order: medium, easy, hard. All move together to keep lanes separated.
inline constexpr std::array<EnemyStats,3> enemies{{
    {30,7,75,1.25f},{24,5,50,1.5f},{38,10,100,1.5f}
}};
inline constexpr double hpCurve = 0.009;
inline constexpr int speedStep = 2;
struct Wave {
    std::array<int,3> count, hp;
    float speed;
};
inline Wave wave(Difficulty level, int number) {
    auto& p = profile(level);
    const int n = number-1;
    const int total = p.count + static_cast<int>(std::round(p.countGrowth*n));
    const int heavy = total/4, medium = (total+1)/3;
    Wave result{{medium,total-medium-heavy,heavy},{},static_cast<float>(std::min(p.speedCap,p.speed+n*speedStep))};
    const double scale = p.hpScale*(1 + p.growth*n + hpCurve*n*n);
    for (std::size_t i = 0; i < enemies.size(); ++i)
        result.hp[i] = static_cast<int>(std::round(enemies[i].hp*scale));
    return result;
}
}

namespace upgrades {
enum Kind { Damage, Speed, Range, Critical, Bounty,
            FireInfusion, IceInfusion, PoisonInfusion, LightningInfusion,
            ElementalDamage, ReactionDamage, EffectDuration, Heal, Discount, Income, Capacity, Count };
struct Definition {
    const char* name;
    const char* icon;
    std::array<int,3> amounts;
    int cap;
};
inline constexpr int hpLimit = 20, minimumPrice = 10;
inline constexpr int criticalMultiplier = 2;
inline constexpr double extraCarrierChance = 0.035;
inline constexpr std::array weights{70,25,5};
inline constexpr std::array prices{balance::towers[0].price,balance::towers[1].price,balance::towers[2].price};
inline constexpr std::array<Definition, Count> definitions{{
    {"Damage",       "Projectile1", {3,5,12}, 300},
    {"Attack speed", "TurretLVL2",  {3,6,10}, 300},
    {"Range",        "TurretLVL1",  {5,10,15},60},
    {"Crit chance",  "TurretLVL3",  {2,5,10}, 100},
    {"Kill coins",   "Coin",        {5,10,20},100},
    {"Fire Infusion","Projectile1",{10,20,35},100},
    {"Ice Infusion","Projectile1",{10,20,35},100},
    {"Poison Infusion","Projectile1",{10,20,35},100},
    {"Lightning Infusion","Projectile1",{10,20,35},100},
    {"Elemental Damage","Projectile1",{5,10,20},300},
    {"Reaction Damage","Projectile1",{5,15,30},300},
    {"Effect Duration","Projectile1",{10,20,35},300},
    {"Restore HP",   "HPfull",      {1,2,3},  hpLimit},
    {"Build cost",   "Coin",        {3,5,10}, 40},
    {"Wave income",  "Coin",        {5,10,20},100},
    {"Max HP",       "HPfull",      {1,2,3},  hpLimit}
}};
static_assert(definitions[Critical].cap <= 100);
}
