#pragma once

#include <string>

#include "BoyLib/Boundary.h"
#include "BoyLib/Positionable.h"
#include "BoyLib/Tickable.h"
#include "BoyLib/Vector2.h"
#include "Drawable.h"
#include "Mouse.h"

namespace Boy
{
    class Camera;
    class Graphics;
    class Scene;

    class SceneObject : public BoyLib::Positionable, public BoyLib::Tickable
    {
    public:

        enum Context
        {
            SCREEN_COORDS,
            WORLD_COORDS
        };

        SceneObject(const std::string &id, float depth);
        SceneObject(const SceneObject &obj);
        virtual ~SceneObject();

        virtual bool isVisible() { return mIsVisible; }
        virtual void setVisible(bool visible);
        virtual void setContext(Context context);

        virtual void draw(Graphics *g, Camera *camera);

        virtual void setTransient(bool transient);
        virtual bool isTransient() { return mIsTransient; }

        virtual void handleAdd(Scene *scene);
        virtual void handleRemove(Scene *scene);

        virtual bool contains(const BoyLib::Vector2 &coord);

        virtual void mouseEnter(Mouse *mouse) {}
        virtual void mouseLeave(Mouse *mouse) {}
        virtual void mouseMove(Mouse *mouse, const BoyLib::Vector2 &pos) {}
        virtual void mouseDown(Mouse *mouse, const BoyLib::Vector2 &pos, Mouse::Button theBtnNum) {}
        virtual void mouseUp(Mouse *mouse, const BoyLib::Vector2 &pos, Mouse::Button theBtnNum) {}

        //impl of cloneable
        virtual SceneObject *clone(std::map<BoyLib::Cloneable*,BoyLib::Cloneable*> *cloneMap);

        //impl of tickable
        virtual bool tick();

    public:
        std::string mId;
        Drawable *mDrawable;
        float mDepth;
        bool mIsOverlay;
        bool mIsOverlay2;
        Context mContext;

    protected:
        bool mDeleteDrawableOnDestruction;
        bool mIsVisible;
        Scene *mScene;
        bool mIsTransient;
        BoyLib::Boundary *mBoundary;
    };
}
