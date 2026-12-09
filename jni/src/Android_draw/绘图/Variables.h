#include "../Image.h"

#define BYTE16 0x00000010

int yxpx,yxpy;
int foeComp;
int MyComp;
int rientation;

float Percentblood;
float isGames;
float Imagerotationangle= 0;
int posx,posy;

double Wwra;

struct Coord {
    float X;
    float Y;
    float SelfX;
    float SelfY;
    float MapX;
    float MapY;

    float W;
    float H;
};

Coord coord;
Coord Coord[BYTE16];
struct Coord AimCoorde;

struct DynamicData {
    struct Coord coord;
};
DynamicData MapPos;

struct CeTemp {
    struct Coord coord;
};
CeTemp ArmPos;

struct WildTemp {
    struct Coord coord;
};
WildTemp WildPos;

struct TrapTemp {
    struct Coord coord;
};
TrapTemp TrapPos;

struct FxwTemp {
    struct Coord coord;
};
FxwTemp FxwPos;

struct Matrix {
long MatrixAddress;
float matrix[BYTE16];
};
Matrix Matrixindex;

struct Heroarray {

int Id[BYTE16];
int FxwId;
int Hp[BYTE16];
int TB4;

int castle;
int visual[BYTE16];
int ownstate;
int camp[BYTE16];
int MaxHp;
int opop,opop2;
int Space1,Space2,Space3,Space4,Space3Max,Skill;
int Space1Times,Space2Times,Space3Times,Space4Times;
int state[BYTE16];
int Displacement[BYTE16];
int 人机id[BYTE16];
int 人机阵营[BYTE16];
int 人机等级[BYTE16];
int speed[BYTE16];
int playID[BYTE16];
int SelfId;
int SelfHp;
int SelfSkill;
int SelfSpace1;
int SelfSpace2;
int SelfSpace3;
int SelfVisual;
int SelfSkillId;
int SelfMaxHp;
float SelfVectorX;
float SelfVectorY;
float SelfVectorX2;
float SelfVectorY2;
float SelfVectorX3;
float SelfVectorY3;

long selfarray;
long Heroaddr[BYTE16];
long botaddr[BYTE16];

float prevPosX;
float prevPosY;

float currentPosY[BYTE16];
float currentPosX[BYTE16];
int heroVectorX[BYTE16];
int heroVectorY[BYTE16];
};

Heroarray object;

struct Armyarray {
int Hp;
int cont;
int ArmId;
int ArmCamp;
int Number;

long Array;
long BXArray;

float prevPosX;
float prevPosY;
float currentPosY;
float currentPosX;
};

Armyarray Armobject;

struct Wildarray {
int Cd;
int Hp;
int MaxHp;
int cont;
int XJId;
int XjCamp;
int WildId;
int Maxcd;
int XJCamp;
int Number;
int FxwId;
int FxwCamp;
int FxwNumber;
long Array;
long YGArray;
long XJArray;
long XjArray;
long FxwArray;
long FxwArray2;
float distance[BYTE16];
float prevPosX;
float prevPosY;
float currentPosY;
float currentPosX;
};

Wildarray Wildobject;

struct Flying {
int frequency;
int state;
int stateN;
};

Flying Flyingobj;

extern Vector2 VectorLineStart;
extern Vector2 VectorLineEnd;
