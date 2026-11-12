#include "Gauntlet.h"
#include "Character.h"
#include "Archer.h"
#include "Samurai.h"
#include "Healer.h"
#include "Psychic.h"

#include <cstdlib>
#include <ctime>

//constructor
Gauntlet::Gauntlet(std::unique_ptr<Character> playerCharacter) {
    player = std::move(playerCharacter);
    currentFightNumber = 1;
    skillPointsAvailable = 0;
    currentEnemy = generateEnemy(currentFightNumber);
    createCurrentBattle();
}

void Gauntlet::onFightLost() {
    if (!currentBattle) {
        createCurrentBattle();
        return;
    }
    currentBattle->startBattle(); // retry the same enemy and fight number
}


bool Gauntlet::isRunComplete() const {
    return currentFightNumber > TOTAL_FIGHTS;
}

void Gauntlet::createCurrentBattle() {
    if (isRunComplete() || !currentEnemy) {
        currentBattle.reset();
        return;
    }

    currentBattle = std::make_unique<Battle>(player.get(), currentEnemy.get());
    currentBattle->startBattle();
}

bool Gauntlet::resolveCurrentBattle() {
    if (!currentBattle || !currentBattle->isBattleOver()) return false;

    if (currentBattle->checkResult() == BattleResult::PLAYER_WIN) {
        onFightWon();
    } else {
        onFightLost();
    }
    return true;
}

bool Gauntlet::unlockPlayerSkill(int skillId) {
    return player->unlockSkill(skillId, skillPointsAvailable);
}

bool Gauntlet::changePlayerClass(ClassType newClass) {
    if (!player || player->getClassType() == newClass) return false;

    const std::string playerName = player->getName();
    const int playerLevel = player->getLevel();
    std::unique_ptr<Character> replacement;
    switch (newClass) {
        case ClassType::SAMURAI: replacement = std::make_unique<Samurai>(playerName, playerLevel); break;
        case ClassType::PYSCHIC: replacement = std::make_unique<Psychic>(playerName, playerLevel); break;
        case ClassType::ARCHER: replacement = std::make_unique<Archer>(playerName, playerLevel); break;
        case ClassType::HEALER: replacement = std::make_unique<Healer>(playerName, playerLevel); break;
    }

    // Keep the gauntlet's accumulated stat growth and current best equipment.
    for (int wonFights = 0; wonFights < currentFightNumber - 1; ++wonFights) {
        replacement->applyWinGrowth(WIN_ATTACK_GAIN, WIN_DEFENSE_GAIN, WIN_HP_GAIN);
    }

    currentBattle.reset(); // Battle only borrows the player pointer.
    player = std::move(replacement);
    loot.equipBestLoadout(*player, getCarryCapacity());
    createCurrentBattle();
    return true;
}

bool Gauntlet::restoreRunState(int fightNumber, int availablePoints,
                               const std::vector<int>& unlockedSkillIds,
                               std::vector<LootItem> savedInventory) {
    if (fightNumber < 1 || fightNumber > TOTAL_FIGHTS || availablePoints < 0 ||
        unlockedSkillIds.size() > 4 || savedInventory.size() > 12) return false;

    std::vector<bool> requested(4, false);
    for (int skillId : unlockedSkillIds) {
        if (skillId < 0 || skillId >= static_cast<int>(requested.size()) || requested[skillId])
            return false;
        requested[skillId] = true;
    }

    int pointPool = availablePoints;
    for (SkillNode* node : player->getSkillTree().getAllNodes()) {
        if (requested[node->skillId] && !player->isSkillUnlocked(node->skillId))
            pointPool += node->pointCost;
    }
    for (SkillNode* node : player->getSkillTree().getAllNodes()) {
        if (requested[node->skillId] && !player->isSkillUnlocked(node->skillId) &&
            !player->unlockSkill(node->skillId, pointPool)) return false;
    }
    if (pointPool != availablePoints) return false;

    currentBattle.reset();
    currentFightNumber = fightNumber;
    skillPointsAvailable = pointPool;
    player->setLevel(fightNumber);
    for (int wonFights = 0; wonFights < fightNumber - 1; ++wonFights)
        player->applyWinGrowth(WIN_ATTACK_GAIN, WIN_DEFENSE_GAIN, WIN_HP_GAIN);

    loot.restoreInventory(std::move(savedInventory));
    loot.equipBestLoadout(*player, getCarryCapacity());
    currentEnemy = generateEnemy(currentFightNumber);
    createCurrentBattle();
    return true;
}

const SkillTree& Gauntlet::getPlayerSkillTree() const {
    return player->getSkillTree();
}

void Gauntlet::startNextFight() {
    if (!isRunComplete()) createCurrentBattle();
}

void Gauntlet::onFightWon()
{
    // Apply automatic stat growth
    player->applyWinGrowth(WIN_ATTACK_GAIN, WIN_DEFENSE_GAIN, WIN_HP_GAIN);
    player->setLevel(player->getLevel() + 1);

    // Award skill points (existing logic - adjust to match however you implement getSkillPointsForFight)
    skillPointsAvailable += getSkillPointsForFight(currentFightNumber);

    currentFightNumber++;

    // Loot: Bloom filter avoids repeat drops, knapsack picks the best loadout
    lastDrops = loot.rollDrops(2);
    loot.equipBestLoadout(*player, getCarryCapacity());

    if (!isRunComplete()) {
        currentBattle.reset();
        currentEnemy = generateEnemy(currentFightNumber);
        createCurrentBattle();
    } else {
        currentBattle.reset();
    }
}

int Gauntlet::getEnemyLevelForFight(int fightNumber) const
{
    int enemyLevel = ((fightNumber - 1) / 2) + 1;
    return enemyLevel;
}

int Gauntlet::getSkillPointsForFight(int fightNumber) const
{
    int skillPoints = 0;
    if (fightNumber >= 1 && fightNumber <= 5)
    {
        skillPoints = 1;
    }
    else
    {
        skillPoints = 2;
    }
    return skillPoints;
}

std::unique_ptr<Character> Gauntlet::generateEnemy(int fightNumber)
{
    int randomChoice = rand() % 4;

    std::unique_ptr<Character> enemy;

    switch (randomChoice)
    {
    case 0:
        enemy = std::make_unique<Samurai>("Enemy Samurai");
        break;
    case 1:
        enemy = std::make_unique<Psychic>("Enemy Psychic");
        break;
    case 2:
        enemy = std::make_unique<Archer>("Enemy Archer");
        break;
    case 3:
        enemy = std::make_unique<Healer>("Enemy Healer");
        break;
    }

    int enemyLevel = getEnemyLevelForFight(fightNumber);

    enemy->setLevel(enemyLevel);

    int scaledMaxHp = enemy->getMaxHp() + (enemyLevel - 1) * ENEMY_HP_GAIN;
    int scaledAttack = enemy->getAttackPower() + (enemyLevel - 1) * ENEMY_ATTACK_GAIN;
    int scaledDefense = enemy->getDefense() + (enemyLevel - 1) * ENEMY_DEFENSE_GAIN;

    enemy->scaleStats(scaledMaxHp, scaledAttack, scaledDefense);
    return enemy;
}
