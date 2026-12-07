#include "LabelGizmo.h"

#include "Camera.h"
#include "Font.h"
#include "Util.h"

using namespace Boy;

LabelGizmo::LabelGizmo(const std::string &id, Font *font, float depth) : SceneObject(id, depth)
{
    mFont = font;
    mColor = 0xffffffff;
    mWrapWidth = -1;
    mAlignmentH = LEFT;
    mAlignmentV = TOP;
    mScale = 1;
}

LabelGizmo::LabelGizmo(const LabelGizmo &label) : SceneObject(label)
{
    mFont = label.mFont;
    mColor = label.mColor;
    mWrapWidth = label.mWrapWidth;
    mAlignmentH = label.mAlignmentH;
    mAlignmentV = label.mAlignmentV;
    mScale = label.mScale;

    if (label.mFormat != "")
    {
        mFormat = label.mFormat;
        updateText();
    }
}

LabelGizmo::~LabelGizmo()
{

}

void LabelGizmo::draw(Graphics *g, Camera *camera)
{
    BoyLib::Vector2 screenPos = getPosition();
    if (mContext == WORLD_COORDS)
    {
        screenPos = camera->worldToScreen(screenPos, mDepth);
    }
    draw(g, screenPos.x, screenPos.y);
}

void LabelGizmo::draw(Graphics *g, float x, float y)
{
    if (!mIsVisible || mLines.empty())
    {
        return;
    }

    int screenWidth = g->getWidth();
    int screenHeight = g->getHeight();
    int stringWidth = getWidth();
    int stringHeight = getHeight();

    if (
        stringWidth + x < 0.0f || x - stringWidth > screenWidth ||
        stringHeight + y < 0.0f || y - stringHeight > screenHeight
    )
    {
        return;
    }

    g->pushTransform();
    g->setColorizationEnabled(true);
    g->setColor(mColor);
    g->rotateRad(getRotation());
    g->translate(x, y);

    float yOffset = 0.0f;
    if (mLines.size() == 1)
    {
        if (mAlignmentV == TOP)
        {
            yOffset = 0.5f * stringHeight;
        }
        else if (mAlignmentV == BOTTOM)
        {
            yOffset = -0.5f * stringHeight;
        }
    }
    else
    {
        yOffset = mFont->getHeight() * 0.5f * mScale;
        if (mAlignmentV == MIDDLE)
        {
            yOffset -= 0.5f * stringHeight;
        }
        else if (mAlignmentV == BOTTOM)
        {
            yOffset -= stringHeight;
        }
    }

    for (size_t i = 0; i < mLines.size(); ++i)
    {
        BoyLib::UString line = mLines[i];
        float lineWidth = mFont->getStringWidth(line);

        float xOffset = 0.0f;
        if (mAlignmentH == 1)
        {
            xOffset = -lineWidth * 0.5f;
        }
        else if (mAlignmentH == RIGHT)
        {
            xOffset = -lineWidth;
        }

        g->pushTransform();
        g->preTranslate(xOffset, yOffset);
        mFont->drawString(g, line, mScale);
        g->popTransform();

        yOffset += static_cast<float>(mFont->getHeight()) * mScale;
    }

    g->setColorizationEnabled(false);
    g->popTransform();
}

int LabelGizmo::getWidth()
{
    int width = 0;

    for (std::vector<BoyLib::UString>::iterator iter = mLines.begin() ;
        iter != mLines.end() ;
        iter ++)
    {
        int stringWidth = mFont->getStringWidth(*iter);
        if (stringWidth > width)
        {
            width = stringWidth;
        }
    }

    return width * mScale;
}

int LabelGizmo::getHeight()
{
    return (mFont->getHeight() + mFont->getLineSpacing() * (mLines.size() - 1)) * mScale;
}

void LabelGizmo::updateText() {
    mFormattedText.clear();

    int pos = 0;
    while (pos < mFormat.length()) {
        int bracePos = mFormat.findChar(L'{', pos);
        if (bracePos < 0) {
            break;
        }

        if (bracePos > pos) {
            mFormattedText.append(mFormat.substr(pos, bracePos - pos));
        }

        wchar_t nextChar = mFormat[bracePos + 1];
        wchar_t closeChar = mFormat[bracePos + 2];
        pos = bracePos + 1;

        bool isDigitPlaceholder =
            ((char)nextChar >= '0' && (char)nextChar <= '9') &&
            ((char)closeChar == '}');

        if (isDigitPlaceholder) {
            int paramKey = (int)((char)nextChar - '0');
            std::map<int, BoyLib::UString>::const_iterator paramIt = mParamMap.find(paramKey);
            if (paramIt != mParamMap.end()) {
                mFormattedText.append(paramIt->second);
                pos += 2;
                continue;
            }
        }

        // Unmatched or missing parameter: emit literal '{' (asc_5D1C44)
        mFormattedText.append(BoyLib::UString("{"));
    }

    if (pos < mFormat.length()) {
        mFormattedText.append(mFormat.substr(pos, -1));
    }

    mLines.clear();

    std::vector<BoyLib::UString> words;
    tokenize(
        mFormattedText,
        " ",
        "|",
        words
    );

    BoyLib::UString string;
    int stringWidth = 0;

    for (size_t i = 0; i < words.size(); ++i) {
        BoyLib::UString token = words[i];

        if (token == BoyLib::UString("|")) {
            mLines.push_back(string);
            string = BoyLib::UString("");
            stringWidth = 0;
            continue;
        }

        int tokenWidth = mFont->getStringWidth(token) * mScale;

        if (mWrapWidth > 0 && (stringWidth + tokenWidth) > mWrapWidth) {
            mLines.push_back(string);
            string = BoyLib::UString("");
            stringWidth = 0;
        }

        stringWidth += tokenWidth;
        string.append(token.trim());
    }

    if (string.length() > 0) {
        mLines.push_back(string.trim());
    }
}

BoyLib::UString LabelGizmo::getParam(int i)
{
    std::map<int, BoyLib::UString>::iterator iter = mParamMap.find(i);
    if (iter!=mParamMap.end())
    {
        return iter->second;
    }
    return "";
}

LabelGizmo *LabelGizmo::clone(std::map<BoyLib::Cloneable*, BoyLib::Cloneable*> *cloneMap)
{
    LabelGizmo *clone = new LabelGizmo(*this);
    if (cloneMap!=NULL)
    {
        (*cloneMap)[this] = clone;
    }
    return clone;
}