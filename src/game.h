#pragma once
#include "art.h"
#include "audio.h"
#include <QtWidgets>
#include <functional>
#include <future>
enum Page {
    Menu,
    Play,
    Create,
    Scenarios,
    Settings,
    Saves,
    About,
    RulesPage,
    Stats,
    Journal,
    Layers,
    Honours,
    Keys,
    Council
};
enum Inspect { Nothing, Cell, Citizen, Animal, Ship, City, BuildingInfo, Realm };
enum Tool {
    Look = 0,
    Land = 1,
    Water,
    Deep,
    Mount,
    Stream,
    Raise,
    Lower,
    Level,
    Tree = 10,
    Grow,
    Soil,
    Plant,
    People = 20,
    Camp = 24,
    Supplies,
    Inspire,
    Upgrade,
    Annex,
    Rain = 30,
    Blizzard,
    Cloud,
    Heat,
    Chill,
    Wet,
    NextSeason,
    Bless = 40,
    Heal,
    Mutate,
    Aura,
    Copy = 50,
    Paste,
    Fill,
    Pick,
    Biome = 60,
    AnimalTool = 80,
};
struct SettingsData {
    bool shake = false;
    bool en = false, names = true, tips = true, autosave = true, lights = true, water = true, fx = true,
         border = false, notify = true;
    int fps = 60, scale = 100, sens = 100, speed = 100, detail = 100;
    array<int, 5> vol{42, 36, 32, 55, 60};
    array<int, 7> keys{Qt::Key_W, Qt::Key_A, Qt::Key_S, Qt::Key_D, Qt::Key_Space, Qt::Key_F11, Qt::Key_M};
};
struct Region {
    QRectF r;
    std::function<void()> run;
    QString tip;
    int tool = -1;
};
struct Change {
    int p;
    Tile old, now;
};
struct Dust {
    int pos;
    double t;
};
struct Game : QWidget {
    std::future<World> pending;
    bool pauseAfterLoad = false;
    World w, preview;
    Art art;
    Audio audio;
    SettingsData opt;
    Config cfg;
    QImage borders, terrain, groundDetail, thumb, scenarioPic[13];
    QSettings prefs;
    QString folder, toast, query, search, slotName;
    double hoverStart = 0, toastUntil = 0, clock = 0, motionTime = 0, acc = 0, zoom = 8, target = 8, cx = 0,
           cy = 0, ui = 1, sw = 0, sh = 0, anchorX = 0, anchorY = 0, lastSave = 0, nextMove = 0;
    int realmA = 0, realmB = 1, desk = 0, seenRevision = -1, skipStart = 0, skipEnd = 0, period = 0;
    bool clean = false;
    vector<int> lands;
    void diplomacy();
    int detailWar = -1, detailLife = -1;
    void timeline(double x, double y);
    QString settlement(int index) const;
    QString party(int index, int side) const;
    QString changeText(const PoliticalChange &m) const;
    QString date(int day) const;
    void openTreaty(int i);
    QImage treatyMaps[2];
    void compareTreaty(int i);
    double treatyNotice = 0;
    void openLife(int i);
    void goTown(int i);

    void banners();
    QString unit(int j) const;
    int armyPoint(const Campaign &c, int side);
    void phenomena();
    void observe(int i);
    void story();
    void camera(double dt);
    int watchWar = -1, viewMode = 0, fill = 100, pickRealm = -1;
    bool cinema = false;
    int scenePoint = -1, pulse = -1, power = 0, pulseRadius = 0;
    double pulseTime = 0;
    QHash<int, double> blastStart;
    QHash<int, bool> animalLeft;
    double cut = 0;
    int scene = 0;
    QString relation(int i) const;
    Color treatyColor(int i) const;
    bool profiling = false;
    array<qint64, 6> costs{};
    int areaSeason = -1, areaRevision = -1;
    vector<int> acres;
    bool bridgeTool = false, monitor = false;
    QElapsedTimer sampleTime;
    int sampleFrames = 0, sampleTicks = 0;
    double sampleMs = 0;
    QString performance;
    void toggleBridge();
    int paints = 0;
    int ranking = 0;
    int page = Menu, back = Menu, inspect = Nothing, selected = -1, sub = -1, tab = 0, tool = Look,
        radius = 2, shape = 0, rate = 2, lastRate = 2, layer = 0, pickSeed = 0, scroll = 0, maxScroll = 0,
        stat = 0, good = Food, eventFilter = -1, slot = 0, tutorial = -1, scenario = 1, keyboard = -1,
        frame = 0, lastDay = -1, copyR = 0, clan = 0;
    bool playing = false, following = false, painting = false, panning = false, compact = false,
         testing = false, dirty = false, previewDirty = true;
    QPointF mouse, drag;
    QRectF mini, panel;
    QSet<int> held, starred, achieved;
    vector<Region> regions;
    vector<QRectF> shields;
    vector<vector<Change>> undo, redo;
    QHash<int, int> facing;
    struct ActorHit {
        QPointF feet;
        int id;
        double width;
    };
    vector<ActorHit> actorHits;
    QPointF residentPoint(const Person &a) const;
    int hoverCitizen() const;
    bool miniDrag = false;
    vector<int> route;
    void walkTo(int dest);
    int controlPrev = -1;
    double controlTime = -1;
    QHash<int, Tile> stroke;
    vector<Tile> stamp;
    vector<Dust> particles;
    QElapsedTimer timer;
    QTimer loop;
    QPainter *g = nullptr;
    explicit Game(bool test = false);
    QString tr2(QString ru, QString en) const { return opt.en ? en : ru; }
    QString word(const QString &ru, const QString &en, int i) const { return tr2(ru, en).section('|', i, i); }
    QString race(int i) const;
    QString biome(int i) const;
    QString resource(int i) const;
    QString building(int i) const;
    QString job(int i) const;
    QString trait(int i) const;
    QString tech(int i) const;
    QString beast(int i) const;
    QString season() const;
    QString climate() const;
    QString toolName(int i) const;
    QString eventText(const Event &e) const;
    QString metric(int i) const;
    QString mapName(int i) const;
    QString num(int i) const { return QString::number(i); }
    QString path(int i) const { return folder + "/world" + num(i) + ".cbox"; }
    void preferences(bool save);
    void sound(int i);
    void setPage(int p);
    void closePanel();
    void begin(int which);
    void start(World &&world);
    void choose(int i);
    void toastMsg(QString msg);
    void focus(int p, double z = 23);
    void inspectAt(int p);
    void follow();
    void speed(int i);
    void save(int i);
    void load(int i, bool backup = false);
    void achievements();
    void lesson(int i);
    void territory();
    void step(double dt);
    void render();
    void actors();
    void backdrop();
    void hud();
    void dashboard();
    void emblem(QRectF r, int kind);
    void peek();
    int dossier = 0;
    void tools();
    struct Match {
        QString name;
        int type, id;
    };
    vector<Match> matches;
    int matchStart = 0;
    void findObjects();
    void inspector();
    void modal();
    void title();
    void create();
    void scenarios();
    void settings();
    void saves();
    void stats();
    void journal();
    void rules();
    void layers();
    void honours();
    void text(QRectF r, QString str, int px = 15, Color c = rgb(0xedece3), int align = Qt::AlignCenter,
              bool bold = false, bool wrap = false);
    void box(QRectF r, Color fill = Color(16, 26, 42, 242), int radius = 10,
             Color line = Color(106, 141, 148, 100));
    void block(QRectF r);
    void area(QRectF r, std::function<void()> cb, QString tip = "", int tid = -1);
    void btn(QRectF r, QString label, std::function<void()> cb, bool on = false, QString tip = "",
             int px = 15, const QImage *pic = nullptr, int tid = -1);
    void icon(QRectF r, const QImage &im);
    void head(QString name);
    void pageBtn(int x, int y, int width, QString label, int p);
    void bump(int x, int y, int width, QString label, int &value, int low, int high, int by);
    void toggle(int x, int y, int width, QString label, bool &value);
    void slider(int x, int y, int width, QString label, int &value, bool preview = false);
    void edit(QString label, QString &value);
    void refresh();
    void refreshPreview();
    void apply(int p);
    void finishStroke();
    void reverse(bool forward);
    void reconcile();
    bool covered(QPointF p) const;
    int under(QPointF p) const;
    QPointF screen(int p) const;
    void paintEvent(QPaintEvent *) override;
    void keyPressEvent(QKeyEvent *) override;
    void keyReleaseEvent(QKeyEvent *) override;
    void mouseMoveEvent(QMouseEvent *) override;
    void mousePressEvent(QMouseEvent *) override;
    void mouseReleaseEvent(QMouseEvent *) override;
    void wheelEvent(QWheelEvent *) override;
    void focusOutEvent(QFocusEvent *) override;
    void closeEvent(QCloseEvent *) override;
};
// Existing numeric shortcuts keep their indices. Slot 8 is the new quarter speed.
constexpr array<double, 9> speeds{0, .5, 1, 2, 5, 10, 25, 50, .25};
constexpr double yearSeconds = 60.;
constexpr double ticksPerSecond = Year / yearSeconds;
inline Color gold() {
    return rgb(0xffcf83);
}
inline Color mint() {
    return rgb(0x7ce0bb);
}
inline Color muted() {
    return rgb(0xa6bfcc);
}
