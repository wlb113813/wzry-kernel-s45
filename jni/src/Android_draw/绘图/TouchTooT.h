float py = abs_ScreenY/2;
float px = abs_ScreenX/2;

static float prevPosX[10] = {0};
static float prevPosY[10] = {0};
static float BprevPosX[41] = {0};
static float BprevPosY[41] = {0};
static float YprevPosX[25] = {0};
static float YprevPosY[25] = {0};
static float MyprevPosX[25] = {0};
static float MyprevPosY[25] = {0};
static bool touchbuffer = false;
extern float minAngle;
struct Coord CalMatrixMem(struct Coord coor, const float Matrix[]) {

    struct Coord points = {0};

    float XM = coor.X / 1000.0f;
    float ZM = coor.Y / 1000.0f;

    if (Matrix[11] && Matrix[15] && Matrix[0] && Matrix[12] && Matrix[9] && Matrix[13] && Matrix[1] && Matrix[5] && Matrix[9] && Matrix[13]) {

        float radio = (float)fabs(ZM * Matrix[11] + Matrix[15]);

        points.X = 0.0f, points.Y = 0.0f, points.W = 0.0f, points.H = 0.0f;

        if (radio > 0) {

            points.X = yxpx / 2 + (XM * Matrix[0] + Matrix[12]) / radio * yxpx / 2;
            points.Y = yxpy / 2 - (ZM * Matrix[9] + Matrix[13]) / radio * yxpy / 2;
            points.W = yxpy / 2 - (XM * Matrix[1] + 4.0f * Matrix[5] + ZM * Matrix[9] + Matrix[13]) / radio * yxpy / 2;
            points.H = ((points.Y - points.W) / 2.0f);
        }

        return points;
    }
}

struct Coord SelfCalMatrixMem(struct Coord coor, const float Matrix[]) {

    struct Coord points = {0};

    float XM = coor.SelfX / 1000.0f;
    float ZM = coor.SelfY / 1000.0f;

    if (Matrix[11] && Matrix[15] && Matrix[0] && Matrix[12] && Matrix[9] && Matrix[13] && Matrix[1] && Matrix[5] && Matrix[9] && Matrix[13]) {

        float radio = (float)fabs(ZM * Matrix[11] + Matrix[15]);

        points.X = 0.0f, points.Y = 0.0f, points.W = 0.0f, points.H = 0.0f;

        if (radio > 0) {

            points.X = yxpx / 2 + (XM * Matrix[0] + Matrix[12]) / radio * yxpx / 2;
            points.Y = yxpy / 2 - (ZM * Matrix[9] + Matrix[13]) / radio * yxpy / 2;
            points.W = yxpy / 2 - (XM * Matrix[1] + 4.0f * Matrix[5] + ZM * Matrix[9] + Matrix[13]) / radio * yxpy / 2;
            points.H = ((points.Y - points.W) / 2.0f);
        }

        return points;
    }
}

struct Coord smoothPosition(int i, float currentPosX, float currentPosY, float* prevPosX, float* prevPosY) {

    float targetPosX,targetPosY;

	targetPosX = currentPosX;
	targetPosY = currentPosY;

	if (prevPosX[i] != 0.0f && prevPosY[i] != 0.0f && currentPosX - prevPosX[i] < 750.0f && currentPosY - prevPosY[i] < 750.0f) {
		targetPosX = prevPosX[i] + (currentPosX - prevPosX[i]) * 0.14f;
		targetPosY = prevPosY[i] + (currentPosY - prevPosY[i]) * 0.14f;
	}

	prevPosX[i] = targetPosX;
	prevPosY[i] = targetPosY;

	return {targetPosX,targetPosY};
}

void RotateRectangle(ImVec2* vertices, int numVertices, float angle, bool clockwise) {
    static float cosAngle; cosAngle = std::cos(angle);
    static float sinAngle; sinAngle = std::sin(angle);
    static float centerX, centerY; centerX = 0.0f, centerY = 0.0f;
    for (int i = 0; i < numVertices; ++i) {
        centerX += vertices[i].x;
        centerY += vertices[i].y;
    }
    centerX /= numVertices;
    centerY /= numVertices;
    for (int i = 0; i < numVertices; ++i) {
        vertices[i].x -= centerX;
        vertices[i].y -= centerY;
    }
    if (clockwise) {
        sinAngle = -sinAngle;
    } else {
        cosAngle = -cosAngle;
    }
    for (int i = 0; i < numVertices; ++i) {
        float x = vertices[i].x;
        float y = vertices[i].y;
        vertices[i].x = x * cosAngle - y * sinAngle;
        vertices[i].y = x * sinAngle + y * cosAngle;
    }
    for (int i = 0; i < numVertices; ++i) {
        vertices[i].x += centerX;
        vertices[i].y += centerY;
    }
}
void 绘制字体描边(float size,int x, int y, ImVec4 color, const char* str)
{
    ImGui::GetBackgroundDrawList()->AddText(NULL, size,ImVec2(x + 1, y), ImGui::ColorConvertFloat4ToU32(ImVec4(0.8f, 0.8f, 0.8f, 1.8f)), str);
    ImGui::GetBackgroundDrawList()->AddText(NULL, size,ImVec2(x - 0.1, y), ImGui::ColorConvertFloat4ToU32(ImVec4(0.8f, 0.8f, 0.8f, 1.0f)), str);
    ImGui::GetBackgroundDrawList()->AddText(NULL, size,ImVec2(x, y + 1), ImGui::ColorConvertFloat4ToU32(ImVec4(0.8f, 0.8f, 0.8f, 1.0f)), str);
    ImGui::GetBackgroundDrawList()->AddText(NULL, size,ImVec2(x, y - 1), ImGui::ColorConvertFloat4ToU32(ImVec4(0.8f, 0.8f, 0.8f, 1.0f)), str);
    ImGui::GetBackgroundDrawList()->AddText(NULL, size,ImVec2(x, y), ImGui::ColorConvertFloat4ToU32(color), str);
}

const char* Drawcall(int TB4) {
    const char* 召唤师文字 = "";

    if (TB4 == 80102) {
        召唤师文字 = "【治疗】";
    } else if (TB4 == 80103) {
        召唤师文字 = "【晕眩】";
    } else if (TB4 == 80104 || TB4 == 80116 || TB4 == 53391 || TB4 == 53392 || TB4 == 53393) {
        召唤师文字 = "【惩戒】";
    } else if (TB4 == 80105) {
        召唤师文字 = "【干扰】";
    } else if (TB4 == 80107) {
        召唤师文字 = "【净化】";
    } else if (TB4 == 80108) {
        召唤师文字 = "【斩杀】";
    } else if (TB4 == 80109) {
        召唤师文字 = "【疾跑】";
    } else if (TB4 == 80110) {
        召唤师文字 = "【狂暴】";
    } else if (TB4 == 80115) {
        召唤师文字 = "【闪现】";
    } else if (TB4 == 80121) {
        召唤师文字 = "【弱化】";
    } else if (TB4 == 80117) {
        召唤师文字 = "【传送】";
    }

    if (TB4 == 0) {
        召唤师文字 = "【无召唤】";
    }

    return 召唤师文字;
}

    inline void WorldToScreen(Vector2A *bscreen, Vector2A obj)
    {

        obj.X = obj.X/1000.0f;
        obj.Y = obj.Y/1000.0f;

        float camear = (float)fabs(obj.Y * Matrixindex.matrix[11] + Matrixindex.matrix[15]);
        if (camear > 0) {
                bscreen->X = abs_ScreenX/2 + (Matrixindex.matrix[0] * obj.X + Matrixindex.matrix[12]) / camear * abs_ScreenX/2;

        bscreen->Y =abs_ScreenY/2 - (Matrixindex.matrix[9] * obj.Y  + Matrixindex.matrix[13]) / camear * abs_ScreenY/2 ;
        }
    }

inline void 范围圈(Vector2A obj, ImU32 color, float Range, float thickn)
{

        Vector2A l1, l2, l3, l4, l5, l6, l7, l8;
        Vector2A lw1, lw2, lw3, lw4, lw5, lw6, lw7, lw8;

        l1 = Vector2A(obj.X - Range+60.0f, obj.Y - Range+160.0f);

        l2 = Vector2A(obj.X, obj.Y - Range);
        l3 = Vector2A(obj.X + Range-560.0f, obj.Y - Range+160.0f);
        l4 = Vector2A(obj.X - Range, obj.Y+160.0f);
        l5 = Vector2A(obj.X + Range-80.0f, obj.Y);
        l6 = Vector2A(obj.X - Range, obj.Y + Range-20.0f);
        l7 = Vector2A(obj.X, obj.Y + Range-40.0f);
        l8 = Vector2A(obj.X + Range-80.0f, obj.Y + Range);

        WorldToScreen(&lw1, l1);WorldToScreen(&lw2, l2);
        WorldToScreen(&lw3, l3);WorldToScreen(&lw4, l4);
        WorldToScreen(&lw5, l5);WorldToScreen(&lw6, l6);
        WorldToScreen(&lw7, l7);WorldToScreen(&lw8, l8);

        ImGui::GetForegroundDrawList()->AddBezierCurve({lw4.X, lw4.Y}, {lw1.X, lw1.Y}, {lw2.X, lw2.Y}, {lw2.X, lw2.Y}, color, thickn);
        ImGui::GetForegroundDrawList()->AddBezierCurve({lw2.X, lw2.Y}, {lw3.X, lw3.Y}, {lw5.X, lw5.Y}, {lw5.X, lw5.Y}, color, thickn);
        ImGui::GetForegroundDrawList()->AddBezierCurve({lw5.X, lw5.Y}, {lw8.X, lw8.Y}, {lw7.X, lw7.Y}, {lw7.X, lw7.Y}, color, thickn);
        ImGui::GetForegroundDrawList()->AddBezierCurve({lw7.X, lw7.Y}, {lw6.X, lw6.Y}, {lw4.X, lw4.Y}, {lw4.X, lw4.Y}, color, thickn);

}

float distance(struct Coord coor) {

    float dx = coor.SelfX - coor.X;
    float dy = coor.SelfY - coor.Y;
    return sqrt(dx * dx + dy * dy);
}

float distanceHighPrecision(struct Coord coor) {
    float dx = coor.SelfX - coor.X;
    float dy = coor.SelfY - coor.Y;
    return std::hypot(dx, dy);
}

float distanceSquared(struct Coord coor) {
    float dx = coor.SelfX - coor.X;
    float dy = coor.SelfY - coor.Y;
    return dx * dx + dy * dy;
}

float Wildistance(struct Coord coor) {
    float X = 驱动->读取整数(驱动->读取指针(驱动->读取指针(驱动->读取指针(驱动->读取指针(object.selfarray +0x268) +0x10)+0x0)+0x60));
    float Y = 驱动->读取整数(驱动->读取指针(驱动->读取指针(驱动->读取指针(驱动->读取指针(object.selfarray +0x268) +0x10)+0x0)+0x60) + 0x8);

    float dx = X - coor.X;
    float dy = Y - coor.Y;
    return sqrt(dx * dx + dy * dy);
}

float WildistanceHighPrecision(struct Coord coor) {
  float X = 驱动->读取整数(驱动->读取指针(驱动->读取指针(驱动->读取指针(驱动->读取指针(object.selfarray +0x268) +0x10)+0x0)+0x60));
  float Y = 驱动->读取整数(驱动->读取指针(驱动->读取指针(驱动->读取指针(驱动->读取指针(object.selfarray +0x268) +0x10)+0x0)+0x60) + 0x8);

    float dx = X - coor.X;
    float dy = Y - coor.Y;
    return std::hypot(dx, dy);
}

inline float calculateDistance(float x1, float y1, float x2, float y2) {
    float dx = x2 - x1;
    float dy = y2 - y1;
    return sqrt(dx * dx + dy * dy);
}

inline float calculateDistanceHighPrecision(float x1, float y1, float x2, float y2) {
    float dx = x2 - x1;
    float dy = y2 - y1;
    return std::hypot(dx, dy);
}

inline float calculateDistanceSquared(float x1, float y1, float x2, float y2) {
    float dx = x2 - x1;
    float dy = y2 - y1;
    return dx * dx + dy * dy;
}

inline float calculateDistance(const Vector2& p1, const Vector2& p2) {
    float dx = p2.x - p1.x;
    float dy = p2.y - p1.y;
    return sqrt(dx * dx + dy * dy);
}

inline float calculateDistanceHighPrecision(const Vector2& p1, const Vector2& p2) {
    float dx = p2.x - p1.x;
    float dy = p2.y - p1.y;
    return std::hypot(dx, dy);
}

inline float calculateDistanceSquared(const Vector2& p1, const Vector2& p2) {
    float dx = p2.x - p1.x;
    float dy = p2.y - p1.y;
    return dx * dx + dy * dy;
}

inline bool isCloserThan(struct Coord coor, float threshold) {
    float dx = coor.SelfX - coor.X;
    float dy = coor.SelfY - coor.Y;
    float thresholdSquared = threshold * threshold;
    return (dx * dx + dy * dy) < thresholdSquared;
}

inline bool isCloserThan(const Vector2& p1, const Vector2& p2, float threshold) {
    float dx = p2.x - p1.x;
    float dy = p2.y - p1.y;
    float thresholdSquared = threshold * threshold;
    return (dx * dx + dy * dy) < thresholdSquared;
}

bool enemy(float distance)
{

if(distance < config.Punishment )
{
return true;
}
else
{
return false;
}

}

float calculateAngleDifference(float angle1, float angle2)
{
    if(angle1<0&&angle2<0)
    {
    return fabs(angle1 - angle2 );
    }
    if(angle1>0&&angle2>0)
    {
    return fabs(angle1 - angle2 );
    }
    if(angle1>0&&angle2<0)
    {
    if(fabs(angle1)+fabs(angle2)>180)
    {
    return (180-fabs(angle1)) + (180-fabs(angle2));
    }
    else
    if(fabs(angle1)+fabs(angle2)<180)
    {
    return fabs(angle1) + fabs(angle2);
    }

    }
    if(angle1<0&&angle2>0)
    {
    if(fabs(angle1)+fabs(angle2)>180)
    {
    return (180-fabs(angle1)) + (180-fabs(angle2));
    }
    else
    if(fabs(angle1)+fabs(angle2)<180)
    {
    return fabs(angle1) + fabs(angle2);
    }
    }

}

float calculateAngleBetweenVectors(Vector2 v1, Vector2 v2) {

    float dotProduct = v1.x * v2.x + v1.y * v2.y;

    float magnitude1 = sqrt(v1.x * v1.x + v1.y * v1.y);
    float magnitude2 = sqrt(v2.x * v2.x + v2.y * v2.y);

    if (magnitude1 < 0.0001f || magnitude2 < 0.0001f) {
        return 0.0f;
    }

    float cosValue = dotProduct / (magnitude1 * magnitude2);

    cosValue = std::max(-1.0f, std::min(1.0f, cosValue));

    float angle = acos(cosValue) * 180.0f / M_PI;
    std::vector<float> angles ;
    angles.push_back(angle);
    minAngle = *std::min_element(angles.begin(), angles.end());

    return minAngle;
}

void performTouch(int objX, int objY) {
    thread TOUCH([&]() {
    const int touchX = displayInfo.orientation == 1 ? objX : abs_ScreenX - objX;
    const int touchY = displayInfo.orientation == 1 ? abs_ScreenY - objY : objY;
    Touch::Down(touchY, touchX);
    usleep(5000);
    Touch::Up();
    usleep(250000);
    });
    TOUCH.detach();
}

#include <limits>

const double EPSILON = 1e-10;

double calculate_min_angle(
    double ux, double uy, double vx, double vy

) {

    double norm_u = std::hypot(ux, uy);
    double norm_v = std::hypot(vx, vy);

    if (norm_u < EPSILON || norm_v < EPSILON) {

    }

    ux /= norm_u; uy /= norm_u;
    vx /= norm_v; vy /= norm_v;

    double dot = ux * vx + uy * vy;
    double cross = ux * vy - uy * vx;

    dot = std::max(-1.0, std::min(1.0, dot));

    double radians = std::acos(dot);
    double degrees = radians * 180.0 / PI;

    if (std::abs(dot + 1.0) < EPSILON) {
        return 0.0;
    } else if (cross < 0) {
        degrees = 360.0 - degrees;
    }

    return (degrees > 180.0) ? (360.0 - degrees) : degrees;
}
