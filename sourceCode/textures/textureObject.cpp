#include <simInternal.h>
#include <textureObject.h>
#include <app.h>
#include <boost/format.hpp>
#include <base64.h>
#include <utils.h>
#ifdef SIM_WITH_GUI
#include <guiApp.h>
#endif

unsigned int CTextureObject::_textureContentUniqueId = 0;

CTextureObject::CTextureObject(int sizeX, int sizeY)
{
    _objectHandle = sim_object_texturestart;
    _objectTypeStr = "textureData";
    _originalObjectTypeStr = _objectTypeStr;
    setMetaInfo("superClass: object");

    _objectName = "Texture";
    _textureSize[0] = sizeX;
    _textureSize[1] = sizeY;
    _oglTextureName = (unsigned int)-1;
    _textureBuffer.resize(4 * _textureSize[0] * _textureSize[1], 0);
    _providedImageWasRGBA = false;
    _changedFlag = true;
    _currentTextureContentUniqueId = _textureContentUniqueId++;
}

CTextureObject::~CTextureObject()
{
#ifdef SIM_WITH_GUI
    if ((_oglTextureName != (unsigned int)-1) && (GuiApp::uiThread != nullptr))
    { // destroy the texture in the UI thread (which may already be gone during shutdown)
        SUIThreadCommand cmdIn;
        SUIThreadCommand cmdOut;
        cmdIn.cmdId = DESTROY_GL_TEXTURE_UITHREADCMD;
        cmdIn.uintParams.push_back(_oglTextureName);
        GuiApp::uiThread->executeCommandViaUiThread(&cmdIn, &cmdOut);
    }
#endif
}

void CTextureObject::setObjectHandle(int64_t h)
{
    _objectHandle = h;
}

void CTextureObject::performTextureObjectLoadingMapping(const std::map<int, int>* map, int opType)
{
    if (opType == 3)
        _objectHandle = CScene::getLoadingMapping(map, int(_objectHandle)); // model save
}

void CTextureObject::setObjectName(const char* newName)
{
    _objectName = newName;
}

std::string CTextureObject::getObjectName() const
{
    return (_objectName);
}

void CTextureObject::getTextureSize(int& sizeX, int& sizeY) const
{
    sizeX = _textureSize[0];
    sizeY = _textureSize[1];
}

void CTextureObject::setImage(bool rgba, bool horizFlip, bool vertFlip, const unsigned char* data)
{
    int dirX = 1;
    int dirY = 1;
    int stX = 0;
    int stY = 0;
    if (horizFlip)
    {
        dirX = -1;
        stX = _textureSize[0] - 1;
    }
    if (!vertFlip)
    {
        dirY = -1;
        stY = _textureSize[1] - 1;
    }
    if (rgba)
    {
        for (int i = 0; i < _textureSize[1]; i++)
        {
            int p = i * _textureSize[0];
            int w = (stY + dirY * i) * _textureSize[0];
            for (int j = 0; j < _textureSize[0]; j++)
            {
                int q = 4 * (p + j);
                int v = 4 * (w + stX + dirX * j);
                _textureBuffer[q + 0] = data[v + 0];
                _textureBuffer[q + 1] = data[v + 1];
                _textureBuffer[q + 2] = data[v + 2];
                _textureBuffer[q + 3] = data[v + 3];
            }
        }
    }
    else
    {
        for (int i = 0; i < _textureSize[1]; i++)
        {
            int p = i * _textureSize[0];
            int w = (stY + dirY * i) * _textureSize[0];
            for (int j = 0; j < _textureSize[0]; j++)
            {
                int q = 4 * (p + j);
                int v = 3 * (w + stX + dirX * j);
                _textureBuffer[q + 0] = data[v + 0];
                _textureBuffer[q + 1] = data[v + 1];
                _textureBuffer[q + 2] = data[v + 2];
                _textureBuffer[q + 3] = 255;
            }
        }
    }
    _providedImageWasRGBA = rgba;
    _changedFlag = true;
    _currentTextureContentUniqueId = _textureContentUniqueId++;
}

bool CTextureObject::announceSceneObjectWillBeErased(int64_t objectHandle, int64_t meshHandle)
{ // return value true means this object needs destruction!
    for (int i = 0; i < int(_dependentShapes.size()); i++)
    {
        if ((_dependentShapes[i] == objectHandle) || (_dependentMeshes[i] == meshHandle))
        {
            _dependentShapes.erase(_dependentShapes.begin() + i);
            _dependentMeshes.erase(_dependentMeshes.begin() + i);
            i--; // we have to reprocess this position!
        }
    }
    return (_dependentShapes.size() == 0);
}

void CTextureObject::transferDependenciesToThere(CTextureObject* receivingObject)
{
    for (size_t i = 0; i < _dependentShapes.size(); i++)
        receivingObject->_dependentShapes.push_back(_dependentShapes[i]);
    for (size_t i = 0; i < _dependentMeshes.size(); i++)
        receivingObject->_dependentMeshes.push_back(_dependentMeshes[i]);
    clearAllDependencies();
}

void CTextureObject::addDependentObject(int64_t objectID, int64_t subObjectID)
{
    _dependentShapes.push_back(objectID);
    _dependentMeshes.push_back(subObjectID);
}

void CTextureObject::clearAllDependencies()
{
    _dependentShapes.clear();
    _dependentMeshes.clear();
}

bool CTextureObject::isSame(const CTextureObject* obj) const
{
    if ((obj->_textureSize[0] == _textureSize[0]) && (obj->_textureSize[1] == _textureSize[1]))
    {
        if (obj->_providedImageWasRGBA != _providedImageWasRGBA)
            return (false);
        for (int i = 0; i < 4 * _textureSize[0] * _textureSize[1]; i++)
        {
            if (obj->_textureBuffer[i] != _textureBuffer[i])
                return (false);
        }
        return (true);
    }
    return (false);
}

void CTextureObject::setTextureBuffer(const std::vector<unsigned char>& tb)
{
    _textureBuffer.assign(tb.begin(), tb.end());
    _changedFlag = true;
    _currentTextureContentUniqueId = _textureContentUniqueId++;
}

void CTextureObject::getTextureBuffer(std::vector<unsigned char>& tb) const
{
    tb.assign(_textureBuffer.begin(), _textureBuffer.end());
}

const unsigned char* CTextureObject::getTextureBufferPointer() const
{
    return (&_textureBuffer[0]);
}

void CTextureObject::lightenUp()
{
    for (size_t i = 0; i < _textureBuffer.size() / 4; i++)
    {
        int avg = _textureBuffer[4 * i + 0];
        avg += _textureBuffer[4 * i + 1];
        avg += _textureBuffer[4 * i + 2];
        avg /= 3;
        avg = 128 + avg / 2;
        _textureBuffer[4 * i + 0] = avg;
        _textureBuffer[4 * i + 1] = avg;
        _textureBuffer[4 * i + 2] = avg;
    }
    _changedFlag = true;
    _currentTextureContentUniqueId = _textureContentUniqueId++;
}

void CTextureObject::setRandomContent()
{
    for (size_t i = 0; i < _textureBuffer.size() / 4; i++)
    {
        _textureBuffer[4 * i + 0] = (unsigned char)(SIM_RAND_FLOAT * 255.0);
        _textureBuffer[4 * i + 1] = (unsigned char)(SIM_RAND_FLOAT * 255.0);
        _textureBuffer[4 * i + 2] = (unsigned char)(SIM_RAND_FLOAT * 255.0);
    }
    _changedFlag = true;
    _currentTextureContentUniqueId = _textureContentUniqueId++;
}

unsigned int CTextureObject::getCurrentTextureContentUniqueId() const
{
    return (_currentTextureContentUniqueId);
}

void CTextureObject::setOglTextureName(unsigned int n)
{
    _oglTextureName = n;
}

unsigned int CTextureObject::getOglTextureName() const
{
    return (_oglTextureName);
}

bool CTextureObject::getChangedFlag() const
{
    return (_changedFlag);
}

void CTextureObject::setChangedFlag(bool c)
{
    _changedFlag = c;
}

CTextureObject* CTextureObject::copyYourself() const
{
    CTextureObject* newObj = new CTextureObject(_textureSize[0], _textureSize[1]);
    newObj->_objectHandle = _objectHandle;
    newObj->_objectName = _objectName;

    newObj->_textureBuffer.assign(_textureBuffer.begin(), _textureBuffer.end());
    newObj->_providedImageWasRGBA = _providedImageWasRGBA;
    newObj->_changedFlag = true;
    newObj->_currentTextureContentUniqueId = _textureContentUniqueId++;

    newObj->_dependentShapes.assign(_dependentShapes.begin(), _dependentShapes.end());
    newObj->_dependentMeshes.assign(_dependentMeshes.begin(), _dependentMeshes.end());

    return (newObj);
}

unsigned char* CTextureObject::readPortionOfTexture(const char* type, int posX, int posY, int sizeX, int sizeY) const
{
    if ((type == nullptr) || (sizeX < 1) || (sizeY < 1))
        return nullptr;

           // Destination format
    int channels; // bytes per pixel in returned buffer
    if (std::strcmp(type, "rgba") == 0)
        channels = 4;
    else if (std::strcmp(type, "rgb") == 0)
        channels = 3;
    else if (std::strcmp(type, "grey") == 0)
        channels = 1;
    else
        return nullptr;

    const int resX = _textureSize[0];
    const int resY = _textureSize[1];

           // Zero-initialized: pixels outside the texture are black (alpha 0 for RGBA)
    unsigned char* buff = new unsigned char[size_t(sizeX) * sizeY * channels]();

           // Intersection of the requested region with the texture, in texture coordinates
    const int x0 = std::max(posX, 0);
    const int y0 = std::max(posY, 0);
    const int x1 = std::min(posX + sizeX, resX);
    const int y1 = std::min(posY + sizeY, resY);
    if ((x0 >= x1) || (y0 >= y1))
        return buff; // no overlap: fully black

    const int copyWidth = x1 - x0;
    const unsigned char* texData = _textureBuffer.data();

    for (int j = y0; j < y1; j++)
    {
        const unsigned char* src = texData + 4 * (size_t(j) * resX + x0);
        unsigned char* dst = buff + channels * (size_t(j - posY) * sizeX + (x0 - posX));

        switch (channels)
        {
        case 4: // same layout: copy whole row segment
            std::memcpy(dst, src, size_t(copyWidth) * 4);
            break;
        case 3:
            for (int i = 0; i < copyWidth; i++)
            {
                dst[3 * i + 0] = src[4 * i + 0];
                dst[3 * i + 1] = src[4 * i + 1];
                dst[3 * i + 2] = src[4 * i + 2];
            }
            break;
        default: // grey: rounded average of R, G and B
            for (int i = 0; i < copyWidth; i++)
            {
                const int sum = src[4 * i + 0] + src[4 * i + 1] + src[4 * i + 2];
                dst[i] = (unsigned char)((sum + 1) / 3);
            }
            break;
        }
    }
    return buff;
}

bool CTextureObject::writePortionOfTexture(const unsigned char* data, const char* type, int posX, int posY, int sizeX, int sizeY, bool circular, double interpol)
{
    // Source format
    int srcChannels; // bytes per pixel in source data
    int dstChannels; // texture channels written (texture always has 4)
    bool grey = false;
    if (type == nullptr)
        return false;
    if (std::strcmp(type, "rgba") == 0)
    {
        srcChannels = 4;
        dstChannels = 4;
    }
    else if (std::strcmp(type, "rgb") == 0)
    {
        srcChannels = 3;
        dstChannels = 3;
    }
    else if (std::strcmp(type, "grey") == 0)
    {
        srcChannels = 1;
        dstChannels = 3; // grey value replicated to R, G and B
        grey = true;
    }
    else
        return false;

    const int resX = _textureSize[0];
    const int resY = _textureSize[1];

           // Intersection of the source region with the texture, in texture coordinates
    const int x0 = std::max(posX, 0);
    const int y0 = std::max(posY, 0);
    const int x1 = std::min(posX + sizeX, resX);
    const int y1 = std::min(posY + sizeY, resY);

           // Circle parameters (integer halves, as in the original)
    const int halfX = sizeX / 2;
    const int halfY = sizeY / 2;
    // A circle with a zero half-size never wrote anything in the original (division by 0 -> inf/NaN)
    const bool degenerateCircle = circular && ((halfX == 0) || (halfY == 0));

    if ((x0 < x1) && (y0 < y1) && !degenerateCircle)
    {
        const int copyWidth = x1 - x0;
        const int hx = posX + halfX;
        const int hy = posY + halfY;
        const bool blend = (interpol != 0.0);
        const double interpolI = 1.0 - interpol;
        const bool fastCopy = !circular && !blend && (srcChannels == 4);
        unsigned char* texData = _textureBuffer.data();

        for (int j = y0; j < y1; j++)
        {
            const unsigned char* srcRow = data + srcChannels * (size_t(j - posY) * sizeX + (x0 - posX));
            unsigned char* dstRow = texData + 4 * (size_t(j) * resX + x0);

                   // Fast path: plain rectangular RGBA copy of the whole row segment
            if (fastCopy)
            {
                std::memcpy(dstRow, srcRow, size_t(copyWidth) * 4);
                continue;
            }

            double dy2 = 0.0;
            if (circular)
            {
                const double dy = double(hy - j) / double(halfY);
                dy2 = dy * dy;
            }

            for (int i = 0; i < copyWidth; i++)
            {
                if (circular)
                {
                    const double dx = double(hx - (x0 + i)) / double(halfX);
                    if (dx * dx + dy2 > 1.0)
                        continue; // outside the circle
                }

                const unsigned char* src = srcRow + srcChannels * i;
                unsigned char* dst = dstRow + 4 * i;

                for (int c = 0; c < dstChannels; c++)
                {
                    const unsigned char v = grey ? src[0] : src[c];
                    if (blend)
                        dst[c] = (unsigned char)(v * interpolI + dst[c] * interpol);
                    else
                        dst[c] = v;
                }
            }
        }
    }

    _changedFlag = true;
    _currentTextureContentUniqueId = _textureContentUniqueId++;

    if (posX < 0)
    {
        sizeX += posX;
        posX = 0;
    }
    if (posX + sizeX > _textureSize[0])
        sizeX = _textureSize[0] - posX;
    if (posY < 0)
    {
        sizeY += posY;
        posY = 0;
    }
    if (posY + sizeY > _textureSize[1])
        sizeY = _textureSize[1] - posY;
    if ((sizeX > 0) && (sizeY > 0))
    {
        unsigned char* dataToSend = readPortionOfTexture("rgba", posX, posY, sizeX, sizeY);
        CCbor* ev = App::scenes->createEvent(EVENTTYPE_OBJECTCHANGED, _objectHandle, _objectHandle, nullptr, false);
        ev->appendKeyBuff("portion", dataToSend, sizeX * sizeY * 4);
        int ss[2] = {sizeX, sizeY};
        ev->appendKeyInt32Array("size", ss, 2);
        ss[0] = posX;
        ss[1] = posY;
        ev->appendKeyInt32Array("pos", ss, 2);
        App::scenes->pushEvent();
        delete[] dataToSend;
    }
    return true;
}

void CTextureObject::serialize(CSer& ar)
{
    if (ar.isBinary())
    {
        if (ar.isStoring())
        { // Storing
            ar.storeDataName("Ipa");
            ar << int(_objectHandle) << _textureSize[0] << _textureSize[1];
            ar.flush();

            ar.storeDataName("Gon");
            ar << _objectName;
            ar.flush();

            ar.storeDataName("Bst");
            unsigned char nothing = 0;
            SIM_SET_CLEAR_BIT(nothing, 0, _providedImageWasRGBA);
            ar << nothing;
            ar.flush();

            if (App::scene->undoBufferContainer->isUndoSavingOrRestoringUnderWay())
            { // undo/redo serialization:
                ar.storeDataName("Img");
                ar << App::scene->undoBufferContainer->undoBufferArrays.addTextureBuffer(
                    _textureBuffer, App::scene->undoBufferContainer->getNextBufferId());
                ar.flush();
            }
            else
            { // normal serialization
                ar.storeDataName("Img");
                for (int i = 0; i < _textureSize[0] * _textureSize[1]; i++)
                {
                    ar << _textureBuffer[4 * i + 0];
                    ar << _textureBuffer[4 * i + 1];
                    ar << _textureBuffer[4 * i + 2];
                    if (_providedImageWasRGBA)
                        ar << _textureBuffer[4 * i + 3];
                }
                ar.flush();
            }

            ar.storeDataName(SER_END_OF_OBJECT);
        }
        else
        { // Loading
            int byteQuantity;
            std::string theName = "";
            while (theName.compare(SER_END_OF_OBJECT) != 0)
            {
                theName = ar.readDataName();
                if (theName.compare(SER_END_OF_OBJECT) != 0)
                {
                    bool noHit = true;
                    if (theName.compare("Ipa") == 0)
                    {
                        noHit = false;
                        ar >> byteQuantity;
                        int hh;
                        ar >> hh >> _textureSize[0] >> _textureSize[1];
                        _objectHandle = hh;
                    }
                    if (theName.compare("Gon") == 0)
                    {
                        noHit = false;
                        ar >> byteQuantity;
                        ar >> _objectName;
                    }
                    if (theName == "Bst")
                    {
                        noHit = false;
                        ar >> byteQuantity;
                        unsigned char nothing;
                        ar >> nothing;
                        _providedImageWasRGBA = SIM_IS_BIT_SET(nothing, 0);
                    }
                    if (App::scene->undoBufferContainer->isUndoSavingOrRestoringUnderWay())
                    { // undo/redo serialization
                        if (theName.compare("Img") == 0)
                        {
                            noHit = false;
                            ar >> byteQuantity;
                            int id;
                            ar >> id;
                            App::scene->undoBufferContainer->undoBufferArrays.getTextureBuffer(id,
                                                                                                      _textureBuffer);
                            _changedFlag = true;
                            _currentTextureContentUniqueId = _textureContentUniqueId++;
                        }
                    }
                    else
                    { // normal serialization
                        if (theName == "Img")
                        {
                            noHit = false;
                            ar >> byteQuantity;
                            _textureBuffer.resize(4 * _textureSize[0] * _textureSize[1], 0);
                            for (int i = 0; i < _textureSize[0] * _textureSize[1]; i++)
                            {
                                ar >> _textureBuffer[4 * i + 0];
                                ar >> _textureBuffer[4 * i + 1];
                                ar >> _textureBuffer[4 * i + 2];
                                if (_providedImageWasRGBA)
                                    ar >> _textureBuffer[4 * i + 3];
                                else
                                    _textureBuffer[4 * i + 3] = 255;
                            }
                            _changedFlag = true;
                            _currentTextureContentUniqueId = _textureContentUniqueId++;
                        }
                    }
                    if (noHit)
                        ar.loadUnknownData();
                }
            }
        }
    }
    else
    {
        if (ar.isStoring())
        {
            ar.xmlAddNode_string("name", _objectName.c_str());
            ar.xmlAddNode_int("id", int(_objectHandle));
            ar.xmlAddNode_ints("resolution", _textureSize, 2);
            ar.xmlAddNode_bool("rgba", _providedImageWasRGBA);
            if (ar.xmlSaveDataInline(_textureSize[0] * _textureSize[1] * 4))
            {
                std::string str(base64_encode(&_textureBuffer[0], _textureSize[0] * _textureSize[1] * 4));
                ar.xmlAddNode_string("data_base64Coded", str.c_str());
            }
            else
                ar.xmlAddNode_imageFile("file", (std::string("texture_") + _objectName).c_str(), &_textureBuffer[0],
                                        _textureSize[0], _textureSize[1], true);
        }
        else
        {
            ar.xmlGetNode_string("name", _objectName);
            int hh;
            ar.xmlGetNode_int("id", hh);
            _objectHandle = hh;
            ar.xmlGetNode_ints("resolution", _textureSize, 2);
            ar.xmlGetNode_bool("rgba", _providedImageWasRGBA);
            std::string str;
            if (ar.xmlGetNode_string("data_base64Coded", str, false))
                str = base64_decode(str);
            else
            {
                std::vector<unsigned char> img;
                ar.xmlGetNode_imageFile("file", img);
                str.resize(img.size());
                for (size_t i = 0; i < img.size(); i++)
                    str[i] = img[i];
            }
            _textureBuffer.resize(4 * _textureSize[0] * _textureSize[1], 0);
            for (size_t i = 0; i < _textureSize[0] * _textureSize[1] * 4; i++)
                _textureBuffer[i] = str[i];
        }
    }
}

int CTextureObject::getBufferProperty(const char* ppName, std::string& pState) const
{
    int retVal = Obj::getBufferProperty(ppName, pState);

    if (retVal == sim_propertyret_unknownproperty)
    {
        pState.clear();
        if (strcmp(ppName, prop(PropTextureData::image).name) == 0)
        {
            pState.assign(_textureBuffer.begin(), _textureBuffer.end());
            retVal = sim_propertyret_ok;
        }
    }
    return retVal;
}

int CTextureObject::getIntArrayProperty(const char* ppName, std::vector<int>& pState) const
{
    int retVal = Obj::getIntArrayProperty(ppName, pState);
    pState.clear();
    if (retVal == sim_propertyret_unknownproperty)
    {
        if (strcmp(ppName, prop(PropTextureData::resolution).name) == 0)
        {
            pState.push_back(_textureSize[0]);
            pState.push_back(_textureSize[1]);
            retVal = sim_propertyret_ok;
        }
    }
    return retVal;
}

int CTextureObject::getPropertyName(int& index, std::string& pName, std::string& appartenance, int excludeFlags) const
{
    int retVal = Obj::getPropertyName(index, pName, appartenance, excludeFlags);
    if (retVal == sim_propertyret_unknownproperty)
    {
        appartenance = _objectTypeStr;
        for (size_t i = 0; i < allProps_textureData.size(); i++)
        {
            if ((pName.size() == 0) || utils::startsWith(allProps_textureData[i].name, pName.c_str()))
            {
                if ((allProps_textureData[i].flags & excludeFlags) == 0)
                {
                    index--;
                    if (index == -1)
                    {
                        pName = allProps_textureData[i].name;
                        retVal = sim_propertyret_ok;
                        break;
                    }
                }
            }
        }
    }
    return retVal;
}

int CTextureObject::getPropertyInfo(const char* ppName, int& info, std::string& infoTxt) const
{
    int retVal = Obj::getPropertyInfo(ppName, info, infoTxt);
    if (retVal == sim_propertyret_unknownproperty)
    {
        for (size_t i = 0; i < allProps_textureData.size(); i++)
        {
            if (strcmp(allProps_textureData[i].name, ppName) == 0)
            {
                retVal = allProps_textureData[i].type;
                info = allProps_textureData[i].flags;
                if (infoTxt == "j")
                    infoTxt = allProps_textureData[i].info.json;
                else
                {
                    auto w = allProps_textureData[i].info.map;
                    std::string descr = w["description"].toString().toStdString();
                    std::string label = w["label"].toString().toStdString();
                    if ( (infoTxt == "s") || (descr == "") )
                        infoTxt = label;
                    else
                        infoTxt = descr;
                }
                break;
            }
        }
    }
    return retVal;
}

void CTextureObject::pushCreationEvent()
{
    if (App::scenes->getEventsEnabled())
    {
        CCbor* ev = App::scenes->createEvent(EVENTTYPE_OBJECTADDED, _objectHandle, _objectHandle, nullptr, false);
        Obj::pushNakedGenesisEvents(ev);
        ev->appendKeyBuff(prop(PropTextureData::image).name, _textureBuffer.data(), _textureBuffer.size());
        ev->appendKeyInt32Array(prop(PropTextureData::resolution).name, _textureSize, 2);
        ev->appendKeyInt64(prop(PropObject::handle).name, _objectHandle);
        App::scenes->pushEvent();
    }
}
