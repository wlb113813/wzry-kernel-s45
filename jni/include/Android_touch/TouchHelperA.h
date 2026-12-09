#pragma once

#include <linux/input.h>
#include <vector>
#include <functional>
#include "VectorStruct.h"

extern int abs_ScreenX, abs_ScreenY;
extern void Touch_Init(const ImVec2 &s);
extern void Touch_setOrientation(int orientation_);
extern void Touch_Down(int id, int x, int y);
extern void Touch_Move(int id, int x, int y);
extern void Touch_Up(int id);

namespace Touch {
    struct touchObj {
        bool isVirtual = false;  // 标记是否为虚拟触摸点
        Vector2 pos{};
        int id = 0;
        bool isDown = false;
        
    bool isTmpDown = false;
    int x = 0;
    int y = 0;
    
    int size1 = 0;
	int size2 = 0;
	int size3 = 0;
    };
    
    
    struct Device {
        int fd;
        float S2TX;
        float S2TY;
        input_absinfo absX, absY;
        touchObj Finger[10];

        Device() { memset((void *) this, 0, sizeof(*this)); }
    };
    
    
    

    bool Init(const Vector2 &s, bool p_readOnly);

    void Close();

    void SyncImGuiInput();

    void Down(float x, float y);

    void Move(float x, float y);

    void Up();

    void Move(touchObj *touch, float x, float y);

    void UploadYB();

    void Upload();
    
    // 极致性能版本的触摸上传函数（无安全检查）
    void UltraFastUpload();
    
    void SetTouchObstacle(Vector2 *Pos, Vector2 *Size, int Count);

    void SetCallBack(const std::function<void(std::vector<Device> *)> &cb);

    Vector2 Touch2Screen(const Vector2 &coord);

    Vector2 GetScale();

    void setOrientation(int orientation);

    void setOtherTouch(bool p_otherTouch);
    
    void Swipe(const Vector2 &startPos, const Vector2 &endPos, int duration_ms);
    
    void InjectVirtualTouch(int id, const Vector2& pos);
    
    bool Touchpoint();
    
    Vector2 Screen2Touch(const Vector2 &screenCoord) ;
    
    bool FlyTouchpoint();
    
    // 检测卡CD区域触摸，返回是否触发以及按下到抬起的时间间隔
    struct CardCDTouchInfo {
        bool triggered;  // 是否触发
        float duration;  // 按下到抬起的时间间隔（秒）
        Vector2 startPos; // 滑动起点位置（屏幕坐标）
        Vector2 endPos;   // 滑动终点位置（屏幕坐标）
    };
    
    CardCDTouchInfo CardCDTouchpoint();
    
    void PrepareTouch(int id, float x, float y) ;
    
    void FastAimTouch(int id, float x, float y);
    
    bool Touchpoint4();
    
    bool Touchpoint5();
    
}
