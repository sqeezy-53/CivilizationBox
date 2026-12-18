#pragma once
#include <QtCore>
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <vector>
using std::array;
using std::clamp;
using std::max;
using std::min;
using std::vector;
using u8 = quint8;
using U = quint32;
constexpr int Year = 48;
inline U hash32(U x) {
    x ^= x >> 16;
    x *= 0x7feb352d;
    x ^= x >> 15;
    x *= 0x846ca68b;
    return x ^ (x >> 16);
}
enum Ground {
    Ocean,
    Sea,
    River,
    Lake,
    Sand,
    Plain,
    Forest,
    Hill,
    Peak,
    Desert,
    Grassland,
    Swamp,
    Tundra,
    Snow,
    Jungle,
    Lava,
    Fairy,
    Crystal,
    Fungi,
    Grounds
};
enum Goods { Wood, Stone, Iron, Gold, Clay, Food, Fish, Grain, Veg, Cloth, Tools, Gems, Mana, Resources };
enum Building {
    House,
    Store,
    Farm,
    Well,
    Mill,
    Mine,
    Workshop,
    Market,
    Library,
    Temple,
    School,
    Hospital,
    Port,
    Palace,
    Road,
    Bridge,
    Garden,
    Buildings
};
enum Job {
    Farmer,
    Logger,
    Miner,
    Builder,
    Fisher,
    Maker,
    Trader,
    Scout,
    Scholar,
    Doctor,
    Guard,
    King,
    Child
};
enum Rule {
    Birth,
    Ageing,
    Hunger,
    Breed,
    Spread,
    Migration,
    Science,
    States,
    Conflict,
    Trade,
    Weather,
    Seasons,
    Rules
};
enum Tech {
    Agriculture,
    Masonry,
    Metal,
    Commerce,
    Medicine,
    Education,
    Navigation,
    Engineering,
    Magic,
    Transit,
    Techs
};
enum EventKind {
    Founded,
    Kingdom,
    Crowned,
    Discovery,
    Alliance,
    Dispute,
    Treaty,
    Shortage,
    Climate,
    Record,
    Split,
    Union,
    Lost,
    Expedition,
    Festival,
    Monument,
    Flood,
    Eruption,
    Resettle,
    WarStarted,
    WarEnded,
    Wonder,
    Damage,
    CropLoss,
    EventCount
};
enum Action { Working, Eating, Resting, Talking, Hauling, Playing, Seeking, Steered };
struct Config {
    int size = 256, preset = 1;
    U seed = 1719;
    array<int, 10> v{50, 50, 50, 50, 50, 50, 50, 50, 50, 50};
};
struct Tile {
    u8 g = Ocean, h = 0, t = 0, m = 0, f = 0, plant = 0, age = 0, ore = 0, qty = 0, road = 0;
    bool tree() const { return plant >= 3 && plant <= 6 && !road; }
    bool walk() const { return land() && road != 3 && !tree(); }
    bool water() const { return g <= Lake; }
    bool land() const { return (!water() && g != Peak && g != Lava) || road == 2; }
    bool operator==(const Tile &) const = default;
};
struct Person {
    int id = 0, pos = 0, prev = 0, town = -1, race = 0, born = 0, pa = 0, pb = 0, family = 0, mate = 0,
        gen = 1, home = -1, job = Child, trait = 0, gift = 0, skill = 0, hp = 100, energy = 100, hunger = 0,
        mood = 80, act = Working, goal = -1, cargo = 0, amount = 0, moved = -1, appointed = -1, blocked = 0,
        avoid = -1, last = -1, taskEnd = 0, workplace = -1, inside = 0, commute = 0;
};
struct Ancestor {
    int id, race, pa, pb, family, born, died, gen;
};
struct Beast {
    int id, pos, prev, type, energy, age;
};
struct HouseData {
    int pos, kind, level = 1;
    int capacity() const { return kind == House ? 7 * level : 0; }
    int profession() const {
        switch (kind) {
        case Mine:
            return Miner;
        case Mill:
            return Logger;
        case Farm:
            return Farmer;
        case Port:
            return Fisher;
        case Workshop:
            return Maker;
        case Market:
            return Trader;
        case Library:
        case School:
            return Scholar;
        case Hospital:
            return Doctor;
        case Palace:
            return King;
        default:
            return -1;
        }
    }
    int jobs() const { return profession() < 0 ? 0 : kind == Palace ? 1 : level * (kind == Farm ? 6 : 3); }
};
using Stock = array<int, Resources>;
enum ChangeCause {
    Foundation,
    Colonisation,
    Accession,
    Annexation,
    Independence,
    Merger,
    Conquest,
    Liberation,
    Relocation,
    Extinction,
    Rebellion,
    Restitution
};
enum EndCause { Pending, Negotiated, LawChange, Exhaustion, Advantage, Deadline, Vanished, Legacy };
struct RealmLife {
    int start = 0, end = -1, capital = -1, ruler = 0, color = 0, lastWar = -1;
    QString name;
};
struct PoliticalChange {
    int day, city, from, to, cause, war;
};
struct Settlement {
    int left = -1, right = -1, reason = Pending, claim = -1;
};
struct Town {
    int frame = 0;
    int polity = -1;
    int pos = 0, race = 0, realm = 0, born = 0, count = 0, leader = 0, tech = 0, research = 0, labor = 0,
        plan = -1, site = -1, wealth = 0, unrest = 0, lastColony = -1000, custom = 0;
    bool state = false, crisis = false;
    Stock stock{}, made{}, used{};
    array<int, Buildings> b{};
    vector<HouseData> houses;
    vector<int> residents, workers;
    vector<int> vacancies;
    array<vector<int>, Child> openings;
    int homeless = 0, housing = 0;
    QString name, title;
    int tint = -1, crest = 0, recovery = 0, imports = 0, exports = 0, flour = 0, bricks = 0;
    int epoch() const { return min(6, (std::popcount(unsigned(tech)) * 6 + 4) / 10); }

    int beds() const { return housing; }
    int level() const {
        return count >= 160 && state ? 5
               : count >= 100        ? 4
               : count >= 55         ? 3
               : count >= 28         ? 2
               : count >= 12         ? 1
                                     : 0;
    }
    bool knows(int k) const { return tech & (1 << k); }
    void add(int i, int q) {
        int a = min(q, 1000000 - stock[i]);
        stock[i] += a;
        made[i] += a;
    }
    bool spend(int i, int q) {
        if (stock[i] < q)
            return false;
        stock[i] -= q;
        used[i] += q;
        return true;
    }
};
struct Link {
    int a, b, relation = 0, moved = 0;
    bool sea = false;
    vector<int> route;
    Stock cargo{};
    int leg = 0, direction = 1;
    int captain = 0, built = 0, previous = 0;
    bool docked() const { return direction > 0 ? leg == 0 : leg == int(route.size()) - 1; }
};
struct Event {
    int day, kind, town, pos, arg;
};
struct Sample {
    int day;
    array<int, 14> value{};
    Stock stock{}, made{}, used{};
};
enum Relation { Neutral, Peace, Friendly, Allied, Tense, Rival, AtWar, Truce };
enum Law { Revolt, Fragment, Borders, Pacts, Pacifist, Laws };
struct Pact {
    int a, b, score = 0, allied = 0, until = 0;
};
struct Campaign {
    int a, b, start, reason, end = -1, score = 0, expense = 0, province = -1, winner = -1;
    int grove = -1;
    array<int, 16> ids{}, homes{}, posts{};
};
struct Reign {
    int city, id, family, start, end = -1;
};
enum Power {
    Meteor = 91,
    Caldera,
    Deluge,
    Drought,
    WildBloom,
    Prism,
    Island,
    Pop,
    Quake,
    Whiteout,
    Cleanse,
    Wildfire
};
inline bool timed(int k) {
    return k == Wildfire || (k >= Meteor && k <= Drought) || (k >= Pop && k <= Whiteout);
}
struct Hazard {
    int kind, pos, r, age = 0;
    int onset() const { return kind == Meteor ? 5 : kind == Pop ? 0 : 2; }
    int life() const {
        return kind == Wildfire   ? 56
               : kind == Drought  ? 64
               : kind == Caldera  ? 44
               : kind == Deluge   ? 32
               : kind == Whiteout ? 28
                                  : 14;
    }
};
struct Recede {
    int pos, until, kind;
    Tile before, after;
};
// Values 0..5 are also used in old chronicle entries.
enum Sky { Fair, Drizzle, Flurries, DrySpell, Downpour, AuroraSky, Overcast, Thunderstorm, Snowstorm, Mist };
struct Lantern {
    int pos, town, radius, state; // -1 damaged, 0 planned, 1 complete
};
enum BoatType { Skiff, Ferry, Survey, Settlers, Freighter };
struct Voyage {
    int town = 0, kind = 0, dest = -1, step = 0, prev = 0, home = 0, land = -1, fish = 0;
    vector<int> route, crew;
};
struct FieldCycle {
    int pos, stage, last;
};
struct Crossing {
    int town = -1, bank = -1, step = 1, length = 0, type = 0, stage = 0, carrier = 0, paid = 0;
    int end() const { return bank + step * (length + 1); }
    int wood() const { return length * (type == 1 ? 1 : 2); }
    int stone() const { return length * type; }
    bool contains(int p) const { return p > bank && p < end() && (p - bank) % step == 0; }
};
struct World {
    vector<Crossing> spans;
    vector<u8> paved;
    vector<int> lookup;
    Crossing crossing(int p, int town = -1) const;
    const Crossing *spanAt(int p) const;
    bool navigable(int p) const;
    bool buildSpan(Person &a, Town &t);
    void transport();
    void checkSpans();
    void releaseCargo(Link &l);
    void reconnect();
    bool pavedAt(int p) const { return !paved.empty() && paved[p] && map[p].road == 1; }

    vector<Voyage> fleet;
    vector<FieldCycle> fields;
    QSet<int> aboard;
    void seafaring();
    int lampSide(int p) const;
    FieldCycle *fieldAt(int p);

    vector<Lantern> lamps;
    vector<u8> illumination, snow;
    int weatherStart = 0, weatherEnd = 0, nextWeather = 0, wind = 0;
    bool night() const { return day % Year >= 13 && day % Year < 36; }
    bool lit(int p) const { return night() && !illumination.empty() && illumination[p]; }
    bool snowfall() const { return weather == Flurries || weather == Snowstorm; }
    bool wetSky() const { return weather == Drizzle || weather == Downpour || weather == Thunderstorm; }
    int localTemp(int p) const { return map[p].t + climate + array<int, 4>{0, 10, -3, -16}[season()] - 35; }
    int snowDepth(int p) const { return snow.empty() ? 0 : snow[(p / n / 8) * ((n + 7) / 8) + (p % n / 8)]; }
    void forecast();
    void setSky(int kind, int length, int pos = -1);
    void streets();
    void relight();
    int lampTask(int town) const;
    bool installLamp(int town, int p);
    const Lantern *lampAt(int p) const;
    void breakLights(int p, int radius);
    vector<Hazard> hazards;
    vector<Recede> temporary;
    vector<int> vents;
    void advanceHazards();
    void impact(const Hazard &h);
    void reap();
    void clearHazards(int p, int radius);
    bool trigger(int kind, int p, int r);

    array<bool, Laws> laws{true, true, true, true, false};
    vector<Pact> deals;
    vector<Campaign> wars;
    vector<Settlement> treaties;
    vector<PoliticalChange> changes;
    vector<RealmLife> lives;
    void registerRealm(int i, int cause = Accession, int war = -1, int former = -1);
    void retire(int i, int war);
    void relocate(int old, int replacement, int war);
    void loseCapital(int i);
    vector<int> cities(int capital) const;
    int candidate(int loser, int winner, int margin) const;
    void resolve(Campaign &c, int index);
    bool consistent() const;
    QString historical(int id) const;
    void recordChange(int city, int from, int to, int cause, int war = -1);
    void migratePolitics();

    vector<int> accords;
    QHash<int, int> delegates, returning;
    bool onDuty(int id) const { return delegates.contains(id) || returning.contains(id); }
    void travel(Person &p, int key);
    static int role(int slot) { return array<int, 8>{0, 1, 2, 3, 4, 5, 6, 0}[slot % 8]; }
    void gather(Campaign &c);
    void regroup();
    bool agreement(int a, int b) const {
        return std::find(accords.begin(), accords.end(), min(a, b) * 512 + max(a, b)) != accords.end();
    }
    vector<Reign> crowns;
    int revision = 0;
    bool sovereign(int i) const {
        return i >= 0 && i < int(towns.size()) && towns[i].realm == i && towns[i].count && towns[i].state;
    }
    QString title(int i) const {
        auto &t = towns[i];
        return t.title.isEmpty() ? t.name : t.title;
    }
    int color(int i) const { return towns[i].tint < 0 ? i : towns[i].tint; }
    Pact &pact(int a, int b);
    int status(int a, int b) const;
    int strength(int i) const;
    bool command(int a, int b, int action, int cause = 0);
    void finish(Campaign &c, bool settle, int reason = Negotiated);
    void transfer(int i, int to, int cause = Annexation, int war = -1);
    void council();
    void enforce();
    vector<int> atlas() const;

    Config cfg;
    U rng = 1;
    int n = 0, day = 0, next = 1, climate = 0, weather = 0, cap = 12000, births = 0, record = 0, fast = 1,
        seasonOffset = 0;
    array<bool, Rules> rules{};
    vector<Tile> map;
    vector<quint16> traffic;
    vector<int> trafficCells;
    void beginTraffic();
    int arrival(int p, int id, int radius);
    vector<int> street(int a, int b, bool bridge) const;
    bool plantingSpace(int p) const {
        if (p < 0 || !map[p].land() || map[p].road || (!traffic.empty() && traffic[p]))
            return false;
        for (int d : {1, -1, n, -n}) {
            int q = p + d;
            if (q >= 0 && q < n * n && dist(p, q) == 1 && map[q].road == 3)
                return false;
        }
        return true;
    }
    int entrance(int building, int from = -1, bool exiting = false) const;
    int approach(Person &, int dest, int reach = 0);
    vector<Person> people;
    vector<Ancestor> dead;
    QHash<int, int> familyIndex;
    vector<Beast> beasts;
    vector<Town> towns;
    vector<Link> links;
    vector<Event> log;
    vector<Sample> history;
    vector<int> favorites;
    int controlled = 0;
    vector<int> dirty;
    int rnd(int m) {
        rng = rng * 1664525u + 1013904223u;
        return (rng >> 4) % max(1, m);
    }
    int at(int x, int y) const { return x < 0 || y < 0 || x >= n || y >= n ? -1 : y * n + x; }
    int offset(int p, int dx, int dy) const { return at(p % n + dx, p / n + dy); }
    int dist(int a, int b) const { return max(abs(a % n - b % n), abs(a / n - b / n)); }
    int season() const { return rules[Seasons] ? (day / 12 + seasonOffset) % 4 : seasonOffset % 4; }
    int temp(int p) const {
        return map[p].t + climate + array<int, 4>{0, 10, -3, -16}[season()] +
               (weather == 3 ? 12
                : snowfall() ? -10
                             : 0);
    }
    int near(int p, int radius, int race = -1) const;
    int suitable(int p, int r, int radius);
    int walk(int p, int dest, bool wet = false);
    vector<int> path(int a, int b, bool sea = false, int limit = 24000, bool pedestrian = false) const;
    void generate(Config c);
    void scenario(int which);
    void seedNature();
    void disaster(int p, bool lava);
    void tick();
    void ecology();
    void census();
    void assignBuildings(bool allocate = true);
    void citizens();
    void economy();
    void politics();
    void collect();
    void found(int p, int race, int count);
    void spawn(int p, int race, int count = 1);
    void animal(int p, int type);
    void event(int k, int town = -1, int arg = 0, int p = -1);
    void work(Person &a, Town &t);
    void build(int i);
    void settle(int i);
    void trade(Link &l);
    void sail(Link &l);
    Person *person(int id);
    QString pname(int id, int race, int family) const;
    void mark(int p) {
        if (dirty.size() < map.size())
            dirty.push_back(p);
    }
    bool valid() const;
    QByteArray pack() const;
    bool unpack(const QByteArray &data);
    bool save(QString path) const;
    bool load(QString path);
};
