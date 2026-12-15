#pragma once
#include <array>
#include <cstdint>

namespace meta {
enum class Tab { Offense, Defense, Economy, Elements };
enum class Power : std::size_t {
    Damage, Speed, Range, Critical, CriticalDamage, Health, Regen, Barrier, Traps,
    Gold, Kill, Wave, Discount, Element, Duration, Reaction, Infusion, Count
};
struct Definition {
    Tab tab;
    const char* name;
    const char* description;
    const char* unit;
    int step, limit;
};
inline constexpr int regenPeriod = 10;
inline constexpr std::array<Definition,static_cast<std::size_t>(Power::Count)> powers{{
    {Tab::Offense,"Damage","Tower hit damage","%",2,10},
    {Tab::Offense,"Attack Speed","Shots per second","%",2,10},
    {Tab::Offense,"Range","Tower reach","%",2,5},
    {Tab::Offense,"Critical Chance","Chance per hit"," pp",1,5},
    {Tab::Offense,"Critical Damage","Critical multiplier","%",5,5},
    {Tab::Defense,"Maximum HP","Starting and max HP"," HP",1,6},
    {Tab::Defense,"Regeneration","Heal every 10 waves"," HP",1,3},
    {Tab::Defense,"Barricade HP","Barricade durability","%",5,5},
    {Tab::Defense,"Trap Effectiveness","Damage, slow or freeze","%",3,5},
    {Tab::Economy,"Starting Gold","Coins on start"," coins",10,10},
    {Tab::Economy,"Kill Reward","Coins per kill","%",2,10},
    {Tab::Economy,"Wave Reward","Coins per wave","%",3,5},
    {Tab::Economy,"Build Discount","Tower and trap cost","%",1,10},
    {Tab::Elements,"Elemental Damage","Infused tower damage","%",3,5},
    {Tab::Elements,"Effect Duration","Infused status time","%",3,5},
    {Tab::Elements,"Reaction Damage","Tower reaction damage","%",4,5},
    {Tab::Elements,"Infusion Chance","Infused hits only"," pp",1,5}
}};
constexpr std::uint64_t cost(int level) { return static_cast<std::uint64_t>(level)+1; }

struct Levels {
    std::array<int,powers.size()> values{};
    int bonus(Power p) const {
        const auto i = static_cast<std::size_t>(p);
        return values[i]*powers[i].step;
    }
    std::uint64_t invested() const {
        std::uint64_t sum = 0;
        for (int level : values)
            for (int i=0;i<level;++i) sum += cost(i);
        return sum;
    }
};
}
