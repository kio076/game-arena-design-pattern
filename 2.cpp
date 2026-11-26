#include <iostream>
#include <map>
#include <string>
#include <cstdlib> 
#include <ctime>   
using namespace std;

class GameManager {
private:
    string gameState;
    int score;
    int killCount;

    GameManager() {
        gameState = "Start";
        score = 0;
        killCount = 0;
    }

public:
    GameManager(const GameManager&) = delete;
    GameManager& operator=(const GameManager&) = delete;

    static GameManager& getInstance() {
        static GameManager instance;
        return instance;
    }

    void setGameState(string state) { gameState = state; }
    string getGameState() const { return gameState; }

    void addScore(int points) { score += points; }
    int getScore() const { return score; }

    void addKill() { killCount++; }
    int getKillCount() const { return killCount; }

    void showGameState() {
        cout << "[GameManager] State saat ini: " << gameState 
             << " | Score: " << score 
             << " | Killcount: " << killCount << endl;
    }
};

class Enemy {
protected:
    int hp;
    int bonusDamage;

public:
    Enemy(int initialHp) : hp(initialHp), bonusDamage(0) {}
    virtual ~Enemy() {}

    virtual string name() const = 0;
    virtual int baseAttackDamage() const = 0;
    virtual int scoreReward() const = 0;

    int attackDamage() const {
        return baseAttackDamage() + bonusDamage;
    }

    void applyWaveScaling(int wave) {
        for (int i = 1; i < wave; i++) {
            hp = (hp * 130) / 100;
        }
        int totalDmg = baseAttackDamage();
        for (int i = 1; i < wave; i++) {
            int nextDmg = (totalDmg * 120) / 100;
            if (nextDmg == totalDmg) {
                nextDmg++;
            }
            totalDmg = nextDmg;
        }
        bonusDamage = totalDmg - baseAttackDamage();
    }

    int getHp() const { return hp; }
    bool isAlive() const { return hp > 0; }

    void takeDamage(int dmg) {
        hp -= dmg;
        if (hp < 0) hp = 0;
        cout << "[Enemy] " << name() << " menerima " << dmg << " damage! Sisa HP: " << hp << "\n";
    }

    virtual void attack() const {
        cout << "[Attack] " << name() << " menyerang, memberikan " << attackDamage() << " damage!\n";
    }
};

class Slime : public Enemy {
public:
    Slime() : Enemy(20) {}
    string name() const { return "Slime"; }
    int baseAttackDamage() const { return 3; }
    int scoreReward() const { return 10; }
};

class Goblin : public Enemy {
public:
    Goblin() : Enemy(30) {}
    string name() const { return "Goblin"; }
    int baseAttackDamage() const { return 5; }
    int scoreReward() const { return 25; }
};

class Orc : public Enemy {
public:
    Orc() : Enemy(45) {}
    string name() const { return "Orc"; }
    int baseAttackDamage() const { return 8; }
    int scoreReward() const { return 50; }
};

class Player {
private:
    int hp;
    int maxHp;
    int damage;
    int bombCount;
    int maxBombs;

public:
    Player() {
        maxHp = 100;
        hp = 100;
        damage = 15;
        bombCount = 2;
        maxBombs = 5;
    }

    int getHp() const { return hp; }
    int getMaxHp() const { return maxHp; }
    int getDamage() const { return damage; }
    int getBombCount() const { return bombCount; }
    bool isAlive() const { return hp > 0; }

    void onNewWave() {
        if (bombCount < maxBombs) {
            bombCount++;
        }
        damage += 5;
        hp += 25;
        if (hp > maxHp) hp = maxHp;

        cout << "[BONUS PUTARAN BARU!] +1 Bom (Total: " << bombCount 
             << "), Attack Naik jadi " << damage 
             << ", dan HP pulih +25!\n";
    }

    void takeDamage(int dmg) {
        hp -= dmg;
        if (hp < 0) hp = 0;
        cout << "[Player] Terkena " << dmg << " damage, HP sisa: " << hp << "\n";
    }

    void attack(Enemy* target) {
        if (target != NULL && target->isAlive()) {
            cout << "[Player] Menyerang " << target->name() << "\n";
            target->takeDamage(damage);
        }
    }

    void heal() {
        int healAmount = 20;
        hp += healAmount;
        if (hp > maxHp) hp = maxHp;
        cout << "[Player] Melakukan heal, menambah " << healAmount << " HP (HP sekarang: " << hp << "/" << maxHp << ")\n";
    }

    void skipTurn() {
        cout << "[Player] Memilih skip turn!\n";
    }

    void useBomb(Enemy* target) {
        if (bombCount <= 0) {
            cout << "[Player] Bom habis! Gagal melempar bom.\n";
            return;
        }
        if (target != NULL && target->isAlive()) {
            bombCount--;
            int bombDamage = 30 + (damage - 15);
            cout << "[Player] Melempar BOM ke " << target->name() << "! (Sisa Bom: " << bombCount << ")\n";
            target->takeDamage(bombDamage);
        }
    }

    bool parry() {
        cout << "[Player] Bersiap melakukan PARRY...\n";
        int chance = rand() % 100;

        if (chance < 50) {
            hp += 2;
            if (hp > maxHp) hp = maxHp;
            cout << "[PARRY BERHASIL!] Serangan musuh tertangkis sempurna! HP bertambah +2 (HP sekarang: " << hp << "/" << maxHp << ")\n";
            return true;
        } else {
            cout << "[PARRY GAGAL!] Pertahanan terbuka!\n";
            return false;
        }
    }
};

typedef Enemy* (*CreatorFn)();

Enemy* createSlime() { return new Slime(); }
Enemy* createGoblin() { return new Goblin(); }
Enemy* createOrc() { return new Orc(); }

class EnemyFactory {
public:
    void registerType(const string& type, CreatorFn fn) {
        creators[type] = fn;
    }

    Enemy* create(const string& type) const {
        map<string, CreatorFn>::const_iterator it = creators.find(type);
        if (it == creators.end()) return NULL;
        return (it->second)();
    }

private:
    map<string, CreatorFn> creators;
};

class Game {
private:
    Player player;
    EnemyFactory factory;
    Enemy* currentEnemy;
    int playerChoice;
    int spawnIndex;
    int currentWave;
    bool validInput; 

    void spawnNextEnemy() {
        string types[3] = {"slime", "goblin", "orc"};
        int typeIdx = spawnIndex % 3;

        if (spawnIndex > 0 && typeIdx == 0) {
            currentWave++;
            cout << "\n==============================================\n";
            cout << "   MEMASUKI PUTARAN (WAVE) KE-" << currentWave << "!\n";
            cout << "   HP Monster +30% | Damage Monster +20%\n";
            cout << "==============================================\n";
            player.onNewWave();
        }

        currentEnemy = factory.create(types[typeIdx]);
        spawnIndex++;

        if (currentEnemy != NULL) {
            currentEnemy->applyWaveScaling(currentWave);
            cout << "\n>>> [Wave " << currentWave << "] Monster baru muncul: " << currentEnemy->name()
                 << " (HP: " << currentEnemy->getHp() 
                 << " | DMG: " << currentEnemy->attackDamage() << ")! <<<\n";
        }
    }

public:
    Game() {
        currentEnemy = NULL;
        playerChoice = 0;
        spawnIndex = 0;
        currentWave = 1;
        validInput = false;

        factory.registerType("slime", &createSlime);
        factory.registerType("goblin", &createGoblin);
        factory.registerType("orc", &createOrc);
    }

    ~Game() {
        if (currentEnemy != NULL) {
            delete currentEnemy;
            currentEnemy = NULL;
        }
    }

    void init() {
        srand(time(0));
        GameManager::getInstance().setGameState("Playing");
        cout << "=== SELAMAT DATANG DI ARENA MONSTER ===\n";
        spawnNextEnemy();
    }

    void processInput() {
        cout << "\nPilih Aksi:\n";
        cout << "1. Attack (Serang - " << player.getDamage() << " DMG)\n";
        cout << "2. Heal (+20 HP)\n";
        cout << "3. Skip Turn\n";
        cout << "4. Gunakan Bom (" << (30 + (player.getDamage() - 15)) << " DMG | Sisa: " << player.getBombCount() << ")\n";
        cout << "5. Parry (50% Blokir Serangan & +2 HP)\n";
        cout << "0. Keluar Game\n";
        cout << "Input aksi> ";

        if (!(cin >> playerChoice)) {
            cin.clear();
            string invalidInput;
            cin >> invalidInput;
            cout << "[System] Input harus berupa angka! Silakan coba lagi.\n";
            validInput = false;
            return;
        }

        if (playerChoice < 0 || playerChoice > 5) {
            cout << "[System] Pilihan tidak tersedia! Masukkan angka 0 - 5.\n";
            validInput = false;
            return;
        }

        validInput = true;
    }

    void update() {
        if (!validInput) {
            return;
        }

        if (playerChoice == 0) {
            GameManager::getInstance().setGameState("Quit");
            return;
        }

        bool isParrySuccess = false;

        cout << "\n--- PROSES GILIRAN ---\n";
        if (playerChoice == 1) {
            player.attack(currentEnemy);
        } else if (playerChoice == 2) {
            player.heal();
        } else if (playerChoice == 3) {
            player.skipTurn();
        } else if (playerChoice == 4) {
            player.useBomb(currentEnemy);
        } else if (playerChoice == 5) {
            isParrySuccess = player.parry();
        }

        if (currentEnemy != NULL && !currentEnemy->isAlive()) {
            cout << "[System] " << currentEnemy->name() << " berhasil dikalahkan!\n";

            GameManager::getInstance().addScore(currentEnemy->scoreReward() * currentWave);
            GameManager::getInstance().addKill();

            delete currentEnemy;
            currentEnemy = NULL;
            spawnNextEnemy();
        } 
        else if (currentEnemy != NULL && currentEnemy->isAlive()) {
            if (isParrySuccess) {
                cout << "[System] Serangan " << currentEnemy->name() << " dibatalkan oleh Parry!\n";
            } else {
                currentEnemy->attack();
                player.takeDamage(currentEnemy->attackDamage());
            }
        }

        if (!player.isAlive()) {
            GameManager::getInstance().setGameState("Game Over");
        }
    }

    void render() {
        if (GameManager::getInstance().getGameState() == "Quit" || !validInput) return;

        cout << "\n================ STATUS ARENA ================\n";
        cout << "Wave      : " << currentWave << "\n";
        cout << "Player HP : " << player.getHp() << "/" << player.getMaxHp() 
             << " | ATK: " << player.getDamage()
             << " | Bom: " << player.getBombCount() << "\n";
        if (currentEnemy != NULL) {
            cout << "Enemy     : " << currentEnemy->name()
                 << " (HP: " << currentEnemy->getHp() 
                 << " | DMG: " << currentEnemy->attackDamage() << ")\n";
        }
        cout << "Score     : " << GameManager::getInstance().getScore()
             << " | Kills: " << GameManager::getInstance().getKillCount() << "\n";
        cout << "==============================================\n";
    }

    void run() {
        init();
        validInput = true;
        render();

        while (GameManager::getInstance().getGameState() == "Playing") {
            processInput();
            update();
            render();
        }

        cout << "\n=== PERMAINAN BERAKHIR ("
             << GameManager::getInstance().getGameState() << ") ===\n";
        cout << "Putaran Tercapai  : Wave " << currentWave << "\n";
        cout << "Total Score Akhir : " << GameManager::getInstance().getScore() << "\n";
        cout << "Total Monster Kill: " << GameManager::getInstance().getKillCount() << "\n";
    }
};

int main() {
    Game game;
    game.run();
    return 0;
}