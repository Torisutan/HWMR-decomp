/* What the race shares with the things that happen in it. C++ only. All names are inferred. */
#ifndef RACE_H
#define RACE_H

#define DEGREE 182
#define DUSTS 100
#define DUST_FRAMES 7      /* each is shown for two steps */

typedef struct {
    float vx, vy, vz;
} Vec3f;

/* A puff of dust. */
typedef struct {
    Object *object;
    int unk04;
    Vec3 speed;
    int used;               /* 14 */
    int age;                /* 18 steps */
    int kind;               /* 1c 0 or 1: which pictures */
} Dust;

/* The train seen from above, from its middle. */
typedef struct {
    int x[4];
    int z[4];
    int normalX[2];
    int normalZ[2];
    int size[2];
} TrainBox;


/* Each track has three hidden places that lead into a room with a star. Who finds all three on a track unlocks something. The pairs are for the
   two players. */
class HiddenStars {
public:
    HiddenStars();
    ~HiddenStars();
    void Init();
    void Step();
    bool Enter(short car);          /* if it is at a hidden place */
    bool Touch(short car);
    void Fly(short car);            /* the star, for one step after it was touched */
    void SecondToFirst();
    short Count();                  /* of the stars that were found */
    void Found(short car, short place);
    void Go(short car, short place);        /* into the room */
    void Leave(short car);
    void Draw();                    /* the same quad as fadeDraw, while the star flies */

    char found[3];
    char inside[4];                 /* 03 the car is in a room */
    short place[2];                 /* 08 through which it came, or -1 */
    short room[2];                  /* 0c the other one if the other player is in one already; -1 = never in one */
    char touched[2];                /* 10 */
    float time[2];                  /* 14 steps since then */
    int fade[2];                    /* 1c darkness, or -1 */
    Object *places[3];              /* 24 */
    Object *rooms[2];               /* 30 */
    Object *stars[2];               /* 38 */
    int starX[2], starY[2], starZ[2];       /* 40 where the stars belong */
    int backX[2], backY[2], backZ[2];       /* 58 where the cars came from */
    Gate *gate[2];                  /* 70 their gates there */
    Gate *gateBehind[2];
};

/* A piece of the ribbon that a trail is: a quad from one place to the next. */
class Trail {
public:
    Trail(Vec3 *pos, Vec3f *dir, int life);
    ~Trail();
    Trail *Add(Vec3 *pos, Vec3f *dir);      /* returns the last piece: this one, or a new one */
    void Step(int time, Trail *back);

    Trail *next;
    int length;
    int total;                      /* 08 with all that follow */
    int age;                        /* 0c */
    int life;                       /* 10 */
    bool fresh;                     /* 14 has only one end yet */
    bool even;                      /* 15 changes from piece to piece; not used */
    bool alive;                     /* 16 */
    Vec3 pos;                       /* 18 */
    Vec3 corners[4];                /* 24 seen from pos */
    Vec3f dir;                      /* 54 across the ribbon */
    int unk60[4];
    int id;                         /* 70 */
};

#define TRAILS 10

/* The trails of an extra push (GFX_SPAR). */
class Trails {
public:
    Trails();
    ~Trails();
    void Init();
    void Exit();
    int Add(int trail, Vec3 *pos, Vec3f *dir, int life);     /* returns the number of the trail; -1 for a new one */
    void Step(int time);
    void Draw(Object *camera);

    Trail **list;                   /* of TRAILS; the first piece of each */
    int next;                       /* the entry for the next new trail */
};

/* A shock wave that runs over the picture like a ring on water. The software renderer bends the finished picture, one cell for every 2, 4 or 5 pixels;
   with Direct3D it is a textured square that grows. One wave for each player: with two players each half of the screen has its own. */
#define WAVE_W 160
#define WAVE_H 120
#define WAVE_STAMP 256              /* size of the table with the shape of the ring */
#define WAVE_LINES 800

class ScreenEffect {
public:
    ScreenEffect();
    ~ScreenEffect();
    void Clear();
    void Start(int kind, Vec3 *pos);        /* 1 = one player, 2 and 3 = first and second of two, 4 = both */
    int State();                            /* the kind; the top bit is set if the picture is bent */
    void Draw(Object *camera);              /* for each view, and with 0 at the end */
    void DrawSquare(Object *camera);
    void Bend(u_char *src, u_char *dst, int size, int srcPitch, int dstPitch);
    void Step(int time);
    void Advance(int time);
    void Spread(int wave, int time);
    void Stamp(int wave);
    void Bend2(u_char *src, u_char *dst, int sides);
    void Bend4(u_char *src, u_char *dst, int sides);
    void Bend5(u_char *src, u_char *dst, int sides);

    bool fits;                      /* the screen has just the size for the cells */
    int *stamp;                     /* 04 heights, WAVE_STAMP squared */
    Vec3 pos[2];                    /* 08 where each wave starts */
    Vec3 screen[2];                 /* 20 the same on the screen; x is -1 until it was calculated */
    int lines[WAVE_LINES];          /* 38 offsets of the lines of the picture */
    int srcPitch;                   /* cb8 */
    int dstPitch;
    int size;                       /* cc0 pixels in a cell */
    int *heights[2][2];             /* cc4 of the cells; only the first of each pair is used */
    int time[2];                    /* cd4 */
    int unkcdc[2];                  /* cleared only */
    char second[2];                 /* ce4 which of the pair; never set */
    char kind;                      /* ce6 0 = no wave */
    char unkce7;
    int heap;                       /* ce8 */
    int tpage;                      /* cec texture of the square */
    int u[4];                       /* cf0 */
    int v[4];                       /* d00 */
    int view;                       /* d10 number of the view that is drawn */
};

/* A triangle cut out of the texture of a car. */
class Shard {
public:
    Shard(Shard **list, Car *car);
    ~Shard();

    int unk00;
    int life;                       /* 04 */
    Vec3 pos;                       /* 08 */
    int u, v;                       /* 14 */
    Vec3 speed;                     /* 1c */
    int x[3], y[3], z[3];           /* 28 the corners, seen from pos */
    int du[3], dv[3];               /* 4c the same in the texture */
    Shard **list;                   /* 64 */
    Shard *next;
    Shard *prev;
    int texture;                    /* 70 */
};

/* Pieces that fly off a car. */
class Shards {
public:
    Shards();
    ~Shards();
    void Add(Car *car, int count, float life);      /* in seconds */
    void Draw(Object *camera);
    void Exit();
    void Step(int time);

    Shard *first;
};

/* The five best times for each track. The first index is always 0 in the calls known so far. */
class Records {
public:
    int times[4][4][3][5];      /* in hundredths of a second */
    int kinds[4][4][3][5];      /* of the cars */

    char file[260];             /* 780 MAX_PATH */

    Records(char *name);
    ~Records();
    void Load();
    void Save();
    void Default();
    int Place(int unk, int level, int track, int time);     /* from 1; 0 = not good enough */
    void Add(int unk, int level, int track, int time, int kind);
    void Get(int unk, int level, int track, int *time, int *kind, int place);
};

/* Music from the CD, played with MCI. */
typedef struct {
    short minute, second, frame;
} CdTime;

class CdPlayer {
public:
    bool Open(char *drive);
    bool Close();
    bool Play(short track);         /* -1 = the last one again */
    bool Pause();
    bool Stop();
    bool Step(int time);
    bool ReadTracks();
    short Minutes(int frames);
    short Seconds(int frames);
    short Frames(int frames);

    short trackCount;
    short track;
    bool paused;            /* 04 */
    int time;               /* 08 since the place was asked for */
    CdTime tracks[100];     /* 0c where each starts; behind the last one, where that ends */
    MCIDEVICEID device;     /* 264 */
    MCI_OPEN_PARMS open;    /* 268 */
    MCI_SET_PARMS set;      /* 27c */
    MCI_STATUS_PARMS status;    /* 288 */
    MCI_PLAY_PARMS play;    /* 298 */
    MCI_SEEK_PARMS seek;    /* 2a4 not used */
    MCI_GENERIC_PARMS generic;  /* 2ac */
};

/* Words that are typed, and the switches that they set. */
class Cheats {
public:
    Cheats();
    ~Cheats();
    void Clear();
    void Step();
    void Add(char key);
    bool Check(char *word);

    bool allCars;
    bool allDifficulties;
    bool keys;              /* the keys that knock cars off, .. */
    bool oneLap;
    char typed[32];         /* 04 the last 31 keys and a 0 */
};

/* Writes pictures as TGA files. */
class TextureFormat;

class PictureWriter {
public:
    void Init();
    void WriteTexturePages(char *name);
    void WriteScreen(char *name);
    void UnpackColor(TextureFormat *format, u_short color, u_char *r, u_char *g, u_char *b);
    void Save(char *name, int size);        /* under the first number that is free */
    void Delete(char *name);                /* all with numbers */

    int heap;
    u_char *file;
};

extern CdPlayer cdPlayer;
extern Cheats cheats;
extern PictureWriter pictureWriter;
extern Records records;
extern Trails trails;
extern "C" Object *treeRoot;
extern int gameMode;
extern "C" int twoPlayers;
extern int raceStage;
extern int screenSize;
extern Object *playerCameras[2];
extern CameraCall *cameraCalls0[2];
extern CameraCall *cameraCalls1[2];
extern CameraCall *winCalls[2];
extern Object *endTarget;
extern Object *endCamera;
extern CameraCall *endCall;
extern "C" void winCamera(Object *camera, CameraCall *call, char event);
extern "C" void placesShow(Object *camera, CameraCall *call, char event);
extern "C" unsigned int unk468f8c;       /* time of a step, two units */
extern unsigned int unk468f90;
extern Object *train;
extern Object *trainStart;
extern Object *trainEnd;
extern int trainTime;
extern TrainBox trainBox;
extern Object *fan;
extern Object *fanHead;
extern Object *pennants[3][3];
extern int fanSpeed;
extern int fanWait;
extern int fanTurn;
extern bool fanOn;
extern Object *ball;
extern Object *ballShadow;
extern Object *ballPlaces[3];
extern int ballTime;
extern int pennantTime;
extern short knockOutLap;
extern char firstOut;
extern Dust dusts[DUSTS];
extern ObjectType *dustFrames[DUST_FRAMES];
extern ObjectType *dustFrames2[DUST_FRAMES];
extern int (*raceFunc)(void);   /* what the main loop calls */
extern short hudLayout;     /* 0 = small, for two players at the lowest screen mode */
extern char numberShown[];
extern CameraCall *startCalls[2];   /* counts down to the start */
extern CameraCall *resultCall;
extern CameraCall *prizeCall;
extern "C" Object *startObject;
extern "C" Object *treeWorld;
extern "C" Texture *hudTexture;
extern "C" int gameLevel;
extern "C" int world;
extern int raceWon;
extern short raceFade;
extern char unk468fc0;
extern char prizeTaken;
extern u_char keysBefore[256];
extern int mouseLeft, mouseLeftBefore;
extern "C" {
void freeCamera(Object *camera, CameraCall *call, char event);
void chaseCamera(Object *camera, CameraCall *call, char event);
void timesShow(Object *camera, CameraCall *call, char event);
void bestShow(Object *camera, CameraCall *call, char event);
void prizeShow(Object *camera, CameraCall *call, char event);
}
void gatesLoad(char *file);
Gate *gatesRead(void);
void gatesLink(Gate *gate);
void gateMeasure(Gate *gate);
int gameInit(void);
int gameUpdate(void);
int gameExit(void);
int menuInit(void);
extern "C" void fadeDraw(void);
extern "C" int carsInit(void);
void aiInit(void);
void aiUpdate(void);
extern "C" int carsExit(void);
int aiSteer(Car *car, Gate *gate);
extern "C" double debugTime(void);
extern int (*mainFunc)(void);
extern int (*mainExit)(void);
extern char raceQuit;
extern struct Font *fontSmall;
int prizeLocked(short n);
void hudDraw(Object *camera, Texture *texture, u_char u0, u_char v0, u_char u1, u_char v1, short x, short y, short blend);
void numberDraw(Object *camera, short n);
void timeText(char *text, int time);
void padsDrive(void);
void clockStep(void);
void gaugeDraw(Object *camera, Car *car);
extern "C" void raceHud(Object *camera, CameraCall *call, char event);
extern "C" void playerMark(Object *camera, CameraCall *call, char event);
extern struct Font *fontLarge;
extern "C" int kindGas[];       /* for each kind of car: the most gas a player gives */
extern short prizeKind;     /* the one that was won last */
extern "C" Object *carModels[]; /* for each kind of car */
int prizeUnlock(short n);
extern "C" void padDrive(Object *camera, CameraCall *call, char event);
extern "C" void startCamera(Object *camera, CameraCall *call, char event);
extern short prizeKinds[];  /* the kind of car that can be won */
extern "C" int carTotal;        /* with those that are out */
extern char winnerSound;
extern ScreenEffect *screenEffect;
extern Shards shards;
extern "C" Gate *firstGate;
extern Gate *lastGate;
extern "C" void blastCamera(Object *camera, CameraCall *call, char event);
extern "C" void carRespawn(int car);
extern HiddenStars hiddenStars;
extern int lapCount;

int cameraLookFrom(Object *camera, int x, int y, int z, short roll);
int raceInit(void);
int trackLoad(int track);
int raceRun(void);
void raceStep(int without);
void raceShow(int without);
void raceTimeStep(void);
void gatesStep(void);
void gatePass(int car);
void gatePassOther(int car);
void gateReturn(int car);
void gateReturnOther(int car);
void turnChoose(int car, char back);
void placesFind(void);
void pushesStep(void);
void spawnsStep(void);
void blastsStep(void);
void carsSound(void);
void carsSkid(void);
void dustsStep(void);
void dustAdd(int x, int y, int z, int scale, int speedX, int speedY, int speedZ, int kind);
void propsStep(void);
void carsKnockOut(void);
void trailsStep(void);

#endif
