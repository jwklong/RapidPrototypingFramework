#pragma once

#include "Boy/Camera.h"
#include "Boy/LabelGizmo.h"

class CoordinatesGizmo : public Boy::LabelGizmo
{
public:
    CoordinatesGizmo(const std::string &id, Boy::Font *font, float depth, Boy::Camera *camera);

    virtual bool tick();

private:
    Boy::Camera *mCamera;
};