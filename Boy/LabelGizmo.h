#pragma once

#include "Graphics.h"
#include "SceneObject.h"

namespace Boy
{
    class Font;

    class LabelGizmo : public SceneObject
    {
    public:

        enum AlignmentV
        {
            TOP = 0x0,
            MIDDLE = 0x1,
            BOTTOM = 0x2
        };
        enum AlignmentH
        {
            LEFT = 0x0,
            CENTER = 0x1,
            RIGHT = 0x2
        };

        LabelGizmo(const std::string &id, Font *font, float depth);
        LabelGizmo(const LabelGizmo &label);
        virtual ~LabelGizmo();

        virtual void draw(Graphics *g, Camera *camera);
        virtual void draw(Graphics *g, float x, float y);

        int getWidth();
        int getHeight();

        void updateText();
        BoyLib::UString getParam(int i);

        //impl of cloneable
        virtual LabelGizmo *clone(std::map<BoyLib::Cloneable*,BoyLib::Cloneable*> *cloneMap);

    protected:
        BoyLib::UString mFormattedText;
        BoyLib::UString mFormat;
        std::map<int, BoyLib::UString> mParamMap;
        std::vector<BoyLib::UString> mLines;

    public:
        Font *mFont;
        Color mColor;
        int mWrapWidth;
        AlignmentH mAlignmentH;
        AlignmentV mAlignmentV;
        float mScale;
    };
}