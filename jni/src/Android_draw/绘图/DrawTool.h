#include "TouchTooT.h"

static void DrawSkillIconSlot(ImDrawList* Draw, const ImVec2& center, float radius, int cdValue, int skillId, int times = 0);

extern double Wwra;

bool g_globalDrawDisabled = false;
bool g_inBounds = true;

static uint64_t exposed = 0;
struct Coord Hero_coord = {0};
struct Coord Self_coord = {0};
struct Coord Arm_coord = {0};
struct Coord Wild_coord = {0};
struct Coord Trap_coord = {0};
struct Coord AIM_coord = {0};

struct MinimapBox {
    float x;
    float y;
    float width;
    float height;
    float centerX;
    float centerY;

    void updateCenter() {
        centerX = x + width * 0.5f;
        centerY = y + height * 0.5f;
    }
};

static MinimapBox g_MinimapBox = {0};

const static float MINIMAP_BOX_BORDER = 3.0f;
const static ImColor MINIMAP_BOX_COLOR = ImColor(255, 255, 255, 180);
const static ImColor MINIMAP_BG_COLOR = ImColor(0, 0, 0, 50);

ImVec2 ClampToMinimapBounds(float x, float y, float objectRadius = 0.0f);
bool IsInMinimapBounds(float x, float y, float objectRadius = 0.0f);
void DrawMinimapBox(ImDrawList* Draw);
void InitMinimapBox();
void CheckBirdDrawUnlock(int heroId, int camp, int heroSpace3);

const static ImColor Paint_yellow = ImColor(255, 255, 0);
const static ImColor Paint_green = ImColor(0, 255, 0);
const static ImColor Paint_red = ImColor(255, 0, 0);
const static ImColor Paint_white = ImColor(255, 255, 255);
const static ImColor Paint_darkwhite = ImColor(200, 200, 200);
const static ImColor Paint_lightblue = ImColor(0, 255, 255);
ImVec4 半透明黑色ImVec4 = ImVec4(0.184314f, 0.211765f, 0.235294f, 0.5f);

const static float TXdx =yxpy*0.020834f;
const static float TXdx1 = yxpy * 0.020534f;
const static float TXdx2 = yxpy * 0.015534f;
const static float soldiers_dx = yxpy * (double)1000.001851851851851851;
const static float CDjs_X = yxpx * 0.337250f;
const static float CDjs_Y = yxpy * 0.006481f;
const static float intervalcdX = yxpx * 0.025200f;
const static float intervalcdX1 = intervalcdX+150.0f;
const static float intervalcdX2 = intervalcdX+150.0f;
const static float intervalcdX3 = intervalcdX+150.0f;
const static float intervalcdX4 = intervalcdX+150.0f;
const static float intervalcdY = yxpy * 0.032407f;
const static float intervalcdY1 = intervalcdY+20.0f;
const static float skills_dx = yxpy * (double)0.006481481481481481;
const static float skills_txt_dx = skills_dx * 4.0f;
const static float skills_txt_dx1 = skills_dx * 6.0f;
const static float CDjs_X1= yxpx * 0.30325f;
const static float CDjs_Y1 = yxpy * 0.047777f;
const static float intervalcdXX = yxpx * 0.027200f;
const static float intervalcdYY = yxpy * 0.052407f;
const static float skills_dx1 = yxpy * (double)0.006481481481481481;
const static float skills_txt_dx2 = skills_dx * 4.0f;
const static float 小地图误差 = yxpy * 0.012685185185185185;
const static float 小地图误差X = yxpx * 0.05625f;

static void DrawSkillIconSlot(ImDrawList* Draw, const ImVec2& center, float radius, int cdValue, int skillId, int times)
{
    float r = radius * 1.8f;
    ImTextureID tex = (ImTextureID)SkillsPortraitVK[skillId].DS;
    ImTextureID fallback = (ImTextureID)SkillsPortraitVK[0].DS;

    ImVec2 min(center.x - r, center.y - r);
    ImVec2 max(center.x + r, center.y + r);

    ImU32 tint = cdValue > 0 ? IM_COL32(150, 150, 150, 220) : IM_COL32(255, 255, 255, 255);
    Draw->AddImage(tex ? tex : fallback, min, max, ImVec2(0, 0), ImVec2(1, 1), tint);

    if (cdValue > 0)
    {
        std::string cdText = std::to_string(cdValue);
        ImVec2 textSize = ImGui::CalcTextSize(cdText.c_str());
        ImVec2 textPos(min.x + (max.x - min.x - textSize.x) * 0.5f,
                       min.y + (max.y - min.y - textSize.y) * 0.5f - r * 0.05f);
        Draw->AddText(NULL, skills_txt_dx1, textPos, IM_COL32(255, 255, 255, 255), cdText.c_str());
    }

    if (times > 0)
    {
        std::string timesText = "x" + std::to_string(times);
        ImVec2 timesSize = ImGui::CalcTextSize(timesText.c_str());
        ImVec2 timesPos(center.x - timesSize.x * 0.5f,
                        center.y + r * 0.25f);
        Draw->AddText(NULL, skills_txt_dx1 * 0.7f, timesPos, IM_COL32(255, 255, 255, 255), timesText.c_str());
    }
}

extern int socket_fd;

extern int mindex;
extern float minAngle;

extern long localplayerCamp;

extern Vector2 FirstPos;
extern Vector2 CurrentPos;
extern Vector2 downPos;
extern Vector2 upLoadPos;
extern Vector2 Angle;

void HeroCoor(struct Coord coor1)
{
    Hero_coord = CalMatrixMem(coor1, Matrixindex.matrix);
    Hero_coord.X = Hero_coord.X + (config.EntityX*100);
    Hero_coord.Y = Hero_coord.Y + (config.EntityY*100);

}
void Aimcoor(struct Coord coor1)
{
    AIM_coord = CalMatrixMem(coor1, Matrixindex.matrix);
    AIM_coord.X = AIM_coord.X ;
    AIM_coord.Y = AIM_coord.Y ;

}
void SelfCoor(struct Coord coor1)
{
    Self_coord = SelfCalMatrixMem(coor1, Matrixindex.matrix);
    Self_coord.X = Self_coord.X + config.EntityX;
    Self_coord.Y = Self_coord.Y + config.EntityY;

}

void ArmCoor(struct Coord coor1)
{
    Arm_coord = CalMatrixMem(coor1, Matrixindex.matrix);
    Arm_coord.X = Arm_coord.X + (config.EntityX*100);
    Arm_coord.Y = Arm_coord.Y + (config.EntityY*100);
}

void WildCoor(struct Coord coor1)
{
    Wild_coord = CalMatrixMem(coor1, Matrixindex.matrix);
    Wild_coord.X = Wild_coord.X + config.EntityX;
    Wild_coord.Y = Wild_coord.Y + config.EntityY;
}

void TrapCoor(struct Coord coor1)
{
    Trap_coord = CalMatrixMem(coor1, Matrixindex.matrix);
    Trap_coord.X = Trap_coord.X + config.EntityX;
    Trap_coord.Y = Trap_coord.Y + config.EntityY;
}

void DrawArcBlood(ImDrawList* Draw,float x,float y,float hp,float Maxhp,int visual,float TXdx)
{

    Draw->AddCircleArc(ImVec2(x , y), TXdx * 0.98 * config.Txsize, ImVec2(0, 360), Paint_darkwhite, 0, 5.0f);
    if(config.BloodBarStyle == 0)
    {
    hp = (hp * 100 / Maxhp)*3.6;
    if(visual==257)
    {
    Draw->AddCircleArc({x, y}, TXdx*0.98 * config.Txsize, ImVec2(0, hp), ImGui::ColorConvertFloat4ToU32(config.color1), 0, 6.0f);
    }
    else
    {
    ImU32 black = IM_COL32(0, 0, 0, 100);
    Draw->AddCircleArc({x, y}, TXdx*0.98 * config.Txsize, ImVec2(0, hp), ImGui::ColorConvertFloat4ToU32(config.color2), 0, 6.0f);
    Draw->AddCircleFilled({x, y}, TXdx*1.08* config.Txsize, black);
    }
    }else if(config.BloodBarStyle == 1){

    float ww= TXdx * 2 * config.Txsize;
    float yy = y + TXdx * 1.2 * config.Txsize;
    float 偏差 = TXdx * 0.98 * config.Txsize;

    float filledWidth = ww* (hp / Maxhp);

    float x2 = x;
    x=x-TXdx*0.98* config.Txsize;

    if(visual==257)
    {

    Draw->AddCircleArc({x+偏差, y}, TXdx*0.98* config.Txsize, ImVec2(0, 360), ImGui::ColorConvertFloat4ToU32(config.color1), 0, 5.0f);

    Draw->AddRect({x-1, static_cast<float>(yy-6)}, {x + ww+1, static_cast<float>(yy+3)}, IM_COL32(0, 0, 0, 255), 1, 0, 1.5f);

    Draw->AddRectFilled({x, static_cast<float>(yy-5)}, {x + ww, static_cast<float>(yy+2)}, ImGui::ColorConvertFloat4ToU32(半透明黑色ImVec4), 1, 0);
    Draw->AddRectFilled({x , static_cast<float>(yy-5)}, {x + filledWidth, static_cast<float>(yy+2)}, ImGui::ColorConvertFloat4ToU32(config.color1), 1, 0);
    }
    else
    {
    Draw->AddCircleArc({x+偏差, y}, TXdx*0.98*config.Txsize, ImVec2(0, 360), ImGui::ColorConvertFloat4ToU32(config.color2), 0, 5.0f);
    ImU32 black = IM_COL32(0, 0, 0, 100);

    Draw->AddRect({x-1, static_cast<float>(yy-6)}, {x + ww+1, static_cast<float>(yy+3)}, IM_COL32(0, 0, 0, 255), 1, 0, 1.5f);

    Draw->AddRectFilled({x, static_cast<float>(yy-5)}, {x + ww, static_cast<float>(yy+2)}, ImGui::ColorConvertFloat4ToU32(半透明黑色ImVec4), 1, 0);
    Draw->AddRectFilled({x , static_cast<float>(yy-5)}, {x + filledWidth, static_cast<float>(yy+2)}, ImGui::ColorConvertFloat4ToU32(config.color2), 1, 0);
    Draw->AddCircleFilled({x2, y}, TXdx*1.08* config.Txsize, black);
    }

    }
}

void Drawavatar(ImDrawList* Draw,ImTextureID handId,float x,float y,int id,float TXdx)
{
    Draw->AddImage(handId != NULL ? handId : 0, {(int)x - TXdx*0.98f* config.Txsize, (int)y - TXdx*0.98f* config.Txsize}, {(int)x + TXdx*0.98f* config.Txsize, (int)y + TXdx*0.98f* config.Txsize});
}

void Drawray(ImDrawList* Draw)
{

Draw->AddLine(ImVec2(yxpx/2, yxpy/2), ImVec2(Hero_coord.X, Hero_coord.Y ), ImGui::ColorConvertFloat4ToU32(config.color3), 0.6f * config.Raythickness);

}

void Drawentity(ImDrawList* Draw,int id,ImTextureID handId,float hp,float Maxhp,float TXdx,int visual)
{

    if (config.Entityjudgment == 1 && visual == 257) {
        return;
    }

    hp = (hp * 100 / Maxhp)*3.6;
    float upOffset = TXdx * 1.5f ;

    if(visual==257)
    {

        Draw->AddImage(handId!= NULL ? handId: 0, {(int)Hero_coord.X - TXdx*0.88f* config.Txsize, (int)Hero_coord.Y-TXdx*0.88f* config.Txsize - upOffset}, {(int)Hero_coord.X + TXdx*0.88f* config.Txsize, (int)Hero_coord.Y+TXdx*0.88f* config.Txsize - upOffset});
        Draw->AddCircleArc({Hero_coord.X, Hero_coord.Y - upOffset}, TXdx*0.88f* config.Txsize, ImVec2(0, 360), Paint_white, 0, 4.0f);
        Draw->AddCircleArc({Hero_coord.X, Hero_coord.Y - upOffset}, TXdx*0.88f* config.Txsize, ImVec2(0, hp), ImGui::ColorConvertFloat4ToU32(config.color1), 0, 4.0f);
    }
    else
    {

        Draw->AddImage(handId!= NULL ? handId: 0, {(int)Hero_coord.X - TXdx*0.88f* config.Txsize, (int)Hero_coord.Y-TXdx*0.88f* config.Txsize - upOffset}, {(int)Hero_coord.X + TXdx*0.88f* config.Txsize, (int)Hero_coord.Y+TXdx*0.88f* config.Txsize - upOffset});
        Draw->AddCircleArc({Hero_coord.X, Hero_coord.Y - upOffset}, TXdx*0.88f* config.Txsize, ImVec2(0, 360), Paint_white, 0, 4.0f);
        Draw->AddCircleArc({Hero_coord.X, Hero_coord.Y - upOffset}, TXdx*0.88f* config.Txsize, ImVec2(0, hp), ImGui::ColorConvertFloat4ToU32(config.color2), 0, 4.0f);
    }
}

void DrawBox(ImDrawList* Draw, int id, ImTextureID handId, float hpb, float maxhp, int visual, int index, int Target, bool isBot)
{

    ImU32 boxColor = (index == Target) ?
        ImGui::ColorConvertFloat4ToU32(ImVec4(1.0f, 0.0f, 0.0f, 1.0f)) :
        ImGui::ColorConvertFloat4ToU32(config.color4);

    auto DrawRectangle = [&]() {
        ImVec2 rectMin((int)Hero_coord.X - (Hero_coord.H * 0.4), (int)Hero_coord.Y - (Hero_coord.H * 1.1f));
        ImVec2 rectMax((int)Hero_coord.X + (Hero_coord.H * 0.4), (int)Hero_coord.Y + (Hero_coord.H * 0.1f));
        Draw->AddRect(rectMin, rectMax, boxColor, 0.0f, 0, 2.5f);

        if (isBot && 机器人.DS != NULL)
        {
            float texWidth  = Hero_coord.H * 0.25f;
            float texHeight = Hero_coord.H * 0.25f;
            ImVec2 texMin(rectMin.x + (rectMax.x - rectMin.x - texWidth) * 0.5f,
                          rectMin.y - texHeight - 2.0f);
            ImVec2 texMax(texMin.x + texWidth, texMin.y + texHeight);
            Draw->AddImage((ImTextureID)机器人.DS, texMin, texMax);
        }
    };
    auto Drawhealthbar = [&]() {
    float max_hp_percentage = 1.0f;
    float current_hp_percentage = (float)hpb / (float)maxhp;
    float bar_width = Hero_coord.H * 0.15f;
    float bar_height = Hero_coord.H * 1.25f;
    float corner_radius = 5.0f;

    Draw->AddRectFilled(
    ImVec2((int)Hero_coord.X-20 - bar_width / 2 + corner_radius - (-Hero_coord.H*0.65f), (int)Hero_coord.Y + corner_radius - (Hero_coord.H*1.1f)),
    ImVec2((int)Hero_coord.X-20 + bar_width / 2 - corner_radius - (-Hero_coord.H*0.65f), (int)Hero_coord.Y + bar_height - corner_radius - (Hero_coord.H*1.2f)),
    Paint_white,
    corner_radius
    );

    float current_hp_fill_height = bar_height * current_hp_percentage;
    float fill_correction_factor = 1.1f;

    if (current_hp_percentage <= 0.85f) {
    fill_correction_factor = 1.05f;
    }

    float current_hp_fill_start_y = (int)Hero_coord.Y + bar_height - current_hp_fill_height - (Hero_coord.H * fill_correction_factor);

    Draw->AddRectFilled(
    ImVec2((int)Hero_coord.X-20 - bar_width / 2 + corner_radius - (-Hero_coord.H * 0.65f), current_hp_fill_start_y),
    ImVec2((int)Hero_coord.X-20 + bar_width / 2 - corner_radius - (-Hero_coord.H * 0.65f), (int)Hero_coord.Y + bar_height - (Hero_coord.H * 1.2f)),
    ImGui::ColorConvertFloat4ToU32(config.color2),
    corner_radius
    );

    };

if (visual==257)
{
if(config.Boxjudgment==0)
{
DrawRectangle();
}
}
else
{
Drawhealthbar();
DrawRectangle();
}
}

void DrawBack(ImDrawList* Draw,ImTextureID user_texture_id, ImVec2 position, float radius) {

    const ImVec2 p_min(position.x-radius,position.y-radius);
    const ImVec2 p_max(position.x+radius,position.y+radius);

    ImVec2 vertices[4];
    vertices[0].x = p_min.x;
    vertices[0].y = p_min.y;
    vertices[1].x = p_max.x;
    vertices[1].y = p_min.y;
    vertices[2].x = p_max.x;
    vertices[2].y = p_max.y;
    vertices[3].x = p_min.x;
    vertices[3].y = p_max.y;
    RotateRectangle(vertices, 4, Imagerotationangle, true);
    Draw->AddImageQuad(user_texture_id, vertices[0], vertices[1], vertices[2], vertices[3]);
}

void DrawPersonInfoPanel(ImDrawList* Draw,
                         ImTextureID avatar,
                         int campId,
                         int heroId,
                         int botLevel,
                         bool isBot,
                         bool leftSide,
                         int index)
{
    if (!Draw) return;

    const float panelWidth  = g_MinimapBox.width * 0.5f;
    const float panelHeight = yxpy * 0.03125f;
    const float marginY     = yxpy * 0.0010f;

    float baseYTop = g_MinimapBox.y + g_MinimapBox.height + marginY;

    float baseY = baseYTop + index * (panelHeight + marginY);

    float baseX = leftSide
        ? g_MinimapBox.x
        : g_MinimapBox.x + g_MinimapBox.width * 0.5f;

    ImVec2 pMin(baseX, baseY);
    ImVec2 pMax(pMin.x + panelWidth,
                pMin.y + panelHeight);

    ImU32 bgCol;
    ImU32 border;
    if (leftSide) {

        bgCol  = ImGui::ColorConvertFloat4ToU32(ImVec4(0.15f, 0.15f, 0.20f, 0.9f));
        border = ImGui::ColorConvertFloat4ToU32(ImVec4(0.55f, 0.55f, 0.75f, 1.0f));
    } else {

        bgCol  = ImGui::ColorConvertFloat4ToU32(ImVec4(0.22f, 0.08f, 0.08f, 0.9f));
        border = ImGui::ColorConvertFloat4ToU32(ImVec4(0.85f, 0.30f, 0.30f, 1.0f));
    }
    float rounding = 6.0f;

    Draw->AddRectFilled(pMin, pMax, bgCol, rounding);
    Draw->AddRect(pMin, pMax, border, rounding, 0, 1.5f);

    float avatarSize = panelHeight * 0.9f;
    ImVec2 aMin(pMin.x + panelHeight * 0.1f,
                pMin.y + (panelHeight - avatarSize) * 0.5f);
    ImVec2 aMax(aMin.x + avatarSize,
                aMin.y + avatarSize);
    if (avatar != NULL)
    {
        Draw->AddImage(avatar, aMin, aMax);
    }

    const char* tagText = isBot ? "[人机]" : "[真人]";
    ImU32 tagColor = isBot
        ? ImGui::ColorConvertFloat4ToU32(ImVec4(0.9f, 0.7f, 0.1f, 1.0f))
        : ImGui::ColorConvertFloat4ToU32(ImVec4(0.4f, 0.9f, 0.4f, 1.0f));

    ImVec2 textStart(aMax.x + panelHeight * 0.15f,
                     pMin.y + panelHeight * 0.2f);

    float textMarginRight = panelHeight * 0.10f;
    ImVec2 clipMin = pMin;
    ImVec2 clipMax = ImVec2(pMax.x - textMarginRight, pMax.y);
    Draw->PushClipRect(clipMin, clipMax, true);

    ImVec2 shadowOffset = ImVec2(1.0f, 1.0f);
    ImVec2 tagPos(textStart.x, textStart.y);
    ImVec2 tagShadowPos(tagPos.x + shadowOffset.x, tagPos.y + shadowOffset.y);
    Draw->AddText(tagShadowPos,
                  ImGui::ColorConvertFloat4ToU32(ImVec4(0.0f, 0.0f, 0.0f, 0.9f)),
                  tagText);

    char infoBuf[64];
    snprintf(infoBuf, sizeof(infoBuf), "%s %d", tagText, botLevel);
    Draw->AddText(tagPos, tagColor, infoBuf);

    Draw->PopClipRect();
}

void DrawTopskill(ImDrawList* Draw,ImTextureID handId,int id,int visual,int opop,float hp,int Space3,int Space2,int Space1,int Skill,int TB4,int Space1Times=0,int Space2Times=0,int Space3Times=0)
{
const static float CDjs_X1= yxpx * 0.30325f;
const static float CDjs_Y1 = yxpy * 0.047777f;
const static float intervalcdXX = yxpx * 0.027200f;
const static float intervalcdYY = yxpy * 0.052407f;
const static float skills_dx1 = yxpy * (double)0.006481481481481481;
const static float skills_txt_dx2 = skills_dx * 4.0f;
const static float TXdx =yxpy*0.020834f;

float Theoffset_X = CDjs_X1 +小地图误差X-25 + (config.Mbabout * 100);
float Theoffset_Y = CDjs_Y1 + (config.Mbupdown * 100);

float CDdrawXY[9][2] = {
{(float)(Theoffset_X +  intervalcdX2 * opop-60), (float)(Theoffset_Y + intervalcdY * 0.5)},

{(float)(Theoffset_X +  intervalcdX1 * opop-55), (float)(Theoffset_Y + (TXdx) + intervalcdY1 * 1.5)},
{(float)(Theoffset_X +  intervalcdX3 * opop+20), (float)(Theoffset_Y + TXdx + intervalcdY1 * 0.3)},
{(float)(Theoffset_X +  intervalcdX4 * opop-10), (float)(Theoffset_Y + TXdx + intervalcdY1 *1.5)},
{(float)(Theoffset_X +  intervalcdX4 * opop+40), (float)(Theoffset_Y + TXdx + intervalcdY1 *1.5)},
{(float)(Theoffset_X +  intervalcdX4 * opop-120), (float)(Theoffset_Y + TXdx + intervalcdY1 *1.0)},
{(float)(Theoffset_X +  intervalcdX4 * opop-20), (float)(Theoffset_Y + TXdx + intervalcdY1 *2.85)},

};

CDdrawXY[1][0] = CDdrawXY[1][0] + (TXdx/14.0f);
CDdrawXY[0][1] = CDdrawXY[0][1] + (TXdx) + (TXdx/5.0f);
CDdrawXY[1][1] = CDdrawXY[1][1] + (TXdx) + (TXdx/5.0f);

CDdrawXY[3][1] = CDdrawXY[3][1] + (TXdx) + (TXdx/5.0f);
CDdrawXY[4][1] = CDdrawXY[4][1] + (TXdx) + (TXdx/5.0f);

Draw->AddImage(handId!= NULL ?  handId: 0, {CDdrawXY[1][0] - TXdx*0.98f, CDdrawXY[0][1] - TXdx*0.98f}, {CDdrawXY[1][0] + TXdx*0.98f, CDdrawXY[0][1] + TXdx*0.98f});

ImVec2 rect_min = ImVec2(CDdrawXY[1][0] - 35 , CDdrawXY[0][1] - 30 );
ImVec2 rect_max = ImVec2(CDdrawXY[4][0] + 10 , CDdrawXY[4][1] + 25 );

ImU32 filled_color = ImGui::ColorConvertFloat4ToU32(ImVec4(1.0f, 1.0f, 1.0f, 0.2f));

ImU32 border_color = ImGui::ColorConvertFloat4ToU32(ImVec4(1.0f, 1.0f, 1.0f, 0.2f));
float rounding = 10.0f;
Draw->AddRect(rect_min, rect_max, border_color, rounding);
Draw->AddRectFilled(rect_min, rect_max, filled_color, rounding);

if(visual==257)
{

Draw->AddCircleArc(ImVec2(CDdrawXY[1][0], CDdrawXY[0][1]),TXdx*0.98,ImVec2(0, 360), Paint_white,  0, 5);
Draw->AddCircleArc(ImVec2(CDdrawXY[1][0], CDdrawXY[0][1]),TXdx*0.98, ImVec2(0, hp),  ImGui::ColorConvertFloat4ToU32(config.color1), 0, 5);
}
else
{
Draw->AddCircleArc(ImVec2(CDdrawXY[1][0], CDdrawXY[0][1]),TXdx*0.98,ImVec2(0, 360), Paint_white,  0, 5);
Draw->AddCircleArc(ImVec2(CDdrawXY[1][0], CDdrawXY[0][1]), TXdx*0.98, ImVec2(0, hp), ImGui::ColorConvertFloat4ToU32(config.color2), 0, 5);
}

auto drawIconSlotTop = [&](const ImVec2& center, int cd, int skillId, int times) {
    float radius = 10.0f;
    DrawSkillIconSlot(Draw, center, radius, cd, skillId, 0);
    if (times > 0) {
        std::string timesText = "x" + std::to_string(times);
        ImVec2 timesSize = ImGui::CalcTextSize(timesText.c_str());
        ImVec2 pos(center.x - timesSize.x * 0.5f, center.y - timesSize.y * 0.5f);
        Draw->AddText(NULL, skills_txt_dx * 0.9f, pos, Paint_white, timesText.c_str());
    }
};

ImVec2 circleCenter3(CDdrawXY[0][0] - (TXdx/15) - ImGui::CalcTextSize("大").x / 3, CDdrawXY[1][1] - (TXdx/5.4));
float radius3 = 10.0f;

bool showTimes3 = (config.SkillTimes && Space3Times > 0 && Space3Times < 6);

if (config.SkillStyle == 1)
{
    int skillId3 = id * 100 + 30;
    int cd3 = Space3;
    drawIconSlotTop(circleCenter3, cd3, skillId3, showTimes3 ? Space3Times : 0);
}
else
{
    if (Space3 <= 0) {
        if (showTimes3) {

            string timesText = "x" + std::to_string(Space3Times);
            ImVec2 timesSize = ImGui::CalcTextSize(timesText.c_str());
            ImVec2 timesPos(
                circleCenter3.x - timesSize.x * 0.5f,
                circleCenter3.y - timesSize.y * 0.5f
            );
            Draw->AddText(NULL, skills_txt_dx * 0.8f, timesPos, Paint_white, timesText.c_str());
        } else {

            Draw->AddCircleFilled(circleCenter3, radius3, ImGui::ColorConvertFloat4ToU32(config.Skill3Color), 12);
        }
    } else {

        string text3 = std::to_string(Space3);
        ImVec2 textSize3 = ImGui::CalcTextSize(text3.c_str());

        if (showTimes3) {

            ImVec2 cdPos(
                circleCenter3.x - textSize3.x * 0.5f,
                circleCenter3.y - textSize3.y - 2.0f
            );
            Draw->AddText(NULL, skills_txt_dx * 0.9f, cdPos, Paint_white, text3.c_str());

            string timesText = "x" + std::to_string(Space3Times);
            ImVec2 timesSize = ImGui::CalcTextSize(timesText.c_str());
            ImVec2 timesPos(
                circleCenter3.x - timesSize.x * 0.5f,
                circleCenter3.y + 2.0f
            );
            Draw->AddText(NULL, skills_txt_dx * 0.7f, timesPos, Paint_white, timesText.c_str());
        } else {

            ImVec2 textPos3(
                circleCenter3.x - textSize3.x * 0.5f,
                circleCenter3.y - textSize3.y * 0.5f
            );
            Draw->AddText(NULL, skills_txt_dx, textPos3, Paint_white, text3.c_str());
        }
    }
}

ImVec2 circleCenter2(CDdrawXY[3][0] - (TXdx/10) - ImGui::CalcTextSize("二").x / 3, CDdrawXY[3][1] - (TXdx/5.4));
float radius2 = 10.0f;

bool showTimes2 = (config.SkillTimes && Space2Times > 0 && Space2Times < 6);

if (config.SkillStyle == 1)
{
    int skillId2 = id * 100 + 20;
    int cd2 = Space2;
    drawIconSlotTop(circleCenter2, cd2, skillId2, showTimes2 ? Space2Times : 0);
}
else
{
    if (Space2 <= 0) {
        if (showTimes2) {

            string timesText = "x" + std::to_string(Space2Times);
            ImVec2 timesSize = ImGui::CalcTextSize(timesText.c_str());
            ImVec2 timesPos(
                circleCenter2.x - timesSize.x * 0.5f,
                circleCenter2.y - timesSize.y * 0.5f
            );
            Draw->AddText(NULL, skills_txt_dx * 0.8f, timesPos, Paint_white, timesText.c_str());
        } else {

            Draw->AddCircleFilled(circleCenter2, radius2, ImGui::ColorConvertFloat4ToU32(config.Skill2Color), 12);
        }
    } else {

        string text2 = std::to_string(Space2);
        ImVec2 textSize2 = ImGui::CalcTextSize(text2.c_str());

        if (showTimes2) {

            ImVec2 cdPos(
                circleCenter2.x - textSize2.x * 0.5f,
                circleCenter2.y - textSize2.y - 2.0f
            );
            Draw->AddText(NULL, skills_txt_dx * 0.9f, cdPos, Paint_white, text2.c_str());

            string timesText = "x" + std::to_string(Space2Times);
            ImVec2 timesSize = ImGui::CalcTextSize(timesText.c_str());
            ImVec2 timesPos(
                circleCenter2.x - timesSize.x * 0.5f,
                circleCenter2.y + 2.0f
            );
            Draw->AddText(NULL, skills_txt_dx * 0.7f, timesPos, Paint_white, timesText.c_str());
        } else {

            ImVec2 textPos2(
                circleCenter2.x - textSize2.x * 0.5f,
                circleCenter2.y - textSize2.y * 0.5f
            );
            Draw->AddText(NULL, skills_txt_dx, textPos2, Paint_white, text2.c_str());
        }
    }
}

ImVec2 circleCenter1(CDdrawXY[4][0] - (TXdx/10) - ImGui::CalcTextSize("二").x / 3, CDdrawXY[4][1] - (TXdx/5.4));
float radius1 = 10.0f;

bool showTimes1 = (config.SkillTimes && Space1Times > 0 && Space1Times < 6);

if (config.SkillStyle == 1)
{
    int skillId1 = id * 100 + 10;
    int cd1 = Space1;
    drawIconSlotTop(circleCenter1, cd1, skillId1, showTimes1 ? Space1Times : 0);
}
else
{
    if (Space1 <= 0) {
        if (showTimes1) {

            string timesText = "x" + std::to_string(Space1Times);
            ImVec2 timesSize = ImGui::CalcTextSize(timesText.c_str());
            ImVec2 timesPos(
                circleCenter1.x - timesSize.x * 0.5f,
                circleCenter1.y - timesSize.y * 0.5f
            );
            Draw->AddText(NULL, skills_txt_dx * 0.8f, timesPos, Paint_white, timesText.c_str());
        } else {

            Draw->AddCircleFilled(circleCenter1, radius1, ImGui::ColorConvertFloat4ToU32(config.Skill1Color), 12);
        }
    } else {

        string text1 = std::to_string(Space1);
        ImVec2 textSize1 = ImGui::CalcTextSize(text1.c_str());

        if (showTimes1) {

            ImVec2 cdPos(
                circleCenter1.x - textSize1.x * 0.5f,
                circleCenter1.y - textSize1.y - 2.0f
            );
            Draw->AddText(NULL, skills_txt_dx * 0.9f, cdPos, Paint_white, text1.c_str());

            string timesText = "x" + std::to_string(Space1Times);
            ImVec2 timesSize = ImGui::CalcTextSize(timesText.c_str());
            ImVec2 timesPos(
                circleCenter1.x - timesSize.x * 0.5f,
                circleCenter1.y + 2.0f
            );
            Draw->AddText(NULL, skills_txt_dx * 0.7f, timesPos, Paint_white, timesText.c_str());
        } else {

            ImVec2 textPos1(
                circleCenter1.x - textSize1.x * 0.5f,
                circleCenter1.y - textSize1.y * 0.5f
            );
            Draw->AddText(NULL, skills_txt_dx, textPos1, Paint_white, text1.c_str());
        }
    }
}

if (Skill > 0) {
ImTextureID tubiaoid;
if(TB4!=0){
if(TB4==801162){
            tubiaoid=(ImTextureID)SkillsPortraitVK[TB4-800000].DS;
}else{
            tubiaoid=(ImTextureID)SkillsPortraitVK[TB4].DS;
}
}else{
        tubiaoid=(ImTextureID)SkillsPortraitVK[0].DS;
}

    ImTextureID tubiaoid2=(ImTextureID)SkillsPortraitVK[0].DS;

    Draw->AddImage(tubiaoid != NULL ? tubiaoid : tubiaoid2,
                  {(float)CDdrawXY[2][0] - TXdx, CDdrawXY[2][1] - TXdx},
                  {(float)CDdrawXY[2][0] + TXdx, CDdrawXY[2][1] + TXdx});

ImVec2 circleCenter = {(CDdrawXY[2][0]), (CDdrawXY[2][1])};
float circleRadius = TXdx;
ImU32 black = IM_COL32(0, 0, 0, 100);
Draw->AddCircleFilled(circleCenter, circleRadius, black);

    string test = std::to_string(Skill);

    ImVec2 textSize = ImGui::CalcTextSize(test.c_str());

    ImVec2 textPos(
        circleCenter.x - textSize.x * 0.5f,
        circleCenter.y - textSize.y * 0.5f
    );

    Draw->AddText(NULL, skills_txt_dx, textPos, Paint_white, test.c_str());
} else {
ImTextureID tubiaoid;
if(TB4!=0){
if(TB4==801162){
            tubiaoid=(ImTextureID)SkillsPortraitVK[TB4-800000].DS;
}else{
            tubiaoid=(ImTextureID)SkillsPortraitVK[TB4-0].DS;
}
}else{
        tubiaoid=(ImTextureID)SkillsPortraitVK[0].DS;
}
    ImTextureID tubiaoid2=(ImTextureID)SkillsPortraitVK[0].DS;

    Draw->AddImage(tubiaoid != NULL ? tubiaoid : tubiaoid2,
                  {(float)CDdrawXY[2][0] - TXdx, CDdrawXY[2][1] - TXdx},
                  {(float)CDdrawXY[2][0] + TXdx, CDdrawXY[2][1] + TXdx});
}
}

void DrawTopskill2(ImDrawList* Draw,ImTextureID handId,int id,int visual,int opop2,float hp,int Space3,int Space4,int Space2,int Space1,int Skill,int TB4,int Space1Times=0,int Space2Times=0,int Space3Times=0,int Space4Times=0)
{
const static float CDjs_X1= yxpx * 0.30325f;
const static float CDjs_Y1 = yxpy * 0.047777f;
const static float intervalcdXX = yxpx * 0.027200f;
const static float intervalcdYY = yxpy * 0.052407f;
const static float skills_dx1 = yxpy * (double)0.006481481481481481;
const static float skills_txt_dx2 = skills_dx * 4.0f;
const static float TXdx =yxpy*0.020834f;

float Theoffset_X = CDjs_X1 +小地图误差X-25 + (config.Mbabout * 100);
float Theoffset_Y = CDjs_Y1 + (config.Mbupdown * 100);
float CDdrawXY1[3][2] = {
{(float)(Theoffset_X +  intervalcdXX * opop2), (float)(Theoffset_Y + intervalcdYY * 0.0)},
{(float)(Theoffset_X +  intervalcdXX* opop2), (float)(Theoffset_Y + (TXdx/2) + intervalcdYY * 0.7)},
{(float)(Theoffset_X +  intervalcdXX* opop2), (float)(Theoffset_Y + (TXdx/1) + intervalcdYY * 1.4)}
};

Draw->AddImage(handId!= NULL ?  handId: 0, {CDdrawXY1[1][0] - TXdx, CDdrawXY1[0][1] - TXdx}, {CDdrawXY1[1][0] + TXdx, CDdrawXY1[0][1] + TXdx});
if(visual==257)
{

Draw->AddCircleArc(ImVec2(CDdrawXY1[1][0], CDdrawXY1[0][1]),TXdx*0.98,ImVec2(0, 360), Paint_white,  0, 5);
Draw->AddCircleArc(ImVec2(CDdrawXY1[1][0], CDdrawXY1[0][1]),TXdx*0.98, ImVec2(0, hp),  ImGui::ColorConvertFloat4ToU32(config.color1), 0, 5);
}
else
{
Draw->AddCircleArc(ImVec2(CDdrawXY1[1][0], CDdrawXY1[0][1]),TXdx*0.98,ImVec2(0, 360), Paint_white,  0, 5);
Draw->AddCircleArc(ImVec2(CDdrawXY1[1][0], CDdrawXY1[0][1]), TXdx*0.98, ImVec2(0, hp), ImGui::ColorConvertFloat4ToU32(config.color2), 0, 5);
}

auto drawIconSlot = [&](const ImVec2& center, int cd, int skillId, int times, float fontScale) {
    float radius = 10.0f;
    DrawSkillIconSlot(Draw, center, radius, cd, skillId, 0);
    if (times > 0) {
        std::string timesText = "x" + std::to_string(times);
        ImVec2 timesSize = ImGui::CalcTextSize(timesText.c_str());
        ImVec2 pos(center.x - timesSize.x * 0.5f, center.y - timesSize.y * 0.5f);
        Draw->AddText(NULL, fontScale, pos, Paint_white, timesText.c_str());
    }
};
if(id==125 || id==153 || id==176 || id==179 || id==182 || id==191 || id==225 || id==507 || id==509)
{
ImVec2 circleCenter4((float)CDdrawXY1[2][0], (float)CDdrawXY1[2][1]);
float radius4 = 10.0f;

bool showTimes4 = (config.SkillTimes && Space4Times > 0 && Space4Times < 6);
float skillOffsetScale = (config.SkillStyle == 1) ? 1.5f : 1.0f;

{
    if (config.SkillStyle == 1) {
        drawIconSlot(circleCenter4, Space4, id * 100 + 30, showTimes4 ? Space4Times : 0, skills_txt_dx2 * 0.9f);
    } else if (Space4 <= 0)
    {
        if (showTimes4) {

            string timesText = "x" + std::to_string(Space4Times);
            ImVec2 timesSize = ImGui::CalcTextSize(timesText.c_str());
            ImVec2 timesPos(
                circleCenter4.x - timesSize.x * 0.5f,
                circleCenter4.y - timesSize.y * 0.5f
            );
            Draw->AddText(NULL, skills_txt_dx2 * 0.8f, timesPos, Paint_white, timesText.c_str());
        } else {

            Draw->AddCircleFilled(circleCenter4, radius4, ImGui::ColorConvertFloat4ToU32(config.color6), 20);
        }
    }
    else
    {

        string text4 = std::to_string(Space4);
        ImVec2 textSize4 = ImGui::CalcTextSize(text4.c_str());

        if (showTimes4) {

            ImVec2 cdPos(
                circleCenter4.x - textSize4.x * 0.5f,
                circleCenter4.y - textSize4.y - 2.0f
            );
            Draw->AddText(NULL, skills_txt_dx2 * 0.9f, cdPos, Paint_white, text4.c_str());

            string timesText = "x" + std::to_string(Space4Times);
            ImVec2 timesSize = ImGui::CalcTextSize(timesText.c_str());
            ImVec2 timesPos(
                circleCenter4.x - timesSize.x * 0.5f,
                circleCenter4.y + 2.0f
            );
            Draw->AddText(NULL, skills_txt_dx2 * 0.7f, timesPos, Paint_white, timesText.c_str());
        } else {

            ImVec2 textPos4(
                circleCenter4.x - textSize4.x * 0.5f,
                circleCenter4.y - textSize4.y * 0.5f
            );
            Draw->AddText(NULL, skills_txt_dx2, textPos4, Paint_white, text4.c_str());
        }
    }
}
if (config.ShowSkill2) {
    ImVec2 circleCenter2((float)CDdrawXY1[2][0], (float)CDdrawXY1[2][1]+30*skillOffsetScale);
    float radius2 = 10.0f;
    bool showTimes2 = (config.SkillTimes && Space2Times > 0 && Space2Times < 6);

    if (config.SkillStyle == 1) {
        drawIconSlot(circleCenter2, Space2, id * 100 + 20, showTimes2 ? Space2Times : 0, skills_txt_dx2 * 0.9f);
    } else {
        if (Space2 <= 0)
        {
            if (showTimes2) {

                string timesText = "x" + std::to_string(Space2Times);
                ImVec2 timesSize = ImGui::CalcTextSize(timesText.c_str());
                ImVec2 timesPos(circleCenter2.x - timesSize.x * 0.5f, circleCenter2.y - timesSize.y * 0.5f);
                Draw->AddText(NULL, skills_txt_dx2 * 0.8f, timesPos, Paint_white, timesText.c_str());
            } else {

                Draw->AddCircleFilled(circleCenter2, radius2, ImGui::ColorConvertFloat4ToU32(config.color6), 20);
            }
        }
        else
        {
            string text2 = std::to_string(Space2);
            ImVec2 textSize2 = ImGui::CalcTextSize(text2.c_str());

            if (showTimes2) {
                ImVec2 cdPos(circleCenter2.x - textSize2.x * 0.5f, circleCenter2.y - textSize2.y - 2.0f);
                Draw->AddText(NULL, skills_txt_dx2 * 0.9f, cdPos, Paint_white, text2.c_str());

                string timesText = "x" + std::to_string(Space2Times);
                ImVec2 timesSize = ImGui::CalcTextSize(timesText.c_str());
                ImVec2 timesPos(circleCenter2.x - timesSize.x * 0.5f, circleCenter2.y + 2.0f);
                Draw->AddText(NULL, skills_txt_dx2 * 0.7f, timesPos, Paint_white, timesText.c_str());
            } else {
                ImVec2 textPos2(circleCenter2.x - textSize2.x * 0.5f, circleCenter2.y - textSize2.y * 0.5f);
                Draw->AddText(NULL, skills_txt_dx2, textPos2, Paint_white, text2.c_str());
            }
        }
    }
}
if (config.ShowSkill1) {
    ImVec2 circleCenter1((float)CDdrawXY1[2][0], (float)CDdrawXY1[2][1]+60*skillOffsetScale);
    float radius1 = 10.0f;
    bool showTimes1 = (config.SkillTimes && Space1Times > 0 && Space1Times < 6);

    if (config.SkillStyle == 1) {
        drawIconSlot(circleCenter1, Space1, id * 100 + 10, showTimes1 ? Space1Times : 0, skills_txt_dx2 * 0.9f);
    } else {
        if (Space1 <= 0)
        {
            if (showTimes1) {

                string timesText = "x" + std::to_string(Space1Times);
                ImVec2 timesSize = ImGui::CalcTextSize(timesText.c_str());
                ImVec2 timesPos(circleCenter1.x - timesSize.x * 0.5f, circleCenter1.y - timesSize.y * 0.5f);
                Draw->AddText(NULL, skills_txt_dx2 * 0.8f, timesPos, Paint_white, timesText.c_str());
            } else {

                Draw->AddCircleFilled(circleCenter1, radius1, ImGui::ColorConvertFloat4ToU32(config.color6), 20);
            }
        }
        else
        {
            string text1 = std::to_string(Space1);
            ImVec2 textSize1 = ImGui::CalcTextSize(text1.c_str());

            if (showTimes1) {
                ImVec2 cdPos(circleCenter1.x - textSize1.x * 0.5f, circleCenter1.y - textSize1.y - 2.0f);
                Draw->AddText(NULL, skills_txt_dx2 * 0.9f, cdPos, Paint_white, text1.c_str());

                string timesText = "x" + std::to_string(Space1Times);
                ImVec2 timesSize = ImGui::CalcTextSize(timesText.c_str());
                ImVec2 timesPos(circleCenter1.x - timesSize.x * 0.5f, circleCenter1.y + 2.0f);
                Draw->AddText(NULL, skills_txt_dx2 * 0.7f, timesPos, Paint_white, timesText.c_str());
            } else {
                ImVec2 textPos1(circleCenter1.x - textSize1.x * 0.5f, circleCenter1.y - textSize1.y * 0.5f);
                Draw->AddText(NULL, skills_txt_dx2, textPos1, Paint_white, text1.c_str());
            }
        }
    }
}
}else
{

    float skillOffsetScale = (config.SkillStyle == 1) ? 1.5f : 1.0f;

if (config.ShowSkill3) {
    ImVec2 circleCenter3((float)CDdrawXY1[2][0], (float)CDdrawXY1[2][1]);
    float radius3 = 10.0f;
    bool showTimes3 = (config.SkillTimes && Space3Times > 0 && Space3Times < 6);
    if (config.SkillStyle == 1) {
        drawIconSlot(circleCenter3, Space3, id * 100 + 30, showTimes3 ? Space3Times : 0, skills_txt_dx2 * 0.9f);
    } else if (Space3 <= 0)
    {
        if (showTimes3) {
            string timesText = "x" + std::to_string(Space3Times);
            ImVec2 timesSize = ImGui::CalcTextSize(timesText.c_str());
            ImVec2 timesPos(circleCenter3.x - timesSize.x * 0.5f, circleCenter3.y - timesSize.y * 0.5f);
            Draw->AddText(NULL, skills_txt_dx2 * 0.8f, timesPos, Paint_white, timesText.c_str());
        } else {
            Draw->AddCircleFilled(circleCenter3, radius3, ImGui::ColorConvertFloat4ToU32(config.color6), 20);
        }
    }
    else
    {
        string text3 = std::to_string(Space3);
        ImVec2 textSize3 = ImGui::CalcTextSize(text3.c_str());

        if (showTimes3) {
            ImVec2 cdPos(circleCenter3.x - textSize3.x * 0.5f, circleCenter3.y - textSize3.y - 2.0f);
            Draw->AddText(NULL, skills_txt_dx2 * 0.9f, cdPos, Paint_white, text3.c_str());

            string timesText = "x" + std::to_string(Space3Times);
            ImVec2 timesSize = ImGui::CalcTextSize(timesText.c_str());
            ImVec2 timesPos(circleCenter3.x - timesSize.x * 0.5f, circleCenter3.y + 2.0f);
            Draw->AddText(NULL, skills_txt_dx2 * 0.7f, timesPos, Paint_white, timesText.c_str());
        } else {
            ImVec2 textPos3(circleCenter3.x - textSize3.x * 0.5f, circleCenter3.y - textSize3.y * 0.5f);
            Draw->AddText(NULL, skills_txt_dx2, textPos3, Paint_white, text3.c_str());
        }
    }
}

if (config.ShowSkill2) {
    ImVec2 circleCenter2((float)CDdrawXY1[2][0], (float)CDdrawXY1[2][1] + 30.0f * skillOffsetScale);
    float radius2 = 10.0f;
    bool showTimes2 = (config.SkillTimes && Space2Times > 0 && Space2Times < 6);

    if (config.SkillStyle == 1) {
        drawIconSlot(circleCenter2, Space2, id * 100 + 20, showTimes2 ? Space2Times : 0, skills_txt_dx2 * 0.9f);
    } else if (Space2 <= 0)
    {
        if (showTimes2) {
            string timesText = "x" + std::to_string(Space2Times);
            ImVec2 timesSize = ImGui::CalcTextSize(timesText.c_str());
            ImVec2 timesPos(circleCenter2.x - timesSize.x * 0.5f, circleCenter2.y - timesSize.y * 0.5f);
            Draw->AddText(NULL, skills_txt_dx2 * 0.8f, timesPos, Paint_white, timesText.c_str());
        } else {
            Draw->AddCircleFilled(circleCenter2, radius2, ImGui::ColorConvertFloat4ToU32(config.color6), 20);
        }
    }
    else
    {
        string text2 = std::to_string(Space2);
        ImVec2 textSize2 = ImGui::CalcTextSize(text2.c_str());

        if (showTimes2) {
            ImVec2 cdPos(circleCenter2.x - textSize2.x * 0.5f, circleCenter2.y - textSize2.y - 2.0f);
            Draw->AddText(NULL, skills_txt_dx2 * 0.9f, cdPos, Paint_white, text2.c_str());

            string timesText = "x" + std::to_string(Space2Times);
            ImVec2 timesSize = ImGui::CalcTextSize(timesText.c_str());
            ImVec2 timesPos(circleCenter2.x - timesSize.x * 0.5f, circleCenter2.y + 2.0f);
            Draw->AddText(NULL, skills_txt_dx2 * 0.7f, timesPos, Paint_white, timesText.c_str());
        } else {
            ImVec2 textPos2(circleCenter2.x - textSize2.x * 0.5f, circleCenter2.y - textSize2.y * 0.5f);
            Draw->AddText(NULL, skills_txt_dx2, textPos2, Paint_white, text2.c_str());
        }
    }
}
if (config.ShowSkill1) {
    ImVec2 circleCenter1((float)CDdrawXY1[2][0], (float)CDdrawXY1[2][1] + 60.0f * skillOffsetScale);
    float radius1 = 10.0f;
    bool showTimes1 = (config.SkillTimes && Space1Times > 0 && Space1Times < 6);

    if (config.SkillStyle == 1) {
        drawIconSlot(circleCenter1, Space1, id * 100 + 10, showTimes1 ? Space1Times : 0, skills_txt_dx2 * 0.9f);
    } else if (Space1 <= 0)
    {
        if (showTimes1) {
            string timesText = "x" + std::to_string(Space1Times);
            ImVec2 timesSize = ImGui::CalcTextSize(timesText.c_str());
            ImVec2 timesPos(circleCenter1.x - timesSize.x * 0.5f, circleCenter1.y - timesSize.y * 0.5f);
            Draw->AddText(NULL, skills_txt_dx2 * 0.8f, timesPos, Paint_white, timesText.c_str());
        } else {
            Draw->AddCircleFilled(circleCenter1, radius1, ImGui::ColorConvertFloat4ToU32(config.color6), 20);
        }
    }
    else
    {
        string text1 = std::to_string(Space1);
        ImVec2 textSize1 = ImGui::CalcTextSize(text1.c_str());

        if (showTimes1) {
            ImVec2 cdPos(circleCenter1.x - textSize1.x * 0.5f, circleCenter1.y - textSize1.y - 2.0f);
            Draw->AddText(NULL, skills_txt_dx2 * 0.9f, cdPos, Paint_white, text1.c_str());

            string timesText = "x" + std::to_string(Space1Times);
            ImVec2 timesSize = ImGui::CalcTextSize(timesText.c_str());
            ImVec2 timesPos(circleCenter1.x - timesSize.x * 0.5f, circleCenter1.y + 2.0f);
            Draw->AddText(NULL, skills_txt_dx2 * 0.7f, timesPos, Paint_white, timesText.c_str());
        } else {
            ImVec2 textPos1(circleCenter1.x - textSize1.x * 0.5f, circleCenter1.y - textSize1.y * 0.5f);
            Draw->AddText(NULL, skills_txt_dx2, textPos1, Paint_white, text1.c_str());
        }
    }
}
}

if (Skill > 0) {
ImTextureID tubiaoid;
if(TB4!=0){
if(TB4==801162){
            tubiaoid=(ImTextureID)SkillsPortraitVK[TB4-800000].DS;
}else{
            tubiaoid=(ImTextureID)SkillsPortraitVK[TB4].DS;
}
}else{
        tubiaoid=(ImTextureID)SkillsPortraitVK[0].DS;
}

    ImTextureID tubiaoid2=(ImTextureID)SkillsPortraitVK[0].DS;

    Draw->AddImage(tubiaoid != NULL ? tubiaoid : tubiaoid2,
                  {(float)CDdrawXY1[0][0] - TXdx, CDdrawXY1[1][1] - TXdx},
                  {(float)CDdrawXY1[0][0] + TXdx, CDdrawXY1[1][1] + TXdx});

ImVec2 circleCenter = {(CDdrawXY1[0][0]), (CDdrawXY1[1][1])};
float circleRadius = TXdx;
ImU32 black = IM_COL32(0, 0, 0, 100);
Draw->AddCircleFilled(circleCenter, circleRadius, black);

    string test = std::to_string(Skill);

    ImVec2 textSize = ImGui::CalcTextSize(test.c_str());

    ImVec2 textPos(
        circleCenter.x - textSize.x * 0.5f,
        circleCenter.y - textSize.y * 0.5f
    );

    Draw->AddText(NULL, skills_txt_dx, textPos, Paint_white, test.c_str());
} else {
ImTextureID tubiaoid;
if(TB4!=0){
if(TB4==801162){
            tubiaoid=(ImTextureID)SkillsPortraitVK[TB4-800000].DS;
}else{
            tubiaoid=(ImTextureID)SkillsPortraitVK[TB4-0].DS;
}
}else{
        tubiaoid=(ImTextureID)SkillsPortraitVK[0].DS;
}
    ImTextureID tubiaoid2=(ImTextureID)SkillsPortraitVK[0].DS;

    Draw->AddImage(tubiaoid != NULL ? tubiaoid : tubiaoid2,
                  {(float)CDdrawXY1[0][0] - TXdx, CDdrawXY1[1][1] - TXdx},
                  {(float)CDdrawXY1[0][0] + TXdx, CDdrawXY1[1][1] + TXdx});
}

}

void Drawskill(ImDrawList* Draw, int id, int Space4, int Space3, int Space2, int Space1, int Skill, int TB4, int visual, float TXdx)
{

    if (config.Physicalskills)
    {
        if (visual == 257)
            return;
    }
    else
    {

        if (id == 125 || id == 153 || id == 176 || id == 179 || id == 182 || id == 191 || id == 225 || id == 507 || id == 509)
        {
            ImVec2 center4((float)Hero_coord.X + TXdx * 2, (float)Hero_coord.Y + TXdx * 1.2);
            float radius4 = 15.0f;

            if (Space4 <= 0)
            {

                Draw->AddCircleFilled(center4, radius4, ImGui::ColorConvertFloat4ToU32(config.color6));
            }
            else
            {

                string text4 = std::to_string(Space4);

                ImVec2 textSize4 = ImGui::CalcTextSize(text4.c_str());

                ImVec2 textPos4(
                    center4.x - textSize4.x * 0.5f,
                    center4.y - textSize4.y * 0.5f
                );

                Draw->AddText(NULL, skills_txt_dx1, textPos4, IM_COL32(255, 255, 255, 255), text4.c_str());
            }
        }
        else
        {
            ImVec2 center((float)Hero_coord.X + TXdx * 2, (float)Hero_coord.Y + TXdx * 1.2);
            float radius = 15.0f;

            if (Space3 <= 0)
            {

                Draw->AddCircleFilled(center, radius, ImGui::ColorConvertFloat4ToU32(config.color6));
            }
            else
            {

                string text = std::to_string(Space3);

                ImVec2 textSize = ImGui::CalcTextSize(text.c_str());

                ImVec2 textPos(
                    center.x - textSize.x * 0.5f,
                    center.y - textSize.y * 0.5f
                );

                Draw->AddText(NULL, skills_txt_dx1, textPos, IM_COL32(255, 255, 255, 255), text.c_str());
            }
        }

        ImVec2 center2((float)Hero_coord.X + TXdx * 0, (float)Hero_coord.Y + TXdx * 1.2);
        float radius2 = 15.0f;

        if (Space2 <= 0)
        {

            Draw->AddCircleFilled(center2, radius2, ImGui::ColorConvertFloat4ToU32(config.color6));
        }
        else
        {

            string text2 = std::to_string(Space2);

            ImVec2 textSize2 = ImGui::CalcTextSize(text2.c_str());

            ImVec2 textPos2(
                center2.x - textSize2.x * 0.5f,
                center2.y - textSize2.y * 0.5f
            );

            Draw->AddText(NULL, skills_txt_dx1, textPos2, IM_COL32(255, 255, 255, 255), text2.c_str());
        }

        ImVec2 center1((float)Hero_coord.X - TXdx * 2, (float)Hero_coord.Y + TXdx * 1.2);
        float radius1 = 15.0f;

        if (Space1 <= 0)
        {

            Draw->AddCircleFilled(center1, radius1, ImGui::ColorConvertFloat4ToU32(config.color6));
        }
        else
        {

            string text1 = std::to_string(Space1);

            ImVec2 textSize1 = ImGui::CalcTextSize(text1.c_str());

            ImVec2 textPos1(
                center1.x - textSize1.x * 0.5f,
                center1.y - textSize1.y * 0.5f
            );

            Draw->AddText(NULL, skills_txt_dx1, textPos1, IM_COL32(255, 255, 255, 255), text1.c_str());
        }

        ImVec2 skillIconCenter((float)Hero_coord.X , (float)Hero_coord.Y - TXdx * 6.2);
        ImTextureID tubiaoid;
        if(TB4 != 0){
            if(TB4 == 801162){
                tubiaoid = (ImTextureID)SkillsPortraitVK[TB4-800000].DS;
            } else {
                tubiaoid = (ImTextureID)SkillsPortraitVK[TB4].DS;
            }
        } else {
            tubiaoid = (ImTextureID)SkillsPortraitVK[0].DS;
        }
        ImTextureID tubiaoid2 = (ImTextureID)SkillsPortraitVK[0].DS;

        ImVec2 iconPos(skillIconCenter.x - TXdx*0.75f, skillIconCenter.y + TXdx * 2.0f );
        ImVec2 iconSize(TXdx* 1.5f , TXdx* 1.5f);

        if (Skill > 0) {

            Draw->AddImage(tubiaoid != NULL ? tubiaoid : tubiaoid2,
                           iconPos,
                           {iconPos.x + iconSize.x, iconPos.y + iconSize.y},
                           {0, 0}, {1, 1},
                           IM_COL32(150, 150, 150, 200));

            string text = std::to_string(Skill);
            ImVec2 textSize = ImGui::CalcTextSize(text.c_str());

            ImVec2 textPos(
                iconPos.x + (iconSize.x - textSize.x) * 0.5f,
                iconPos.y + (iconSize.y - textSize.y) * 0.5f
            );
            Draw->AddText(NULL, skills_txt_dx1, textPos,
                         IM_COL32(255, 255, 255, 255), text.c_str());
        } else {

            Draw->AddImage(tubiaoid != NULL ? tubiaoid : tubiaoid2,
                           iconPos,
                           {iconPos.x + iconSize.x, iconPos.y + iconSize.y});

        }
    }

    if (config.Physicalskills && visual != 257)
    {
        if (id == 125 || id == 153 || id == 176 || id == 179 || id == 182 || id == 191 || id == 225 || id == 507 || id == 509)
        {
            ImVec2 center4((float)Hero_coord.X + TXdx * 2, (float)Hero_coord.Y + TXdx * 1.2);
            float radius4 = 15.0f;

            if (Space4 <= 0)
            {

                Draw->AddCircleFilled(center4, radius4, ImGui::ColorConvertFloat4ToU32(config.color6));
            }
            else
            {

                string text4 = std::to_string(Space4);

                ImVec2 textSize4 = ImGui::CalcTextSize(text4.c_str());

                ImVec2 textPos4(
                    center4.x - textSize4.x * 0.5f,
                    center4.y - textSize4.y * 0.5f
                );

                Draw->AddText(NULL, skills_txt_dx1, textPos4, IM_COL32(255, 255, 255, 255), text4.c_str());
            }
        }
        else
        {
            ImVec2 center((float)Hero_coord.X + TXdx * 2, (float)Hero_coord.Y + TXdx * 1.2);
            float radius = 15.0f;

            if (Space3 <= 0)
            {

                Draw->AddCircleFilled(center, radius, ImGui::ColorConvertFloat4ToU32(config.color6));
            }
            else
            {

                string text = std::to_string(Space3);

                ImVec2 textSize = ImGui::CalcTextSize(text.c_str());

                ImVec2 textPos(
                    center.x - textSize.x * 0.5f,
                    center.y - textSize.y * 0.5f
                );

                Draw->AddText(NULL, skills_txt_dx1, textPos, IM_COL32(255, 255, 255, 255), text.c_str());
            }
        }

        ImVec2 center2((float)Hero_coord.X + TXdx * 0, (float)Hero_coord.Y + TXdx * 1.2);
        float radius2 = 15.0f;

        if (Space2 <= 0)
        {

            Draw->AddCircleFilled(center2, radius2, ImGui::ColorConvertFloat4ToU32(config.color6));
        }
        else
        {

            string text2 = std::to_string(Space2);

            ImVec2 textSize2 = ImGui::CalcTextSize(text2.c_str());

            ImVec2 textPos2(
                center2.x - textSize2.x * 0.5f,
                center2.y - textSize2.y * 0.5f
            );

            Draw->AddText(NULL, skills_txt_dx1, textPos2, IM_COL32(255, 255, 255, 255), text2.c_str());
        }

        ImVec2 center1((float)Hero_coord.X - TXdx * 2, (float)Hero_coord.Y + TXdx * 1.2);
        float radius1 = 15.0f;

        if (Space1 <= 0)
        {

            Draw->AddCircleFilled(center1, radius1, ImGui::ColorConvertFloat4ToU32(config.color6));
        }
        else
        {

            string text1 = std::to_string(Space1);

            ImVec2 textSize1 = ImGui::CalcTextSize(text1.c_str());

            ImVec2 textPos1(
                center1.x - textSize1.x * 0.5f,
                center1.y - textSize1.y * 0.5f
            );

            Draw->AddText(NULL, skills_txt_dx1, textPos1, IM_COL32(255, 255, 255, 255), text1.c_str());
        }

        ImVec2 skillIconCenter((float)Hero_coord.X, (float)Hero_coord.Y - TXdx * 6.2);
        ImTextureID tubiaoid;
        if(TB4 != 0){
            if(TB4 == 801162){
                tubiaoid = (ImTextureID)SkillsPortraitVK[TB4-800000].DS;
            } else {
                tubiaoid = (ImTextureID)SkillsPortraitVK[TB4].DS;
            }
        } else {
            tubiaoid = (ImTextureID)SkillsPortraitVK[0].DS;
        }
        ImTextureID tubiaoid2 = (ImTextureID)SkillsPortraitVK[0].DS;

        ImVec2 iconPos(skillIconCenter.x - TXdx*0.75f, skillIconCenter.y + TXdx * 2.0f );
        ImVec2 iconSize(TXdx* 1.5f , TXdx* 1.5f);

        if (Skill > 0) {

            Draw->AddImage(tubiaoid != NULL ? tubiaoid : tubiaoid2,
                           iconPos,
                           {iconPos.x + iconSize.x, iconPos.y + iconSize.y},
                           {0, 0}, {1, 1},
                           IM_COL32(150, 150, 150, 200));

            string text = std::to_string(Skill);
            ImVec2 textSize = ImGui::CalcTextSize(text.c_str());

            ImVec2 textPos(
                iconPos.x + (iconSize.x - textSize.x) * 0.5f,
                iconPos.y + (iconSize.y - textSize.y) * 0.5f
            );

            Draw->AddText(NULL, skills_txt_dx1, textPos,
                         IM_COL32(255, 255, 255, 255), text.c_str());
        } else {

            Draw->AddImage(tubiaoid != NULL ? tubiaoid : tubiaoid2,
                           iconPos,
                           {iconPos.x + iconSize.x, iconPos.y + iconSize.y});
        }
    }
}

static void DrawSkillIconSlot(ImDrawList* Draw, const ImVec2& center, float radius, int cdValue, int skillId)
{
    ImTextureID icon = (ImTextureID)SkillsPortraitVK[skillId].DS;
    ImTextureID fallback = (ImTextureID)SkillsPortraitVK[0].DS;

    ImVec2 min(center.x - radius, center.y - radius);
    ImVec2 max(center.x + radius, center.y + radius);

    ImU32 tint = cdValue > 0 ? IM_COL32(150, 150, 150, 220) : IM_COL32(255, 255, 255, 255);
    Draw->AddImage(icon ? icon : fallback, min, max, ImVec2(0, 0), ImVec2(1, 1), tint);

    if (cdValue > 0)
    {
        std::string cdText = std::to_string(cdValue);
        ImVec2 textSize = ImGui::CalcTextSize(cdText.c_str());
        ImVec2 textPos(min.x + (max.x - min.x - textSize.x) * 0.5f,
                       min.y + (max.y - min.y - textSize.y) * 0.5f);
        Draw->AddText(NULL, skills_txt_dx1, textPos, IM_COL32(255, 255, 255, 255), cdText.c_str());
    }
}

void DrawskillIcon(ImDrawList* Draw,
                   int id,
                   int Space4,
                   int Space3,
                   int Space2,
                   int Space1,
                   int Skill,
                   int TB4,
                   int visual,
                   float TXdx,
                   ImTextureID texUlt,
                   ImTextureID texS2,
                   ImTextureID texS1)
{

    if (config.Physicalskills && visual == 257)
    {
        return;
    }

    int ultCd = Space3;
    if (id == 125 || id == 153 || id == 176 || id == 179 || id == 182 || id == 191 || id == 225 || id == 507 || id == 509)
    {
        ultCd = Space4;
    }

    float radius = 15.0f;
    ImVec2 centerUlt((float)Hero_coord.X + TXdx * 2, (float)Hero_coord.Y + TXdx * 1.2);
    ImVec2 centerS2 ((float)Hero_coord.X + TXdx * 0, (float)Hero_coord.Y + TXdx * 1.2);
    ImVec2 centerS1 ((float)Hero_coord.X - TXdx * 2, (float)Hero_coord.Y + TXdx * 1.2);

    auto drawSlotWithTexture = [&](const ImVec2& center, float radius, int cd, ImTextureID tex, int fallbackId)
    {
        ImTextureID useTex = tex;
        if (useTex == 0)
        {
            useTex = (ImTextureID)SkillsPortraitVK[fallbackId].DS;
        }
        ImTextureID bak = (ImTextureID)SkillsPortraitVK[0].DS;
        float r = radius * 1.275f;
        ImVec2 min(center.x - r, center.y - r);
        ImVec2 max(center.x + r, center.y + r);
        ImU32 tint = cd > 0 ? IM_COL32(150, 150, 150, 220) : IM_COL32(255, 255, 255, 255);
        Draw->AddImage(useTex ? useTex : bak, min, max, ImVec2(0, 0), ImVec2(1, 1), tint);
        if (cd > 0)
        {
            std::string cdText = std::to_string(cd);
            ImVec2 textSize = ImGui::CalcTextSize(cdText.c_str());
            ImVec2 textPos(min.x + (max.x - min.x - textSize.x) * 0.5f,
                           min.y + (max.y - min.y - textSize.y) * 0.5f);
            Draw->AddText(NULL, skills_txt_dx1, textPos, IM_COL32(255, 255, 255, 255), cdText.c_str());
        }
    };

    int skillId1 = id * 100 + 10;
    int skillId2 = id * 100 + 20;
    int skillId3 = id * 100 + 30;

    drawSlotWithTexture(centerUlt, radius, ultCd, texUlt, skillId3);
    drawSlotWithTexture(centerS2,  radius, Space2, texS2,  skillId2);
    drawSlotWithTexture(centerS1,  radius, Space1, texS1,  skillId1);

    ImVec2 skillIconCenter((float)Hero_coord.X , (float)Hero_coord.Y - TXdx * 6.2);
    ImTextureID tubiaoid;
    if(TB4 != 0){
        if(TB4 == 801162){
            tubiaoid = (ImTextureID)SkillsPortraitVK[TB4-800000].DS;
        } else {
            tubiaoid = (ImTextureID)SkillsPortraitVK[TB4].DS;
        }
    } else {
        tubiaoid = (ImTextureID)SkillsPortraitVK[0].DS;
    }
    ImTextureID tubiaoid2 = (ImTextureID)SkillsPortraitVK[0].DS;

    ImVec2 iconPos(skillIconCenter.x - TXdx*0.75f, skillIconCenter.y + TXdx * 2.0f );
    ImVec2 iconSize(TXdx* 1.5f , TXdx* 1.5f);

    if (Skill > 0) {
        Draw->AddImage(tubiaoid != NULL ? tubiaoid : tubiaoid2,
                       iconPos,
                       {iconPos.x + iconSize.x, iconPos.y + iconSize.y},
                       {0, 0}, {1, 1},
                       IM_COL32(150, 150, 150, 200));
        std::string text = std::to_string(Skill);
        ImVec2 textSize = ImGui::CalcTextSize(text.c_str());
        ImVec2 textPos(
            iconPos.x + (iconSize.x - textSize.x) * 0.5f,
            iconPos.y + (iconSize.y - textSize.y) * 0.5f
        );
        Draw->AddText(NULL, skills_txt_dx1, textPos,
                     IM_COL32(255, 255, 255, 255), text.c_str());
    } else {
        Draw->AddImage(tubiaoid != NULL ? tubiaoid : tubiaoid2,
                       iconPos,
                       {iconPos.x + iconSize.x, iconPos.y + iconSize.y});
    }
}

void DrawBingxian(ImDrawList* Draw,float x,float y)
{
const static int 兵线大小 = yxpy * 0.004611f;
Draw->AddCircleFilled(ImVec2(x , y ),兵线大小, ImGui::ColorConvertFloat4ToU32(config.color7),0);

}
void DrawBingxianentity(ImDrawList* Draw)
{
const static int 兵线大小 = yxpy * 0.004611f;
Draw->AddCircleFilled(ImVec2(Arm_coord.X , Arm_coord.Y ),兵线大小*1, ImGui::ColorConvertFloat4ToU32(config.color7),0);
}

void DrawWlid(ImDrawList* Draw,float hp,float MaxHp,int cd,int Maxcd,float x,float y,float TXdx){

    if (hp > 1 && config.Wildentity == 0) {
        string text = "【" + std::to_string((int)hp) + "】";
        ImVec2 textSize = ImGui::CalcTextSize(text.c_str());
        ImVec2 textPos((int)Wild_coord.X - textSize.x * 0.5f, (int)Wild_coord.Y - textSize.y * 0.5f);
        Draw->AddText(NULL, 33.0f * config.WildEntityBloodSize,
            textPos,
            ImGui::ColorConvertFloat4ToU32(config.color8), text.c_str());
    }

	bool bloodShown = false;

	if (cd == Maxcd) {
	    if(hp != MaxHp && config.CreepsMap && hp > 0)
	    {
            string text = std::to_string((int)hp);
	        ImVec2 textSize = ImGui::CalcTextSize(text.c_str());
	        Draw->AddText(NULL, TXdx * config.WildBloodTextSize, ImVec2(x-10 , y-20),
            ImGui::ColorConvertFloat4ToU32(config.WildBloodColor), text.c_str());
            bloodShown = true;
	    }
	}

	if (Maxcd == 60 || Maxcd == 70 || Maxcd == 90) {
	    if (cd == Maxcd && !bloodShown && hp > 0) {
	        Draw->AddCircleFilled(ImVec2(x, y), 4.0f,
	        ImGui::ColorConvertFloat4ToU32(config.color8));
	    }
	    else if (!bloodShown && cd > 0 && (cd != Maxcd || hp <= 0)) {
	        string text = std::to_string(cd);
	        ImVec2 textSize = ImGui::CalcTextSize(text.c_str());
	        Draw->AddText(NULL, TXdx * 1.2f * config.WildTimerTextSize, ImVec2(x-10 , y-20),
            ImGui::ColorConvertFloat4ToU32(config.color8), text.c_str());
	    }
	}
}

void DrawTrap(ImDrawList* Draw,int id)
{

    if(id==19610){Draw->AddText(NULL,30.0f, ImVec2((int)(Trap_coord.X), (int)(Trap_coord.Y)), ImGui::ColorConvertFloat4ToU32(config.color10), "【百里眼】");}
    if(id==50004){Draw->AddText(NULL,30.0f, ImVec2((int)(Trap_coord.X), (int)(Trap_coord.Y)), ImGui::ColorConvertFloat4ToU32(config.color10), "【黄忠雷】");}
    if(id==17702){Draw->AddText(NULL,30.0f, ImVec2((int)(Trap_coord.X), (int)(Trap_coord.Y)), ImGui::ColorConvertFloat4ToU32(config.color10), "【狼狗雷】");}
}

void CheckBirdDrawUnlock(int heroId, int camp, int heroSpace3) {

    extern int foeComp;

    if (heroId == 169 && camp == foeComp) {
        if (heroSpace3 == 0) {
            g_globalDrawDisabled = false;
            g_inBounds = true;

        }
        else

        {
          Wildobject.FxwNumber = heroSpace3 > 15 ? heroSpace3 : 0;
        }
    }
}

void DrawFxw(ImDrawList* Draw,float x,float y,int id,int camp,int number)
{
   if(id == 0)
   {
    return;
   }

   if(id != object.FxwId)
   {
    return;
   }

    static bool globalDrawDisabled = false;
    static bool inBounds = true;
    static bool birdDrawnThisFrame = false;
    static float lastFrameTime = 0.0f;
    static int lastFxwNumber = 0;

    globalDrawDisabled = g_globalDrawDisabled;
    inBounds = g_inBounds;

    if (globalDrawDisabled) {
        return;
    }

    float currentTime = ImGui::GetTime();

    if (currentTime - lastFrameTime > 0.006f) {
        birdDrawnThisFrame = false;
        lastFrameTime = currentTime;
        lastFxwNumber = 0;
    }

    if (number == 1) {
        return;
    }

    {

        InitMinimapBox();

        float birdRadius = 15.0f;

        if (inBounds) {

            if (x < (g_MinimapBox.x + birdRadius)) {
                inBounds = false;
            }

            if (x > (g_MinimapBox.x + g_MinimapBox.width - birdRadius)) {
                inBounds = false;
            }

            if (y < (g_MinimapBox.y + birdRadius)) {
                inBounds = false;
            }

            if (y > (g_MinimapBox.y + g_MinimapBox.height - birdRadius)) {
                inBounds = false;
            }
        }

        if (!inBounds) {
            globalDrawDisabled = true;

            g_globalDrawDisabled = globalDrawDisabled;
            g_inBounds = inBounds;
            return;
        }
    }

    if (number > 1) {

        if (lastFxwNumber > 1) {
            return;
        }

        lastFxwNumber = number;
    }

    if (birdDrawnThisFrame) {
        return;
    }

    birdDrawnThisFrame = true;

    if(number > 1)
    {
        const char* text = "后羿大鸟来了";

        const float centerX = abs_ScreenX * 0.5f;
        const float centerY = abs_ScreenY * 0.1f;

        auto textSize = ImGui::CalcTextSize(text, 0, 35);

        Draw->AddText(NULL, 60.0f,
            ImVec2(centerX - (textSize.x * 0.78f), centerY - (textSize.y * 0.5f)),
            ImGui::ColorConvertFloat4ToU32(config.color10), text);
    }

    float size = 30.0f;
    ImU32 birdColor = IM_COL32(255, 0, 0, 255);
    ImU32 eyeColor = IM_COL32(0, 0, 0, 255);

    Draw->AddEllipseFilled(ImVec2(x, y), ImVec2(size * 0.4f, size * 0.2f), birdColor, 0.0f, 16);

    Draw->AddCircleFilled(ImVec2(x - size * 0.3f, y + size * 0.15f), size * 0.15f, birdColor, 12);

    ImVec2 beak[3] = {
        ImVec2(x - size * 0.4f, y + size * 0.2f),
        ImVec2(x - size * 0.55f, y + size * 0.25f),
        ImVec2(x - size * 0.4f, y + size * 0.3f)
    };
    Draw->AddConvexPolyFilled(beak, 3, birdColor);

    ImVec2 upperWing[6] = {
        ImVec2(x - size * 0.1f, y - size * 0.1f),
        ImVec2(x - size * 0.7f, y - size * 0.8f),
        ImVec2(x - size * 0.4f, y - size * 0.9f),
        ImVec2(x - size * 0.2f, y - size * 0.6f),
        ImVec2(x + size * 0.1f, y - size * 0.4f),
        ImVec2(x + size * 0.2f, y - size * 0.1f)
    };
    Draw->AddConvexPolyFilled(upperWing, 6, birdColor);

    ImVec2 lowerWing[5] = {
        ImVec2(x - size * 0.1f, y + size * 0.1f),
        ImVec2(x - size * 0.5f, y + size * 0.6f),
        ImVec2(x - size * 0.3f, y + size * 0.8f),
        ImVec2(x + size * 0.1f, y + size * 0.4f),
        ImVec2(x + size * 0.2f, y + size * 0.1f)
    };
    Draw->AddConvexPolyFilled(lowerWing, 5, birdColor);

    ImVec2 tail[4] = {
        ImVec2(x + size * 0.3f, y - size * 0.05f),
        ImVec2(x + size * 0.8f, y - size * 0.2f),
        ImVec2(x + size * 0.9f, y + size * 0.1f),
        ImVec2(x + size * 0.3f, y + size * 0.05f)
    };
    Draw->AddConvexPolyFilled(tail, 4, birdColor);

    Draw->AddCircleFilled(ImVec2(x - size * 0.25f, y + size * 0.1f), size * 0.05f, eyeColor, 8);

    if (id >= 0) {
        char idText[16];
        snprintf(idText, sizeof(idText), "%d", id);

        float idPosX = x;
        float idPosY = y + size * 0.6f;

        float fontSize = 60.0f;
        auto textSize = ImGui::CalcTextSize(idText, 0, fontSize);

        Draw->AddText(NULL, fontSize,
            ImVec2(idPosX - (textSize.x * 0.5f), idPosY),
            IM_COL32(255, 255, 255, 255),
            idText);
    }
}

void DrawTouchPos(float x,float y){
ImGui::GetForegroundDrawList()->AddCircleFilled(ImVec2(x, y), 50.0f,Paint_lightblue, 32);
}

void DrawTouchAimPos(float x,float y,float Size){

ImGui::GetForegroundDrawList()->AddCircle(ImVec2(x, y), Size, Paint_lightblue, 64, 3);
}

void DrawCancelAimPos(float x, float y, float Size) {
    ImGui::GetForegroundDrawList()->AddCircle(ImVec2(x, y), Size, Paint_red, 64, 3);
}

void DrawRadialAimPos(float x, float y, float Size, const std::vector<std::pair<int, ImTextureID>>& targets, int selectedIndex) {
    auto drawList = ImGui::GetForegroundDrawList();

    ImU32 borderColor = IM_COL32(100, 150, 255, 180);
    drawList->AddCircle(ImVec2(x, y), Size, borderColor, 64, 2.0f);

    const int maxTargets = 5;
    const float radius = Size * 0.7f;

    int selectedTargetIndex = -1;
    if (selectedIndex >= 0) {
        for (size_t i = 0; i < targets.size() && i < maxTargets; ++i) {
            if (targets[i].first == selectedIndex) {
                selectedTargetIndex = i;
                break;
            }
        }
    }

    for (size_t i = 0; i < targets.size() && i < maxTargets; ++i) {

        float angle = (i * 2.0f * M_PI / maxTargets) - M_PI/2.0f;
        float avatarX = x + cos(angle) * radius;
        float avatarY = y + sin(angle) * radius;

        ImTextureID avatar = targets[i].second;
        if (avatar) {
            float avatarSize = Size * 0.35f;

            bool isSelected = (i == selectedTargetIndex);

            if (isSelected) {

                ImU32 selectedBgColor = IM_COL32(255, 215, 0, 200);
                drawList->AddCircleFilled(ImVec2(avatarX, avatarY), avatarSize * 0.8f, selectedBgColor, 32);

                ImU32 selectedBorderColor = IM_COL32(255, 255, 255, 255);
                drawList->AddCircle(ImVec2(avatarX, avatarY), avatarSize * 0.7f, selectedBorderColor, 32, 3.0f);

                drawList->AddImage(avatar,
                                  ImVec2(avatarX - avatarSize/2, avatarY - avatarSize/2),
                                  ImVec2(avatarX + avatarSize/2, avatarY + avatarSize/2),
                                  ImVec2(0, 0), ImVec2(1, 1),
                                  IM_COL32(255, 255, 255, 255));
            } else {

                ImU32 normalBgColor = IM_COL32(80, 80, 80, 100);
                drawList->AddCircleFilled(ImVec2(avatarX, avatarY), avatarSize * 0.6f, normalBgColor, 32);

                drawList->AddImage(avatar,
                                  ImVec2(avatarX - avatarSize/2, avatarY - avatarSize/2),
                                  ImVec2(avatarX + avatarSize/2, avatarY + avatarSize/2),
                                  ImVec2(0, 0), ImVec2(1, 1),
                                  IM_COL32(255, 255, 255, 120));
            }
        }
    }

    if (selectedIndex >= 0) {
        ImU32 centerIndicatorColor = IM_COL32(255, 215, 0, 255);
        drawList->AddCircleFilled(ImVec2(x, y), Size * 0.1f, centerIndicatorColor, 16);
    }
}

void AIM()
{
    if(config.distance[mindex] <= Aim.distance)
    {

    }
    else
    {
    upLoadPos.zero();
    }
}

void InitMinimapBox() {

    extern int abs_ScreenX, abs_ScreenY;
    extern int yxpx, yxpy;

    if (yxpx == 0 || yxpy == 0) {
        int minDim = abs_ScreenX < abs_ScreenY ? abs_ScreenX : abs_ScreenY;
        int maxDim = abs_ScreenX < abs_ScreenY ? abs_ScreenY : abs_ScreenX;

        if(abs_ScreenX < abs_ScreenY) {
            yxpx = minDim;
            yxpy = maxDim;
        } else {
            yxpy = minDim;
            yxpx = maxDim;
        }
    }

    float screenMinDimension = static_cast<float>(yxpx < yxpy ? yxpx : yxpy);
    float screenMaxDimension = static_cast<float>(yxpx > yxpy ? yxpx : yxpy);

    float baseBoxSize;

    float aspectRatio = screenMaxDimension / screenMinDimension;
    bool isTablet = (screenMinDimension >= 1600) || (aspectRatio < 1.8f && screenMinDimension >= 1200);

    if (isTablet) {

        baseBoxSize = screenMinDimension * 0.28f;
    } else {

        baseBoxSize = screenMinDimension * 0.35f;
    }

    float resolutionScale = 1.0f;
    if (screenMinDimension <= 720) {

        resolutionScale = 1.2f;
    } else if (screenMinDimension <= 1080) {

        resolutionScale = 1.0f;
    } else if (screenMinDimension <= 1440) {

        resolutionScale = 0.9f;
    } else {

        resolutionScale = 0.8f;
    }

    baseBoxSize *= resolutionScale;

    const float baseResolution = 2780.0f;
    const float baseOffset = 0.0548f;
    float resolutionOffset = baseOffset * (static_cast<float>(yxpx) / baseResolution);

    float userScale = (1.0f + config.mapinterval * 0.01f + resolutionOffset);

    float boxWidth = baseBoxSize * userScale;
    float boxHeight = baseBoxSize * userScale;

    float minSize = screenMinDimension * 0.15f;
    float maxSize = screenMinDimension * 0.6f;

    boxWidth = std::max(minSize, std::min(maxSize, boxWidth));
    boxHeight = std::max(minSize, std::min(maxSize, boxHeight));

    g_MinimapBox.x = 0.0f + (config.Txabout * 100);
    g_MinimapBox.y = 0.0f + (config.Txupdown * 100);

    g_MinimapBox.width = boxWidth;
    g_MinimapBox.height = boxHeight;

    g_MinimapBox.x += (config.MinimapBoxLeft * 10);
    g_MinimapBox.y += (config.MinimapBoxTop * 10);
    g_MinimapBox.width += (config.MinimapBoxRight * 10) - (config.MinimapBoxLeft * 10);

    const float baseBoxOffset = 5.3f;
    float resolutionBoxOffset = baseBoxOffset * (static_cast<float>(yxpx) / 2780.0f);

    g_MinimapBox.height += (config.MinimapBoxBottom * 10 + resolutionBoxOffset) - (config.MinimapBoxTop * 10);

    g_MinimapBox.updateCenter();

}

void DrawMinimapBox(ImDrawList* Draw) {
    if (!Draw) return;

    extern bool 悬浮窗;
    if (!悬浮窗) return;

    InitMinimapBox();

    float borderAlpha = 1.0f;

    Draw->AddRect(
        ImVec2(g_MinimapBox.x, g_MinimapBox.y),
        ImVec2(g_MinimapBox.x + g_MinimapBox.width, g_MinimapBox.y + g_MinimapBox.height),
        IM_COL32(255, 255, 255, (int)(borderAlpha * 180)),
        5.0f,
        0,
        MINIMAP_BOX_BORDER
    );

}

bool IsInMinimapBounds(float x, float y, float objectRadius) {

    InitMinimapBox();

    float minX = g_MinimapBox.x + objectRadius;
    float maxX = g_MinimapBox.x + g_MinimapBox.width - objectRadius;
    float minY = g_MinimapBox.y + objectRadius;
    float maxY = g_MinimapBox.y + g_MinimapBox.height - objectRadius;

    bool leftOK = !config.MinimapClampLeft || (x >= minX);
    bool topOK = !config.MinimapClampTop || (y >= minY);
    bool rightOK = !config.MinimapClampRight || (x <= maxX);
    bool bottomOK = !config.MinimapClampBottom || (y <= maxY);

    return leftOK && topOK && rightOK && bottomOK;
}

ImVec2 ClampToMinimapBounds(float x, float y, float objectRadius) {

    InitMinimapBox();

    float minX = g_MinimapBox.x + objectRadius;
    float maxX = g_MinimapBox.x + g_MinimapBox.width - objectRadius;
    float minY = g_MinimapBox.y + objectRadius;
    float maxY = g_MinimapBox.y + g_MinimapBox.height - objectRadius;

    float clampedX = x;
    float clampedY = y;

    if (config.MinimapClampLeft && x < minX) {
        clampedX = minX;
    }

    if (config.MinimapClampTop && y < minY) {
        clampedY = minY;
    }

    if (config.MinimapClampRight && x > maxX) {
        clampedX = maxX;
    }

    if (config.MinimapClampBottom && y > maxY) {
        clampedY = maxY;
    }

    return ImVec2(clampedX, clampedY);
}

struct MinimapCoordTransform {
    static ImVec2 TransformToBox(float originalX, float originalY, float elementRadius = 0.0f) {
        if (!config.MinimapBox) {
            return ImVec2(originalX, originalY);
        }

        InitMinimapBox();

        extern int yxpx, yxpy;
        extern double Wwra;
        const float mapAbouto = yxpx * 0.05625f;
        const float mapUp = yxpy * 0.012685f;

        float originalCenterX = Wwra + mapAbouto + (config.Txabout * 100);
        float originalCenterY = Wwra + mapUp + (config.Txupdown * 100);
        float originalRadius = Wwra;

        float relativeX = (originalX - originalCenterX) / originalRadius;
        float relativeY = (originalY - originalCenterY) / originalRadius;

        float boxCenterX = g_MinimapBox.x + g_MinimapBox.width * 0.5f;
        float boxCenterY = g_MinimapBox.y + g_MinimapBox.height * 0.5f;
        float boxHalfWidth = g_MinimapBox.width * 0.5f - elementRadius;
        float boxHalfHeight = g_MinimapBox.height * 0.5f - elementRadius;

        float newX = boxCenterX + relativeX * boxHalfWidth;
        float newY = boxCenterY + relativeY * boxHalfHeight;

        if (config.MinimapClampLeft && newX < g_MinimapBox.x + elementRadius) {
            newX = g_MinimapBox.x + elementRadius;
        }

        if (config.MinimapClampTop && newY < g_MinimapBox.y + elementRadius) {
            newY = g_MinimapBox.y + elementRadius;
        }

        if (config.MinimapClampRight && newX > g_MinimapBox.x + g_MinimapBox.width - elementRadius) {
            newX = g_MinimapBox.x + g_MinimapBox.width - elementRadius;
        }

        if (config.MinimapClampBottom && newY > g_MinimapBox.y + g_MinimapBox.height - elementRadius) {
            newY = g_MinimapBox.y + g_MinimapBox.height - elementRadius;
        }

        return ImVec2(newX, newY);
    }
};

void DrawavatarClamped(ImDrawList* Draw, ImTextureID handId, float x, float y, int id, float TXdx) {
    if (!Draw) return;

    float objectRadius = TXdx * 0.98f * config.Txsize;

    ImVec2 transformedPos = MinimapCoordTransform::TransformToBox(x, y, objectRadius);

    Draw->AddImage(
        handId != NULL ? handId : 0,
        {transformedPos.x - objectRadius, transformedPos.y - objectRadius},
        {transformedPos.x + objectRadius, transformedPos.y + objectRadius}
    );
}

void DrawArcBloodClamped(ImDrawList* Draw, float x, float y, float hp, float Maxhp, int visual, float TXdx) {
    if (!Draw) return;

    float objectRadius = TXdx * 0.98f * config.Txsize;

    ImVec2 transformedPos = MinimapCoordTransform::TransformToBox(x, y, objectRadius);

    DrawArcBlood(Draw, transformedPos.x, transformedPos.y, hp, Maxhp, visual, TXdx);
}

void DrawWlidClamped(ImDrawList* Draw, float hp, float MaxHp, int cd, int Maxcd, float x, float y, float TXdx) {
    if (!Draw) return;

    float objectRadius = 5.0f;

    ImVec2 transformedPos = MinimapCoordTransform::TransformToBox(x, y, objectRadius);

    if (hp > 1 && config.Wildentity == 0) {
        string text = "【" + std::to_string((int)hp) + "】";
        ImVec2 textSize = ImGui::CalcTextSize(text.c_str());
        ImVec2 textPos((int)Wild_coord.X - textSize.x * 0.5f, (int)Wild_coord.Y - textSize.y * 0.5f);
        Draw->AddText(NULL, 33.0f * config.WildEntityBloodSize,
            textPos,
            ImGui::ColorConvertFloat4ToU32(config.color13), text.c_str());
    }

    bool bloodShown = false;

    if (cd == Maxcd) {
        if(hp != MaxHp && config.CreepsMap && hp > 0) {
            string text = std::to_string((int)hp) ;
            ImVec2 textSize = ImGui::CalcTextSize(text.c_str(), NULL, false, TXdx * config.WildBloodTextSize);

            ImVec2 textPos = ImVec2(
                transformedPos.x - textSize.x * 0.5f,
                transformedPos.y - textSize.y * 0.2f
            );
            Draw->AddText(NULL, TXdx * config.WildBloodTextSize, textPos,
                ImGui::ColorConvertFloat4ToU32(config.WildBloodColor), text.c_str());
            bloodShown = true;
        }
    }

    if (Maxcd > 0) { // S45: 记录计时支持任意刷新时长(60/70/90/120/180/240等)
        if (cd == Maxcd && !bloodShown && hp > 0) {
            if (config.WildMinimapDot == 0) {
                Draw->AddCircleFilled(transformedPos, objectRadius,
                    ImGui::ColorConvertFloat4ToU32(config.color8));
            }
        }
        else if (!bloodShown && cd > 0 && (cd != Maxcd || hp <= 0)) {
            string text = std::to_string(cd);
            ImVec2 textSize = ImGui::CalcTextSize(text.c_str(), NULL, false, TXdx * 1.2f * config.WildTimerTextSize);
            ImVec2 textPos = ImVec2(
                transformedPos.x - textSize.x * 0.5f,
                transformedPos.y - textSize.y * 0.5f
            );
            Draw->AddText(NULL, TXdx * 1.2f * config.WildTimerTextSize, textPos,
                ImGui::ColorConvertFloat4ToU32(config.color8), text.c_str());
        }
    }
}

void DrawBingxianClamped(ImDrawList* Draw, float x, float y) {
    if (!Draw) return;

    const static float objectRadius = yxpy * 0.004611f;

    ImVec2 transformedPos = MinimapCoordTransform::TransformToBox(x, y, objectRadius);

        Draw->AddCircleFilled(transformedPos, objectRadius,
            ImGui::ColorConvertFloat4ToU32(config.color7));

}

void DrawBackClamped(ImDrawList* Draw, ImTextureID user_texture_id, ImVec2 position, float radius, float TXdx) {
    if (!Draw) return;

    float transformRadius = TXdx * 0.98f * config.Txsize;

    ImVec2 transformedPos = MinimapCoordTransform::TransformToBox(position.x, position.y, transformRadius);

    const ImVec2 p_min(transformedPos.x - radius, transformedPos.y - radius);
    const ImVec2 p_max(transformedPos.x + radius, transformedPos.y + radius);

    ImVec2 vertices[4];
    vertices[0].x = p_min.x;
    vertices[0].y = p_min.y;
    vertices[1].x = p_max.x;
    vertices[1].y = p_min.y;
    vertices[2].x = p_max.x;
    vertices[2].y = p_max.y;
    vertices[3].x = p_min.x;
    vertices[3].y = p_max.y;
    RotateRectangle(vertices, 4, Imagerotationangle, true);
    Draw->AddImageQuad(user_texture_id, vertices[0], vertices[1], vertices[2], vertices[3]);
}