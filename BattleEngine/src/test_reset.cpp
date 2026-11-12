#include <cassert>
#include "Samurai.h"

int main() {
    Samurai hero("Reset Check");

    hero.applyWinGrowth(2, 1, 8);
    const int persistentAttack = hero.getAttackPower();
    const int persistentDefense = hero.getDefense();

    hero.ironWill();
    assert(hero.getDefense() > persistentDefense);
    hero.berserk();
    assert(hero.getAttackPower() > persistentAttack);

    // Berserk removes its exact temporary bonus when its duration ends.
    hero.tickStatusEffects();
    hero.tickStatusEffects();
    hero.tickStatusEffects();
    assert(hero.getAttackPower() == persistentAttack);

    // Iron Will and any still-active temporary modifiers end between fights,
    // while permanent gauntlet growth remains.
    hero.resetForNewBattle();
    assert(hero.getAttackPower() == persistentAttack);
    assert(hero.getDefense() == persistentDefense);
    assert(hero.getMaxHp() == 128);

    hero.berserk();
    assert(hero.getAttackPower() > persistentAttack);
    hero.resetForNewBattle();
    assert(hero.getAttackPower() == persistentAttack);
    hero.tickStatusEffects();
    assert(hero.getAttackPower() == persistentAttack);

    return 0;
}
