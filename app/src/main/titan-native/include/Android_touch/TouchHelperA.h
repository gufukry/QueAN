#pragma once

#include <linux/input.h>
#include "VectorStruct.h"


namespace Touch {
    struct touchObj {
        My_Vector2 pos{};
        int id = 0;
        bool isDown = false;
    };

    struct Device {
        int fd = -1;
        float S2TX = 0.0f;
        float S2TY = 0.0f;
        input_absinfo absX{};
        input_absinfo absY{};
        touchObj Finger[10]{};
    };

    bool Init(const My_Vector2 &s, bool p_readOnly);

    void Close();

    void Down(float x, float y);

    void Move(float x, float y);

    void Up();

    void setOrientation(int orientation);

    void RefreshScreenSize(const My_Vector2 &s);

    void setOtherTouch(bool p_otherTouch);

    void UpdateImGuiInput();

}
