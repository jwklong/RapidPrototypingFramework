#include "CoordinatesGizmo.h"

CoordinatesGizmo::CoordinatesGizmo(const std::string &id, Boy::Font *font, float depth, Boy::Camera *camera) : Boy::LabelGizmo(id, font, depth)
{
    mCamera = camera;
    mFormat = "x: {0}|y: {1}";
    mScale = 0.5;

    mBoundary = new BoyLib::Rect();
}

bool CoordinatesGizmo::tick()
{
    BoyLib::Vector2 camPos = mCamera->getPosition();
    mParamMap[0] = BoyLib::UString::format("%0.1f",camPos.x);
    mParamMap[1] = BoyLib::UString::format("%0.1f",camPos.y);
    updateText();

    ((BoyLib::Rect *)mBoundary)->set(
        0,
        0,
        getWidth(),
        getHeight()
    );

    return false;
}

void CoordinatesGizmo::mouseEnter(Boy::Mouse *mouse)
{
    mColor = 0xff00ff00;
}

void CoordinatesGizmo::mouseLeave(Boy::Mouse *mouse)
{
    mColor = 0xffffffff;
}

void CoordinatesGizmo::mouseDown(Boy::Mouse *mouse, const BoyLib::Vector2 &pos, Boy::Mouse::Button theBtnNum)
{
    if (theBtnNum != Boy::Mouse::BUTTON_LEFT)
    {
        return;
    }

    mColor = 0xffff0000;
}
