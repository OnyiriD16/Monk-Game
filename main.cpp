#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <limits>
#include <cstdlib>
#include <ctime>
#include <stdexcept>
#include <algorithm>

// ============================================================
//  CHARACTER (abstract base)
// ============================================================
class Character {
protected:
    std::string name;
    int healthPoints, maxHealthPoints, attackPoints;
public:
    Character(const std::string& n, int hp, int atk)
        : name(n), healthPoints(hp), maxHealthPoints(hp), attackPoints(atk) {}
    virtual ~Character() = default;
    virtual int chooseAction() = 0;
    virtual void displayInfo() const = 0;

    std::string getName()  const { return name; }
    int  getHP()   const { return healthPoints; }
    int  getMaxHP() const { return maxHealthPoints; }
    int  getATK()  const { return attackPoints; }
    bool isAlive() const { return healthPoints > 0; }

    void takeDamage(int d) { healthPoints = std::max(0, healthPoints - d); }
    void heal(int a)       { healthPoints = std::min(maxHealthPoints, healthPoints + a); }
    void fullHeal()        { healthPoints = maxHealthPoints; }
    void increaseMaxHP(int a) { maxHealthPoints += a; healthPoints += a; }
    void increaseATK(int a)   { attackPoints += a; }
};

// ============================================================
//  MONK (player-controlled)
// ============================================================
class Monk : public Character {
    std::string description;
public:
    Monk(const std::string& n, const std::string& d)
        : Character(n, 15, 3), description(d) {}

    int chooseAction() override {
        int c = 0;
        while (c != 1 && c != 2) {
            std::cout << "  Choose action: [1] Attack  [2] Guard : ";
            if (!(std::cin >> c) || (c != 1 && c != 2)) {
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                std::cout << "  Invalid. Enter 1 or 2.\n";
                c = 0;
            }
        }
        return c;
    }

    void displayInfo() const override {
        std::cout << "  Monk: " << name
                  << " | HP: " << healthPoints << "/" << maxHealthPoints
                  << " | ATK: " << attackPoints << "\n";
    }
};

// ============================================================
//  MONSTERS
// ============================================================
class Monster : public Character {
public:
    Monster(const std::string& n, int hp, int atk) : Character(n, hp, atk) {}
    virtual ~Monster() = default;
    virtual std::string getType() const = 0;
};

class Goblin : public Monster {
public:
    Goblin() : Monster("Goblin", 10, 2) {}
    int chooseAction() override { return (rand() % 2) + 1; }
    std::string getType() const override { return "Goblin"; }
    void displayInfo() const override {
        std::cout << "  Monster [Goblin]: " << name
                  << " | HP: " << healthPoints << "/" << maxHealthPoints
                  << " | ATK: " << attackPoints << "\n";
    }
};

class Troll : public Monster {
public:
    Troll() : Monster("Troll", 20, 4) {}
    int chooseAction() override { return (rand() % 10 < 7) ? 1 : 2; }
    std::string getType() const override { return "Troll"; }
    void displayInfo() const override {
        std::cout << "  Monster [Troll]: " << name
                  << " | HP: " << healthPoints << "/" << maxHealthPoints
                  << " | ATK: " << attackPoints << "\n";
    }
};

class Skeleton : public Monster {
public:
    Skeleton() : Monster("Skeleton", 8, 3) {}
    int chooseAction() override { return (rand() % 2) + 1; }
    std::string getType() const override { return "Skeleton"; }
    void displayInfo() const override {
        std::cout << "  Monster [Skeleton]: " << name
                  << " | HP: " << healthPoints << "/" << maxHealthPoints
                  << " | ATK: " << attackPoints << "\n";
    }
};

// Factory Method for monsters
std::unique_ptr<Monster> createGoblin()  { return std::make_unique<Goblin>(); }
std::unique_ptr<Monster> createRandom() {
    switch (rand() % 3) {
        case 0: return std::make_unique<Goblin>();
        case 1: return std::make_unique<Troll>();
        default: return std::make_unique<Skeleton>();
    }
}

// ============================================================
//  COMBAT (Strategy pattern: AttackAction / GuardAction)
// ============================================================
class CombatAction {
public:
    virtual ~CombatAction() = default;
    virtual bool execute(Character& actor, Character& target) = 0;
    virtual std::string getName() const = 0;
};

class AttackAction : public CombatAction {
public:
    bool execute(Character& actor, Character& target) override {
        bool hit = (rand() % 2 == 0);
        if (hit) target.takeDamage(actor.getATK());
        return hit;
    }
    std::string getName() const override { return "Attack"; }
};

class GuardAction : public CombatAction {
public:
    bool execute(Character& actor, Character& /*target*/) override {
        bool success = (rand() % 2 == 0);
        if (success) actor.heal(1);
        return success;
    }
    std::string getName() const override { return "Guard"; }
};

class CombatManager {
    AttackAction atk;
    GuardAction  grd;

    CombatAction& getAction(int choice) {
        return (choice == 1) ? static_cast<CombatAction&>(atk)
                             : static_cast<CombatAction&>(grd);
    }

    void printResult(const std::string& actorName, const std::string& actionName,
                     bool success, Character& actor, Character& target) {
        std::cout << "  " << actorName << " uses " << actionName << " -> ";
        if (!success) {
            std::cout << "Failed! (no effect)\n";
        } else if (actionName == "Attack") {
            std::cout << "Hit! " << target.getName() << " takes "
                      << actor.getATK() << " damage. ("
                      << target.getName() << " HP: " << target.getHP() << ")\n";
        } else {
            std::cout << "Guarded! " << actor.getName()
                      << " recovers 1 HP. (HP: " << actor.getHP() << ")\n";
        }
    }

public:
    // Returns true if monk wins
    bool fight(Character& monk, Character& monster) {
        std::cout << "\n  *** COMBAT BEGINS ***\n";
        std::cout << "  ----------------------------------------\n";
        int turn = 1;
        while (monk.isAlive() && monster.isAlive()) {
            std::cout << "\n  -- Turn " << turn++ << " --\n";
            monk.displayInfo();
            monster.displayInfo();
            std::cout << "\n";

            int mc = monk.chooseAction();
            CombatAction& ma = getAction(mc);
            bool ms = ma.execute(monk, monster);
            printResult(monk.getName(), ma.getName(), ms, monk, monster);
            if (!monster.isAlive()) break;

            int ec = monster.chooseAction();
            CombatAction& ea = getAction(ec);
            bool es = ea.execute(monster, monk);
            printResult(monster.getName(), ea.getName(), es, monster, monk);
        }
        std::cout << "  ----------------------------------------\n";
        if (monk.isAlive()) {
            std::cout << "  *** " << monk.getName() << " is VICTORIOUS! ***\n\n";
            return true;
        }
        std::cout << "  *** " << monk.getName() << " has been DEFEATED! ***\n\n";
        return false;
    }
};

// ============================================================
//  ROOMS (Template Method: enter() calls onEnter())
// ============================================================
class Room {
protected:
    int id;
    std::string name;
    std::vector<int> connections;
    bool visited = false;
public:
    Room(int id, const std::string& n) : id(id), name(n) {}
    virtual ~Room() = default;

    void enter(Monk& monk) {
        std::cout << "\n========================================\n";
        std::cout << "  Entering: " << name
                  << " [" << getType() << "] (Room " << id << ")\n";
        std::cout << "========================================\n";
        visited = true;
        onEnter(monk);
    }

    virtual void onEnter(Monk& monk) = 0;
    virtual std::string getType() const = 0;

    void addConnection(int r) { connections.push_back(r); }
    const std::vector<int>& getConnections() const { return connections; }
    bool isConnectedTo(int r) const {
        for (int c : connections) if (c == r) return true;
        return false;
    }
    int getId() const { return id; }
    std::string getName() const { return name; }
    bool isVisited() const { return visited; }

    void printConnections() const {
        std::cout << "    Connects to: ";
        for (size_t i = 0; i < connections.size(); ++i) {
            std::cout << "Room " << connections[i];
            if (i + 1 < connections.size()) std::cout << ", ";
        }
        std::cout << "\n";
    }
};

class EmptyRoom : public Room {
public:
    EmptyRoom(int id) : Room(id, "Empty Chamber") {}
    std::string getType() const override { return "Empty Room"; }
    void onEnter(Monk& monk) override {
        std::cout << "  This room is quiet and peaceful.\n";
        if (monk.getHP() == monk.getMaxHP()) {
            std::cout << "  " << monk.getName() << " is already at full health.\n";
            return;
        }
        char c = 'n';
        std::cout << "  Meditate to restore full HP? [y/n]: ";
        if (!(std::cin >> c)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return;
        }
        if (c == 'y' || c == 'Y') {
            int before = monk.getHP();
            monk.fullHeal();
            std::cout << "  " << monk.getName() << " meditates... HP: "
                      << before << " -> " << monk.getHP() << "\n";
        }
    }
};

class MonsterRoom : public Room {
    std::unique_ptr<Monster> monster;
    bool cleared = false;
public:
    MonsterRoom(int id, std::unique_ptr<Monster> m)
        : Room(id, "Monster Lair"), monster(std::move(m)) {}
    std::string getType() const override { return "Monster Room"; }
    void onEnter(Monk& monk) override {
        if (cleared || !monster) {
            std::cout << "  This room is already cleared.\n";
            return;
        }
        std::cout << "  A " << monster->getType() << " lurks here! You must fight!\n";
        CombatManager cm;
        if (cm.fight(monk, *monster)) {
            cleared = true;
            monster.reset();
            std::cout << "  The monster has been slain.\n";
        }
    }
};

class UpgradeRoom : public Room {
    bool used = false;
public:
    UpgradeRoom(int id) : Room(id, "Upgrade Shrine") {}
    std::string getType() const override { return "Upgrade Room"; }
    void onEnter(Monk& monk) override {
        std::cout << "  A mystical shrine glows before you.\n";
        if (used) { std::cout << "  The shrine's power is spent.\n"; return; }
        std::cout << "    [1] +5 max HP  (current: " << monk.getMaxHP() << ")\n";
        std::cout << "    [2] +2 ATK     (current: " << monk.getATK() << ")\n";
        int c = 0;
        while (c != 1 && c != 2) {
            std::cout << "  Choice: ";
            if (!(std::cin >> c) || (c != 1 && c != 2)) {
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                std::cout << "  Invalid. Enter 1 or 2.\n";
                c = 0;
            }
        }
        if (c == 1) { monk.increaseMaxHP(5); std::cout << "  Max HP -> " << monk.getMaxHP() << "\n"; }
        else        { monk.increaseATK(2);   std::cout << "  ATK -> "    << monk.getATK()   << "\n"; }
        used = true;
    }
};

class TreasureRoom : public Room {
public:
    TreasureRoom(int id) : Room(id, "Treasure Vault") {}
    std::string getType() const override { return "Treasure Room"; }
    void onEnter(Monk& monk) override {
        std::cout << "\n  ***************************************\n";
        std::cout << "  *      *** TREASURE FOUND! ***        *\n";
        std::cout << "  ***************************************\n";
        std::cout << "\n  " << monk.getName() << " claims the treasure!\n";
        std::cout << "  The dungeon is conquered. YOU WIN!\n\n";
    }
};

// ============================================================
//  DUNGEON
// ============================================================
class Dungeon {
    std::vector<std::unique_ptr<Room>> rooms;

    void link(int a, int b) {
        rooms[a]->addConnection(b);
        rooms[b]->addConnection(a);
    }
public:
    void generate(bool hard) {
        rooms.clear();
        rooms.push_back(std::make_unique<EmptyRoom>(0));
        rooms.push_back(std::make_unique<MonsterRoom>(1, createGoblin()));
        rooms.push_back(std::make_unique<UpgradeRoom>(2));
        rooms.push_back(std::make_unique<MonsterRoom>(3,
            hard ? createRandom() : createGoblin()));
        rooms.push_back(std::make_unique<TreasureRoom>(4));
        link(0,1); link(1,2); link(2,3); link(3,4); link(0,2);
    }

    Room* getRoom(int id) const {
        if (id < 0 || id >= (int)rooms.size()) return nullptr;
        return rooms[id].get();
    }

    int getStartId() const { return 0; }

    void printMap() const {
        std::cout << "\n--- DUNGEON MAP ---\n";
        for (const auto& r : rooms) {
            std::cout << "  Room " << r->getId() << ": "
                      << r->getName() << " [" << r->getType() << "]"
                      << (r->isVisited() ? " (visited)" : "") << "\n";
            r->printConnections();
        }
        std::cout << "-------------------\n\n";
    }

    void printMoves(int cur) const {
        Room* r = getRoom(cur);
        if (!r) return;
        std::cout << "\n  Moves from Room " << cur << ":\n";
        for (int id : r->getConnections()) {
            Room* n = getRoom(id);
            if (n) std::cout << "    [" << id << "] " << n->getName()
                             << " [" << n->getType() << "]"
                             << (n->isVisited() ? " (visited)" : "") << "\n";
        }
    }
};

// ============================================================
//  GAME (Singleton)
// ============================================================
class Game {
    static Game* instance;
    std::unique_ptr<Dungeon> dungeon;
    std::unique_ptr<Monk>    monk;
    int  currentRoom = 0;
    bool gameOver    = false;
    bool playerWon   = false;

    Game() = default;

    static void clearLine() {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }

    void setupMonk() {
        std::string name, desc;
        std::cout << "  Enter your Monk's name: ";
        std::getline(std::cin >> std::ws, name);
        std::cout << "  Enter a short description: ";
        std::getline(std::cin, desc);
        monk = std::make_unique<Monk>(name, desc);
        std::cout << "\n  Welcome, " << name << "!\n  \"" << desc << "\"\n\n";
    }

    void chooseDifficulty() {
        int d = 0;
        std::cout << "  Difficulty: [1] Easy (Goblins)  [2] Hard (Mixed): ";
        while (d != 1 && d != 2) {
            if (!(std::cin >> d) || (d != 1 && d != 2)) {
                clearLine();
                std::cout << "  Invalid. Enter 1 or 2: ";
                d = 0;
            }
        }
        clearLine();
        dungeon->generate(d == 2);
    }

    // Returns -1 for non-move commands, target room ID otherwise
    int promptMove() {
        dungeon->printMoves(currentRoom);
        std::cout << "  [m] Map  [s] Status  [q] Quit\n  > ";
        std::string in;
        if (!(std::cin >> in)) {
            gameOver = true;
            return -1;
        }
        if (in == "m" || in == "M") { dungeon->printMap();   return -1; }
        if (in == "s" || in == "S") { monk->displayInfo();   return -1; }
        if (in == "q" || in == "Q") { gameOver = true;       return -1; }
        try   { return std::stoi(in); }
        catch (...) { std::cout << "  Invalid input.\n"; return -1; }
    }

public:
    static Game* getInstance() {
        if (!instance) instance = new Game();
        return instance;
    }
    static void destroy() { delete instance; instance = nullptr; }

    void run() {
        std::cout << "\n  ==========================================\n";
        std::cout << "         MONK  -  Dungeon RPG\n";
        std::cout << "  ==========================================\n\n";

        setupMonk();
        dungeon = std::make_unique<Dungeon>();
        chooseDifficulty();

        currentRoom = dungeon->getStartId();
        std::cout << "\n  Your adventure begins!\n";
        dungeon->printMap();
        if (Room* start = dungeon->getRoom(currentRoom)) start->enter(*monk);

        while (!gameOver && monk->isAlive()) {
            Room* cur = dungeon->getRoom(currentRoom);
            if (!cur) break;
            if (cur->getType() == "Treasure Room") { playerWon = true; break; }

            int target = promptMove();
            if (gameOver) break;
            if (target == -1) continue;

            if (!cur->isConnectedTo(target)) {
                std::cout << "  Room " << target << " is not connected to here!\n";
                continue;
            }
            Room* next = dungeon->getRoom(target);
            if (!next) { std::cout << "  No such room.\n"; continue; }

            currentRoom = target;
            next->enter(*monk);

            if (!monk->isAlive()) break;
            if (next->getType() == "Treasure Room") { playerWon = true; break; }
        }

        std::cout << "\n==========================================\n";
        if (playerWon)
            std::cout << "  CONGRATULATIONS! Dungeon cleared!\n";
        else
            std::cout << "  GAME OVER. " << monk->getName() << " has fallen.\n";
        std::cout << "==========================================\n\n";
    }
};

Game* Game::instance = nullptr;

// ============================================================
//  MAIN
// ============================================================
int main() {
    srand(static_cast<unsigned int>(time(nullptr)));
    Game::getInstance()->run();
    Game::destroy();
    return 0;
}