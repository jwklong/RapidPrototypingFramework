#include "CoordinatesGizmo.h"

CoordinatesGizmo::CoordinatesGizmo(const std::string &id, Boy::Font *font, float depth, Boy::Camera *camera) : Boy::LabelGizmo(id, font, depth)
{
    mCamera = camera;
    mFormat = "x: {0}|y: {1}";
    mScale = 0.5;
}

bool CoordinatesGizmo::tick()
{
    BoyLib::Vector2 camPos = mCamera->getPosition();
    mParamMap[0] = BoyLib::UString::format("%0.1f",camPos.x);
    mParamMap[1] = BoyLib::UString::format("%0.1f",camPos.y);
    updateText();
    return false;
}
