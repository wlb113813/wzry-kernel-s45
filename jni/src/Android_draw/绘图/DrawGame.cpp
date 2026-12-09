#include "DrawGame.h"

void DrawAimDebugInfo()
{
    if (!config.调试信息显示) {
        return;
    }

    auto displayInfo = android::ANativeWindowCreator::GetDisplayInfo();
    int screenWidth = displayInfo.width;
    int screenHeight = displayInfo.height;

    float startX = screenWidth - 300.0f;
    float startY = 50.0f;
    float lineHeight = 25.0f;
    float currentY = startY;

    ImVec4 debugColor = ImVec4(1.0f, 0.0f, 0.0f, 1.0f);

    ImDrawList* drawList = ImGui::GetForegroundDrawList();

    ImVec2 bgMin(startX - 10, startY - 10);
    ImVec2 bgMax(startX + 290, startY + 200);
    drawList->AddRectFilled(bgMin, bgMax, ImGui::ColorConvertFloat4ToU32(ImVec4(0.0f, 0.0f, 0.0f, 0.7f)));
    drawList->AddRect(bgMin, bgMax, ImGui::ColorConvertFloat4ToU32(debugColor), 3.0f);

    drawList->AddText(ImVec2(startX, currentY), ImGui::ColorConvertFloat4ToU32(debugColor), "自瞄调试信息");
    currentY += lineHeight + 5;

    if (mindex >= 0 && mindex < BYTE16) {

        std::string targetInfo = "目标ID: " + std::to_string(object.Id[mindex]);
        drawList->AddText(ImVec2(startX, currentY), ImGui::ColorConvertFloat4ToU32(debugColor), targetInfo.c_str());
        currentY += lineHeight;

        std::string targetPos = "目标位置: (" + std::to_string((int)Coord[mindex].X) + ", " + std::to_string((int)Coord[mindex].Y) + ")";
        drawList->AddText(ImVec2(startX, currentY), ImGui::ColorConvertFloat4ToU32(debugColor), targetPos.c_str());
        currentY += lineHeight;

        std::string predictionPos = "预判位置: (" + std::to_string((int)Predictions[mindex].x) + ", " + std::to_string((int)Predictions[mindex].y) + ")";
        drawList->AddText(ImVec2(startX, currentY), ImGui::ColorConvertFloat4ToU32(debugColor), predictionPos.c_str());
        currentY += lineHeight;

        Vector2 targetVelocity = getXyPos(object.Heroaddr[mindex], object.Id[mindex]);
        float angleRadians = atan2(targetVelocity.y, targetVelocity.x);
        float angleDegrees = angleRadians * 180.0f / M_PI;
        std::string directionInfo = "目标朝向: " + std::to_string((int)angleDegrees) + "°";
        drawList->AddText(ImVec2(startX, currentY), ImGui::ColorConvertFloat4ToU32(debugColor), directionInfo.c_str());
        currentY += lineHeight;

        std::string speedInfo = "目标速度: " + std::to_string((int)object.speed[mindex]);
        drawList->AddText(ImVec2(startX, currentY), ImGui::ColorConvertFloat4ToU32(debugColor), speedInfo.c_str());
        currentY += lineHeight;

        std::string aimStatus = "自瞄状态: " + std::string(isAimDown ? "按下" : "未按下");
        drawList->AddText(ImVec2(startX, currentY), ImGui::ColorConvertFloat4ToU32(debugColor), aimStatus.c_str());
        currentY += lineHeight;

        std::string aimAngle = "瞄准角度: (" + std::to_string((int)(Angle.x * 180.0f / M_PI)) + "°, " + std::to_string((int)(Angle.y * 180.0f / M_PI)) + "°)";
        drawList->AddText(ImVec2(startX, currentY), ImGui::ColorConvertFloat4ToU32(debugColor), aimAngle.c_str());
        currentY += lineHeight;

        float dist = q2djlHighPrecision(Vector2{coord.SelfX, coord.SelfY}, Vector2{Coord[mindex].X, Coord[mindex].Y});
        std::string distanceInfo = "目标距离: " + std::to_string((int)dist);
        drawList->AddText(ImVec2(startX, currentY), ImGui::ColorConvertFloat4ToU32(debugColor), distanceInfo.c_str());
        currentY += lineHeight;

        bool isFrequentlyChanging = config.防摆头 ? isTargetFrequentlyChangingDirection(mindex, targetVelocity) : false;
        std::string shakeInfo = "防摆头: " + std::string(isFrequentlyChanging ? "触发" : "正常");
        drawList->AddText(ImVec2(startX, currentY), ImGui::ColorConvertFloat4ToU32(debugColor), shakeInfo.c_str());
        currentY += lineHeight;

        if (config.防摆头 && config.渐变预判) {
            std::string gradientInfo = "渐变预判: (" + std::to_string((int)currentPredictionPos[mindex].x) + ", " + std::to_string((int)currentPredictionPos[mindex].y) + ")";
            drawList->AddText(ImVec2(startX, currentY), ImGui::ColorConvertFloat4ToU32(debugColor), gradientInfo.c_str());
            currentY += lineHeight;
        }

    } else {

        drawList->AddText(ImVec2(startX, currentY), ImGui::ColorConvertFloat4ToU32(debugColor), "无有效目标");
        currentY += lineHeight;

        std::string aimStatus = "自瞄状态: " + std::string(isAimDown ? "按下" : "未按下");
        drawList->AddText(ImVec2(startX, currentY), ImGui::ColorConvertFloat4ToU32(debugColor), aimStatus.c_str());
        currentY += lineHeight;
    }
}

void DrawAvatarSelectionCircle(ImDrawList *Draw) {

}

void HandleAvatarTouchSelection() {

}
