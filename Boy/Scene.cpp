#include "Scene.h"

#include <assert.h>
#include <float.h>
#include "Camera.h"
#include "Environment.h"
#include "SceneObject.h"

using namespace Boy;

Scene::Scene(std::string id, bool createSim)
{
    mId = id;

    mCamera = new Camera("");

    mMinX = -FLT_MAX;
    mMaxX = FLT_MAX;
    mMinY = -FLT_MAX;
    mMaxY = FLT_MAX;

    mAutoboundsEnabled = false;
    mAutoMinX = -1e8f;
    mAutoMaxX = 1e8f;
    mAutoMinY = -1e8f;
    mAutoMaxY = 1e8f;

    mBackgroundColor = 0x00000000;
    mListener = NULL;

    if (createSim)
    {
        mSimulation = new PhysBoy::World();
    } else
    {
        mSimulation = NULL;
    }

    for (int i=0 ; i<MOUSE_COUNT_MAX ; i++)
    {
        mObjectUnderMouse[i] = NULL;
    }
}

Scene::~Scene()
{
    for (int i = 0; i < mObjects.size(); i++)
    {
        delete mObjects[i];
    }
    mObjects.clear();
    mObjectsById.clear();

    if (mSimulation != NULL)
    {
        delete mSimulation;
    }

    if (mCamera != NULL)
    {
        delete mCamera;
    }
}

void Scene::addObject(SceneObject *object)
{
    if (!object->mId.empty())
    {
        auto it = mObjectsById.find(object->mId);
        if (it != mObjectsById.end())
        {
            envDebugLog("warning: duplicate ids in scene file (%s)\n", object->mId.c_str());
        }
        mObjectsById[object->mId] = object;
    }

    mObjects.push_back(object);
    bubbleSortPass();

    object->handleAdd(this);
    if (mListener != NULL)
    {
        mListener->addedToScene(this);
    }
}

void Scene::removeObject(SceneObject *object)
{
    auto vectorIt = std::find(mObjects.begin(), mObjects.end(), object);
    if (vectorIt != mObjects.end())
    {
        mObjects.erase(vectorIt);
    }

    if (!object->mId.empty())
    {
        auto mapIt = mObjectsById.find(object->mId);
        if (mapIt != mObjectsById.end())
        {
            mObjectsById.erase(mapIt);
        }
    }

    object->handleRemove(this);
    if (mListener != NULL)
    {
        mListener->removedFromScene(this);
    }
}

void Scene::handleDepthChanged(SceneObject* obj)
{
    auto it = std::find(mObjects.begin(), mObjects.end(), obj);
    if (it != mObjects.end()) {
        mObjects.erase(it);
    }
    mObjects.push_back(obj);
    bubbleSortPass();
}

SceneObject *Scene::getObjectById(const std::string &id)
{
    assert(mObjectsById.find(id)!=mObjectsById.end());
    return mObjectsById[id];
}

SceneObject *Scene::getObjectAt(const BoyLib::Vector2 &screenPos)
{
    SceneObject* bestMatch = NULL;

    for (int i = 0; i < mObjects.size(); i++)
    {
        SceneObject* object = mObjects[i];

        if (!object->isVisible())
        {
            continue;
        }

        BoyLib::Vector2 targetPos = screenPos;
        if (object->mContext == SceneObject::WORLD_COORDS) {
            targetPos = mCamera->screenToWorld(screenPos, object->mDepth);
        }

        if (object->contains(targetPos)) {
            bool shouldReplace = false;
            if (!bestMatch) {
                shouldReplace = true;
            } else if (!bestMatch->mIsOverlay && object->mIsOverlay) {
                shouldReplace = true;
            } else if (bestMatch->mIsOverlay == object->mIsOverlay) {
                if (bestMatch->mDepth < object->mDepth) {
                    shouldReplace = true;
                }
            }

            if (shouldReplace) {
                bestMatch = object;
            }
        }
    }

    return bestMatch;
}

void Scene::addAutoBounds(float minx, float maxx, float miny, float maxy)
{
    if (minx < mAutoMinX) mAutoMinX = minx;
    if (maxx > mAutoMaxX) mAutoMaxX = maxx;
    if (miny < mAutoMinY) mAutoMinY = miny;
    if (maxy > mAutoMaxY) mAutoMaxY = maxy;
}

bool Scene::boundsContain(const BoyLib::Vector2 &point)
{
    float minX = mMinX;
    float maxX = mMaxX;
    float minY = mMinY;
    float maxY = mMaxY;

    if (mAutoboundsEnabled)
    {
        if (mAutoMinX < mAutoMaxX)
        {
            if (minX < mAutoMinX) minX = mAutoMinX;
            if (maxX > mAutoMaxX) maxX = mAutoMaxX;
        }
        if (mAutoMinY < mAutoMaxY)
        {
            if (minY < mAutoMinY) minY = mAutoMinY;
            if (maxY > mAutoMaxY) maxY = mAutoMaxY;
        }
    }

    return (point.x >= minX && point.x <= maxX && point.y >= minY && point.y <= maxY);
}

void Scene::ensureCameraInBounds(bool ignoreAutobounds)
{
    if (Environment::instance()->isDebugEnabled())
    {
        return;
    }

    float minX = mMinX;
    float maxX = mMaxX;
    float minY = mMinY;
    float maxY = mMaxY;

    if (mAutoboundsEnabled && !ignoreAutobounds)
    {
        if (mAutoMinX < mAutoMaxX)
        {
            if (minX < mAutoMinX) minX = mAutoMinX;
            if (maxX > mAutoMaxX) maxX = mAutoMaxX;
        }
        if (mAutoMinY < mAutoMaxY)
        {
            if (minY < mAutoMinY) minY = mAutoMinY;
            if (maxY > mAutoMaxY) maxY = mAutoMaxY;
        }
    }

    Graphics *graphics = Environment::instance()->getGraphics();

    // horizontal clamping
    float halfWidth = (float)graphics->getWidth() / mCamera->getZoom() * 0.5f;
    BoyLib::Vector2 camPos = mCamera->getPosition();
    bool fitsRight = (camPos.x + halfWidth <= maxX);
    if (camPos.x - halfWidth < minX) {
        if (fitsRight) {
            mCamera->setPosition(minX + halfWidth, camPos.y);
            mCamera->mVel = BoyLib::Vector2(0.0f, mCamera->mVel.y);
        }
    } else if (!fitsRight) {
        mCamera->setPosition(maxX - halfWidth, camPos.y);
        mCamera->mVel = BoyLib::Vector2(0.0f, mCamera->mVel.y);
    }

    // vertical clamping
    float halfHeight = (float)graphics->getHeight() / mCamera->getZoom() * 0.5f;
    camPos = mCamera->getPosition();
    float camY = camPos.y - mCamera->mOffset.y;
    bool fitsBottom = (camY + halfHeight <= maxY);
    if (camY - halfHeight < minY) {
        if (fitsBottom) {
            mCamera->setPosition(camPos.x, minY + halfHeight + mCamera->mOffset.y);
            mCamera->mVel = BoyLib::Vector2(mCamera->mVel.x, 0.0f);
        }
    } else if (!fitsBottom) {
        mCamera->setPosition(camPos.x, maxY - halfHeight + mCamera->mOffset.y);
        mCamera->mVel = BoyLib::Vector2(mCamera->mVel.x, 0.0f);
    }

    // zoom aaah
    BoyLib::Vector2 worldMin = mCamera->screenToWorld(BoyLib::Vector2(0.0f, 0.0f), 0.0f);
    BoyLib::Vector2 worldMax = mCamera->screenToWorld(BoyLib::Vector2(graphics->getWidth(), graphics->getHeight()), 1.0f);
    float baseZoom = mCamera->mBaseZoom;
    float currentZoom = mCamera->getZoom();
    float zoomRatio = currentZoom / baseZoom;
    float targetZoom = zoomRatio;

    if ((maxX - minX) < (worldMax.x - worldMin.x)) {
        targetZoom = ((worldMax.x - worldMin.x) / (maxX - minX)) * zoomRatio;
        mCamera->setZoom(targetZoom);
    }
    if ((maxY - minY) < (worldMax.y - worldMin.y)) {
        float heightZoom = ((worldMax.y - worldMin.y) / (maxY - minY)) * zoomRatio;
        if (targetZoom < heightZoom) {
            targetZoom = heightZoom;
            mCamera->setZoom(targetZoom);
        }
    }

    if (!ignoreAutobounds) {
        ensureCameraInBounds(true);
    }
}

void Scene::tick(float time, float stepSize, bool fastStep)
{
    if (time != 0.0f)
    {
        if (mSimulation)
        {
            // mSimulation->step(stepSize, fastStep);
        }

        for (int i = mObjects.size() - 1; i >= 0; i--) // go backwards
        {
            SceneObject* obj = mObjects[i];

            if (obj->tick()) {
                removeObject(obj);

                delete obj;
            }
        }
    }
}

void Scene::draw(Graphics *g, float minDepth, float maxDepth, bool inclusive)
{
    for (int i = 0; i < mObjects.size(); i++)
    {
        SceneObject *object = mObjects[i];

        if (object->mIsOverlay)
        {
            continue;
        }

        if (maxDepth < object->mDepth) // exit out loop since depth will only increase from here
        {
            return;
        }

        if (minDepth <= object->mDepth)
        {
            if (inclusive || (object->mDepth != minDepth && object->mDepth != maxDepth))
            {
                if (object->isVisible())
                {
                    object->draw(g, mCamera);
                }
            }
        }
    }
}

void Scene::drawOverlays(Graphics *g)
{
    for (int i = 0; i < mObjects.size(); i++)
    {
        SceneObject *object = mObjects[i];

        if (object->mIsOverlay)
        {
            object->draw(g, mCamera);
        }
    }
}

void Scene::drawOverlays2(Graphics *g)
{
    for (int i = 0; i < mObjects.size(); i++)
    {
        SceneObject *object = mObjects[i];

        if (object->mIsOverlay2)
        {
            object->draw(g, mCamera);
        }
    }
}

float Scene::getMinY()
{
    if (mAutoboundsEnabled && mAutoMinY < mAutoMaxY && mAutoMinY > mMinY)
    {
        return mAutoMinY;
    }
    return mMinY;
}

Scene *Scene::clone(std::map<BoyLib::Cloneable*, BoyLib::Cloneable*> *cloneMap)
{
    Scene* clone = new Scene(mId, false);

    clone->mMinX = mMinX;
    clone->mMaxX = mMaxX;
    clone->mMinY = mMinY;
    clone->mMaxY = mMaxY;

    clone->mAutoboundsEnabled = mAutoboundsEnabled;
    clone->mAutoMinX = mAutoMinX;
    clone->mAutoMaxX = mAutoMaxX;
    clone->mAutoMinY = mAutoMinY;
    clone->mAutoMaxY = mAutoMaxY;

    clone->mBackgroundColor = mBackgroundColor;

    if (cloneMap != NULL)
    {
        (*cloneMap)[this] = clone;
    }

    if (mCamera != NULL)
    {
        clone->mCamera = (Camera*)mCamera->clone(cloneMap);
    }

    for (int i = 0; i < mObjects.size(); i++)
    {
        SceneObject *object = mObjects[i];
        if (object != NULL && !object->isTransient())
        {
            clone->addObject((SceneObject*)object->clone(cloneMap));
        }
    }

    if (mSimulation != NULL)
    {
        clone->mSimulation = (PhysBoy::World*)mSimulation->clone(cloneMap);
    }

    return clone;
}

void Scene::remap(std::map<Cloneable*, Cloneable*> &cloneMap)
{
    if (mCamera != NULL)
    {
        mCamera->remap(cloneMap);
    }

    for (int i = 0; i < mObjects.size(); i++)
    {
        SceneObject *object = mObjects[i];
        if (object != NULL && !object->isTransient())
        {
            object->remap(cloneMap);
        }
    }

    if (mSimulation != NULL)
    {
        mSimulation->remap(cloneMap);
    }
}

void Scene::bubbleSortPass()
{
    if (mObjects.empty())
    {
        return;
    }

    SceneObject* addedObject = mObjects.back();
    int size = mObjects.size();

    for (int i = size - 2; i >= 0; i--) {
        if (addedObject->mDepth < mObjects[i]->mDepth) {
            mObjects[i + 1] = mObjects[i];
            mObjects[i] = addedObject;
        }
    }
}

void Scene::mouseMove(Mouse *mouse)
{
    BoyLib::Vector2 mousePos = mouse->getPosition();
    int mouseId = mouse->getId();
    SceneObject *hitObject = getObjectAt(mousePos);
    SceneObject *prevObject = mObjectUnderMouse[mouseId];

    if (hitObject != NULL)
    {
        if (hitObject == prevObject)
        {
            hitObject->mouseMove(mouse, mCamera->screenToWorld(mousePos, hitObject->mDepth));
        }
        else
        {
            if (prevObject != NULL)
            {
                prevObject->mouseLeave(mouse);
            }
            hitObject->mouseEnter(mouse);
            mObjectUnderMouse[mouseId] = hitObject;
        }
    }
    else if (prevObject != NULL)
    {
        prevObject->mouseLeave(mouse);
        mObjectUnderMouse[mouseId] = NULL;
    }
}

void Scene::mouseButtonDown(Mouse *mouse, Mouse::Button button)
{
    BoyLib::Vector2 mousePos = mouse->getPosition();
    int mouseId = mouse->getId();
    SceneObject *hitObject = getObjectAt(mousePos);
    SceneObject *prevObject = mObjectUnderMouse[mouseId];

    if (prevObject != hitObject) {
        if (prevObject != NULL) {
            prevObject->mouseLeave(mouse);
        }
        this->mObjectUnderMouse[mouseId] = hitObject;
        if (hitObject != NULL) {
            hitObject->mouseEnter(mouse);
        }
    }

    if (hitObject != NULL)
    {
        hitObject->mouseDown(mouse, mCamera->screenToWorld(mousePos, hitObject->mDepth), button);
    }
}

void Scene::mouseButtonUp(Mouse *mouse, Mouse::Button button)
{
    BoyLib::Vector2 mousePos = mouse->getPosition();
    int mouseId = mouse->getId();
    SceneObject *hitObject = getObjectAt(mousePos);
    SceneObject *prevObject = mObjectUnderMouse[mouseId];

    if (prevObject != hitObject) {
        if (prevObject != NULL) {
            prevObject->mouseLeave(mouse);
        }
        this->mObjectUnderMouse[mouseId] = hitObject;
        if (hitObject != NULL) {
            hitObject->mouseEnter(mouse);
        }
    }

    if (hitObject != NULL)
    {
        hitObject->mouseUp(mouse, mCamera->screenToWorld(mousePos, hitObject->mDepth), button);
    }
}