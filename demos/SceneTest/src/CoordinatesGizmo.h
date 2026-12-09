#pragma once

#include "Boy/Camera.h"
#include "Boy/LabelGizmo.h"

class CoordinatesGizmo : public Boy::LabelGizmo
{
public:
    CoordinatesGizmo(const std::string &id, Boy::Font *font, float depth, Boy::Camera *camera);

    virtual bool tick();

    virtual void mouseEnter(Boy::Mouse *mouse);
    virtual void mouseLeave(Boy::Mouse *mouse);
    virtual void mouseDown(Boy::Mouse *mouse, const BoyLib::Vector2 &pos, Boy::Mouse::Button theBtnNum);

private:
    Boy::Camera *mCamera;
};