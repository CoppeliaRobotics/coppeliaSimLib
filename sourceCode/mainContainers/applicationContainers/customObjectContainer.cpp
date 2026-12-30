#include <customObjectContainer.h>
#include <app.h>

CustomObjectContainer::CustomObjectContainer(int target)
{
    _target = target;
}

CustomObjectContainer::~CustomObjectContainer()
{
    clear();
}

void CustomObjectContainer::init()
{
    if (_target == sim_handle_app)
        _loadFromAppFolder();
}

void CustomObjectContainer::pushGenesisEvents() const
{
    for (auto it = _customObjects.begin(); it != _customObjects.end(); ++it)
        it->second->pushNakedGenesisEvents();
}

void CustomObjectContainer::serialize(CSer& ar)
{
    if (ar.isBinary())
    {
        if (ar.isStoring())
        { // Storing
            for (auto it = _customObjects.begin(); it != _customObjects.end(); ++it)
            {
                CustomObject* obj = it->second;
                if (!obj->getVolatile())
                {
                    ar.storeDataName("Obj");
                    ar.setCountingMode();
                    it->second->serialize(ar);
                    if (ar.setWritingMode())
                        it->second->serialize(ar);
                }
            }
            ar.storeDataName(SER_END_OF_OBJECT);
        }
        else
        { // Loading
            int byteQuantity;
            std::string theName = "";
            _customObjects.clear();
            while (theName.compare(SER_END_OF_OBJECT) != 0)
            {
                theName = ar.readDataName();
                if (theName.compare(SER_END_OF_OBJECT) != 0)
                {
                    bool noHit = true;
                    if (theName.compare("Obj") == 0)
                    {
                        noHit = false;
                        ar >> byteQuantity;
                        CustomObject* obj = new CustomObject(-1, "", "", -1, _target);
                        obj->serialize(ar);
                        obj->setVolatile(false);
                        _customObjects.insert({obj->getObjectHandle(), obj});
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
            for (auto it = _customObjects.begin(); it != _customObjects.end(); ++it)
            {
                CustomObject* obj = it->second;
                if (!obj->getVolatile())
                {
                    ar.xmlPushNewNode("customObject");
                    obj->serialize(ar);
                    ar.xmlPopNode();
                }
            }
        }
        else
        {
            _customObjects.clear();
            if (ar.xmlPushChildNode("customObject", false))
            {
                while (true)
                {
                    CustomObject* obj = new CustomObject(-1, "", "", -1, _target);
                    obj->serialize(ar);
                    obj->setVolatile(false);
                    _customObjects.insert({obj->getObjectHandle(), obj});
                    if (!ar.xmlPushSiblingNode("customObject", false))
                        break;
                }
                ar.xmlPopNode();
            }
        }
    }
    /*
    if (!ar.isStoring())
    { // associate all objects with their classes:
        for (auto it = _customObjects.begin(); it != _customObjects.end(); ++it)
        {
            CustomObject* obj = it->second;
            CustomObject* classObj = App::scenes->customObjects->getClass(obj->getObjectTypeStr().c_str());
            int classHandle = -1;
            if (classObj != nullptr)
                classHandle = classObj->getObjectHandle();
            else
            { // too early, doesn't print yet
                std::string err = std::string("custom object ") + std::to_string(it->first) + " could not find its associated class.";
                App::logScriptMsg(nullptr, sim_verbosity_scriptwarnings, err.c_str());
            }
        }
    }
*/
}

void CustomObjectContainer::saveToAppFolderIfNeeded()
{
    bool doIt = false;
    for (auto it = _customObjects.begin(); it != _customObjects.end(); ++it)
    {
        CustomObject* obj = it->second;
        if (obj->getResetChanged() && (!obj->getVolatile()))
            doIt = true;
    }
    if (doIt)
    {
        CSer ar((App::folders->getUserSettingsPath() + "/customObjects.ttg").c_str(), CSer::filetype_csim_bin_generic_file);
        ar.writeOpenBinary(false);
        serialize(ar);
        ar.writeClose();
    }
}

void CustomObjectContainer::_loadFromAppFolder()
{
    std::string file(App::folders->getUserSettingsPath() + "/customObjects.ttg");
    if (VFile::doesFileExist(file.c_str()))
    {
        try
        {
            CSer ar(file.c_str(), CSer::filetype_csim_bin_generic_file);
            ar.readOpenBinary(CSer::filetype_csim_bin_generic_file, false);
            serialize(ar);
            ar.readClose();
        }
        catch (VFILE_EXCEPTION_TYPE e)
        {
            VFile::reportAndHandleFileExceptionError(e);
        }
    }
}

int64_t CustomObjectContainer::getFreshHandle(bool forObject) const
{
    int64_t retVal = sim_object_customappstart;
    if (forObject)
    {
        if (_target == sim_handle_scene)
            retVal = sim_object_customscenestart;
        while (getObject(retVal) != nullptr)
            retVal++;
    }
    else
    {
        retVal = sim_object_customclassstart;
        while (getClass(retVal) != nullptr)
            retVal++;
    }
    return retVal;
}

CustomObject* CustomObjectContainer::getItem(int64_t objectHandle) const
{
    CustomObject* retVal = getObject(objectHandle);
    if (retVal == nullptr)
        retVal = getClass(objectHandle);
    return retVal;
}

bool CustomObjectContainer::removeItem(int64_t objectHandle)
{
    bool retVal = removeClass(objectHandle);
    if (!retVal)
        retVal = removeObject(objectHandle);
    return retVal;
}

int64_t CustomObjectContainer::makeClass(const char* typeString, const std::vector<std::string>& superClass, const std::vector<std::string>& nameSpaces)
{
    int64_t retVal = -1;
    if (getClass(typeString) == nullptr)
    {
        retVal = getFreshHandle(false);
        CustomObject* obj = new CustomObject(retVal, typeString, "", -1, _target);
        obj->setMetaInfo(superClass, nameSpaces);
        obj->setIsClass(true);
        _customClasses.insert({typeString, obj});
        _notifyClassListChanged();
    }
    return retVal;
}

bool CustomObjectContainer::removeClass(const char* typeString)
{
    bool retVal = false;
    auto it = _customClasses.find(typeString);
    if (it != _customClasses.end())
    {
        delete it->second;
        _customClasses.erase(it);
        retVal = true;
        _notifyClassListChanged();
    }
    return retVal;
}

bool CustomObjectContainer::removeClass(int64_t objectHandle)
{
    bool retVal = false;
    for (auto it = _customClasses.begin(); it != _customClasses.end(); ++it)
    {
        if (it->second->getObjectHandle() == objectHandle)
        {
            delete it->second;
            _customClasses.erase(it);
            retVal = true;
            _notifyClassListChanged();
            break;
        }
    }
    return retVal;
}

CustomObject* CustomObjectContainer::getClass(const char* typeString) const
{
    CustomObject* retVal = nullptr;
    auto it = _customClasses.find(typeString);
    if (it != _customClasses.end())
        retVal = it->second;
    return retVal;
}

CustomObject* CustomObjectContainer::getClass(int64_t objectHandle) const
{
    CustomObject* retVal = nullptr;
    for (auto it = _customClasses.begin(); it != _customClasses.end(); ++it)
    {
        if (it->second->getObjectHandle() == objectHandle)
        {
            retVal = it->second;
            break;
        }
    }
    return retVal;
}

int64_t CustomObjectContainer::makeObject(const CustomObject* classObject, bool isVolatile, int originnakedScriptHandle)
{
    int64_t retVal = getFreshHandle(true);
    CustomObject* obj = classObject->createObject(retVal, originnakedScriptHandle);
    obj->setVolatile(isVolatile);
    _customObjects.insert({retVal, obj});
    obj->pushNakedGenesisEvents();
    _notifyObjectListChanged();
    return retVal;
}

CustomObject* CustomObjectContainer::getObject(int64_t objectHandle) const
{
    CustomObject* retVal = nullptr;
    auto it = _customObjects.find(objectHandle);
    if (it != _customObjects.end())
        retVal = it->second;
    return retVal;
}

bool CustomObjectContainer::removeObject(int64_t objectHandle)
{
    bool retVal = false;
    auto it = _customObjects.find(objectHandle);
    if (it != _customObjects.end())
    {
        delete it->second;
        _customObjects.erase(it);
        retVal = true;
        _notifyObjectListChanged();
    }
    return retVal;
}

void CustomObjectContainer::getAllObjectHandles(std::vector<int64_t>& objects) const
{
    objects.clear();
    for (auto it = _customObjects.begin(); it != _customObjects.end(); ++it)
        objects.push_back(it->first);
}

void CustomObjectContainer::getAllClassHandles(std::vector<int64_t>& classes) const
{
    classes.clear();
    for (auto it = _customClasses.begin(); it != _customClasses.end(); ++it)
        classes.push_back(it->second->getObjectHandle());
}

void CustomObjectContainer::_notifyObjectListChanged() const
{
    if ((App::scenes != nullptr) && App::scenes->getEventsEnabled())
    {
        std::vector<int64_t> customObjectList;
        getAllObjectHandles(customObjectList);
        CCbor* ev = App::scenes->createObjectChangedEvent(_target, nullptr, true);
        if (_target == sim_handle_app)
            ev->appendKeyHandleArray(prop(PropApp::customObjects).name, customObjectList.data(), customObjectList.size());
        if (_target == sim_handle_scene)
            ev->appendKeyHandleArray(prop(PropScene::customObjects).name, customObjectList.data(), customObjectList.size());
        App::scenes->pushEvent();
    }
}

void CustomObjectContainer::_notifyClassListChanged() const
{
    if ((App::scenes != nullptr) && App::scenes->getEventsEnabled() && (_target == sim_handle_app))
    {
        std::vector<int64_t> customClassList;
        getAllClassHandles(customClassList);
        CCbor* ev = App::scenes->createObjectChangedEvent(_target, nullptr, true);
        ev->appendKeyHandleArray(prop(PropApp::customClasses).name, customClassList.data(), customClassList.size());
        App::scenes->pushEvent();
    }
}

void CustomObjectContainer::announceScriptStateWillBeErased(int nakedScriptHandle)
{
    bool notify = false;
    for (auto it = _customObjects.begin(); it != _customObjects.end(); )
    {
        CustomObject* obj = it->second;
        if (obj->getnakedScriptHandle() == nakedScriptHandle)
        {
            notify = true;
            delete obj;
            it = _customObjects.erase(it);  // erase returns next valid iterator
        }
        else
            ++it;
    }
    if (notify)
        _notifyObjectListChanged();
    notify = false;
    for (auto it = _customClasses.begin(); it != _customClasses.end(); )
    {
        CustomObject* obj = it->second;
        if (obj->getnakedScriptHandle() == nakedScriptHandle)
        {
            notify = true;
            delete obj;
            it = _customClasses.erase(it);  // erase returns next valid iterator
        }
        else
            ++it;
    }
    if (notify)
        _notifyClassListChanged();
}

void CustomObjectContainer::clear()
{
    bool notify = (_customClasses.size() > 0);
    for (auto it = _customClasses.begin(); it != _customClasses.end(); ++it )
        delete it->second;
    _customClasses.clear();
    if (notify)
        _notifyClassListChanged();
    notify = (_customObjects.size() > 0);
    for (auto it = _customObjects.begin(); it != _customObjects.end(); ++it )
        delete it->second;
    _customObjects.clear();
    if (notify)
        _notifyObjectListChanged();
}

int CustomObjectContainer::setBoolProperty_t(int64_t target, const char* ppName, bool pState)
{
    int retVal = sim_propertyret_unknowntarget;
    CustomObject* obj = getItem(target);
    if (obj != nullptr)
        retVal = obj->setBoolProperty(ppName, pState);
    return retVal;
}

int CustomObjectContainer::getBoolProperty_t(int64_t target, const char* ppName, bool& pState) const
{
    int retVal = sim_propertyret_unknowntarget;
    CustomObject* obj = getItem(target);
    if (obj != nullptr)
        retVal = obj->getBoolProperty(ppName, pState);
    return retVal;
}

int CustomObjectContainer::setIntProperty_t(int64_t target, const char* ppName, int pState)
{
    int retVal = sim_propertyret_unknowntarget;
    CustomObject* obj = getItem(target);
    if (obj != nullptr)
        retVal = obj->setIntProperty(ppName, pState);
    return retVal;
}

int CustomObjectContainer::getIntProperty_t(int64_t target, const char* ppName, int& pState) const
{
    int retVal = sim_propertyret_unknowntarget;
    CustomObject* obj = getItem(target);
    if (obj != nullptr)
        retVal = obj->getIntProperty(ppName, pState);
    return retVal;
}

int CustomObjectContainer::setLongProperty_t(int64_t target, const char* ppName, int64_t pState)
{
    int retVal = sim_propertyret_unknowntarget;
    CustomObject* obj = getItem(target);
    if (obj != nullptr)
        retVal = obj->setLongProperty(ppName, pState);
    return retVal;
}

int CustomObjectContainer::getLongProperty_t(int64_t target, const char* ppName, int64_t& pState) const
{
    int retVal = sim_propertyret_unknowntarget;
    CustomObject* obj = getItem(target);
    if (obj != nullptr)
        retVal = obj->getLongProperty(ppName, pState);
    return retVal;
}

int CustomObjectContainer::setHandleProperty_t(int64_t target, const char* ppName, int64_t pState)
{
    int retVal = sim_propertyret_unknowntarget;
    CustomObject* obj = getItem(target);
    if (obj != nullptr)
        retVal = obj->setHandleProperty(ppName, pState);
    return retVal;
}

int CustomObjectContainer::getHandleProperty_t(int64_t target, const char* ppName, int64_t& pState) const
{
    int retVal = sim_propertyret_unknowntarget;
    CustomObject* obj = getItem(target);
    if (obj != nullptr)
        retVal = obj->getHandleProperty(ppName, pState);
    return retVal;
}

int CustomObjectContainer::setFloatProperty_t(int64_t target, const char* ppName, double pState)
{
    int retVal = sim_propertyret_unknowntarget;
    CustomObject* obj = getItem(target);
    if (obj != nullptr)
        retVal = obj->setFloatProperty(ppName, pState);
    return retVal;
}

int CustomObjectContainer::getFloatProperty_t(int64_t target, const char* ppName, double& pState) const
{
    int retVal = sim_propertyret_unknowntarget;
    CustomObject* obj = getItem(target);
    if (obj != nullptr)
        retVal = obj->getFloatProperty(ppName, pState);
    return retVal;
}

int CustomObjectContainer::setStringProperty_t(int64_t target, const char* ppName, const std::string& pState)
{
    int retVal = sim_propertyret_unknowntarget;
    CustomObject* obj = getItem(target);
    if (obj != nullptr)
        retVal = obj->setStringProperty(ppName, pState);
    return retVal;
}

int CustomObjectContainer::getStringProperty_t(int64_t target, const char* ppName, std::string& pState) const
{
    int retVal = sim_propertyret_unknowntarget;
    CustomObject* obj = getItem(target);
    if (obj != nullptr)
        retVal = obj->getStringProperty(ppName, pState);
    return retVal;
}

int CustomObjectContainer::setTableProperty_t(int64_t target, const char* ppName, const std::string& pState)
{
    int retVal = sim_propertyret_unknowntarget;
    CustomObject* obj = getItem(target);
    if (obj != nullptr)
        retVal = obj->setTableProperty(ppName, pState);
    return retVal;
}

int CustomObjectContainer::getTableProperty_t(int64_t target, const char* ppName, std::string& pState) const
{
    int retVal = sim_propertyret_unknowntarget;
    CustomObject* obj = getItem(target);
    if (obj != nullptr)
        retVal = obj->getTableProperty(ppName, pState);
    return retVal;
}

int CustomObjectContainer::setBufferProperty_t(int64_t target, const char* ppName, const std::string& pState)
{
    int retVal = sim_propertyret_unknowntarget;
    CustomObject* obj = getItem(target);
    if (obj != nullptr)
        retVal = obj->setBufferProperty(ppName, pState);
    return retVal;
}

int CustomObjectContainer::getBufferProperty_t(int64_t target, const char* ppName, std::string& pState) const
{
    int retVal = sim_propertyret_unknowntarget;
    CustomObject* obj = getItem(target);
    if (obj != nullptr)
        retVal = obj->getBufferProperty(ppName, pState);
    return retVal;
}

int CustomObjectContainer::setVector3Property_t(int64_t target, const char* ppName, const C3Vector& pState)
{
    int retVal = sim_propertyret_unknowntarget;
    CustomObject* obj = getItem(target);
    if (obj != nullptr)
        retVal = obj->setVector3Property(ppName, pState);
    return retVal;
}

int CustomObjectContainer::getVector3Property_t(int64_t target, const char* ppName, C3Vector& pState) const
{
    int retVal = sim_propertyret_unknowntarget;
    CustomObject* obj = getItem(target);
    if (obj != nullptr)
        retVal = obj->getVector3Property(ppName, pState);
    return retVal;
}

int CustomObjectContainer::setMatrixProperty_t(int64_t target, const char* ppName, const CMatrix& pState)
{
    int retVal = sim_propertyret_unknowntarget;
    CustomObject* obj = getItem(target);
    if (obj != nullptr)
        retVal = obj->setMatrixProperty(ppName, pState);
    return retVal;
}

int CustomObjectContainer::getMatrixProperty_t(int64_t target, const char* ppName, CMatrix& pState) const
{
    int retVal = sim_propertyret_unknowntarget;
    CustomObject* obj = getItem(target);
    if (obj != nullptr)
        retVal = obj->getMatrixProperty(ppName, pState);
    return retVal;
}

int CustomObjectContainer::setQuaternionProperty_t(int64_t target, const char* ppName, const CQuaternion& pState)
{
    int retVal = sim_propertyret_unknowntarget;
    CustomObject* obj = getItem(target);
    if (obj != nullptr)
        retVal = obj->setQuaternionProperty(ppName, pState);
    return retVal;
}

int CustomObjectContainer::getQuaternionProperty_t(int64_t target, const char* ppName, CQuaternion& pState) const
{
    int retVal = sim_propertyret_unknowntarget;
    CustomObject* obj = getItem(target);
    if (obj != nullptr)
        retVal = obj->getQuaternionProperty(ppName, pState);
    return retVal;
}

int CustomObjectContainer::setPoseProperty_t(int64_t target, const char* ppName, const CPose& pState)
{
    int retVal = sim_propertyret_unknowntarget;
    CustomObject* obj = getItem(target);
    if (obj != nullptr)
        retVal = obj->setPoseProperty(ppName, pState);
    return retVal;
}

int CustomObjectContainer::getPoseProperty_t(int64_t target, const char* ppName, CPose& pState) const
{
    int retVal = sim_propertyret_unknowntarget;
    CustomObject* obj = getItem(target);
    if (obj != nullptr)
        retVal = obj->getPoseProperty(ppName, pState);
    return retVal;
}

int CustomObjectContainer::setColorProperty_t(int64_t target, const char* ppName, const float* pState)
{
    int retVal = sim_propertyret_unknowntarget;
    CustomObject* obj = getItem(target);
    if (obj != nullptr)
        retVal = obj->setColorProperty(ppName, pState);
    return retVal;
}

int CustomObjectContainer::getColorProperty_t(int64_t target, const char* ppName, float* pState) const
{
    int retVal = sim_propertyret_unknowntarget;
    CustomObject* obj = getItem(target);
    if (obj != nullptr)
        retVal = obj->getColorProperty(ppName, pState);
    return retVal;
}

int CustomObjectContainer::setVectorProperty_t(int64_t target, const char* ppName, const std::vector<double>& pState)
{
    int retVal = sim_propertyret_unknowntarget;
    CustomObject* obj = getItem(target);
    if (obj != nullptr)
        retVal = obj->setVectorProperty(ppName, pState);
    return retVal;
}

int CustomObjectContainer::getVectorProperty_t(int64_t target, const char* ppName, std::vector<double>& pState) const
{
    int retVal = sim_propertyret_unknowntarget;
    CustomObject* obj = getItem(target);
    if (obj != nullptr)
        retVal = obj->getVectorProperty(ppName, pState);
    return retVal;
}

int CustomObjectContainer::setFloatArrayProperty_t(int64_t target, const char* ppName, const std::vector<double>& pState)
{
    int retVal = sim_propertyret_unknowntarget;
    CustomObject* obj = getItem(target);
    if (obj != nullptr)
        retVal = obj->setFloatArrayProperty(ppName, pState);
    return retVal;
}

int CustomObjectContainer::getFloatArrayProperty_t(int64_t target, const char* ppName, std::vector<double>& pState) const
{
    int retVal = sim_propertyret_unknowntarget;
    CustomObject* obj = getItem(target);
    if (obj != nullptr)
        retVal = obj->getFloatArrayProperty(ppName, pState);
    return retVal;
}

int CustomObjectContainer::setIntArrayProperty_t(int64_t target, const char* ppName, const std::vector<int>& pState)
{
    int retVal = sim_propertyret_unknowntarget;
    CustomObject* obj = getItem(target);
    if (obj != nullptr)
        retVal = obj->setIntArrayProperty(ppName, pState);
    return retVal;
}

int CustomObjectContainer::getIntArrayProperty_t(int64_t target, const char* ppName, std::vector<int>& pState) const
{
    int retVal = sim_propertyret_unknowntarget;
    CustomObject* obj = getItem(target);
    if (obj != nullptr)
        retVal = obj->getIntArrayProperty(ppName, pState);
    return retVal;
}

int CustomObjectContainer::setLongArrayProperty_t(int64_t target, const char* ppName, const std::vector<int64_t>& pState)
{
    int retVal = sim_propertyret_unknowntarget;
    CustomObject* obj = getItem(target);
    if (obj != nullptr)
        retVal = obj->setLongArrayProperty(ppName, pState);
    return retVal;
}

int CustomObjectContainer::getLongArrayProperty_t(int64_t target, const char* ppName, std::vector<int64_t>& pState) const
{
    int retVal = sim_propertyret_unknowntarget;
    CustomObject* obj = getItem(target);
    if (obj != nullptr)
        retVal = obj->getLongArrayProperty(ppName, pState);
    return retVal;
}

int CustomObjectContainer::setHandleArrayProperty_t(int64_t target, const char* ppName, const std::vector<int64_t>& pState)
{
    int retVal = sim_propertyret_unknowntarget;
    CustomObject* obj = getItem(target);
    if (obj != nullptr)
        retVal = obj->setHandleArrayProperty(ppName, pState);
    return retVal;
}

int CustomObjectContainer::getHandleArrayProperty_t(int64_t target, const char* ppName, std::vector<int64_t>& pState) const
{
    int retVal = sim_propertyret_unknowntarget;
    CustomObject* obj = getItem(target);
    if (obj != nullptr)
        retVal = obj->getHandleArrayProperty(ppName, pState);
    return retVal;
}

int CustomObjectContainer::setStringArrayProperty_t(int64_t target, const char* ppName, const std::vector<std::string>& pState)
{
    int retVal = sim_propertyret_unknowntarget;
    CustomObject* obj = getItem(target);
    if (obj != nullptr)
        retVal = obj->setStringArrayProperty(ppName, pState);
    return retVal;
}

int CustomObjectContainer::getStringArrayProperty_t(int64_t target, const char* ppName, std::vector<std::string>& pState) const
{
    int retVal = sim_propertyret_unknowntarget;
    CustomObject* obj = getItem(target);
    if (obj != nullptr)
        retVal = obj->getStringArrayProperty(ppName, pState);
    return retVal;
}

int CustomObjectContainer::setMethodProperty_t(int64_t target, const char* ppName, const void* pState)
{
    int retVal = sim_propertyret_unknowntarget;
    CustomObject* obj = getItem(target);
    if (obj != nullptr)
        retVal = obj->setMethodProperty(ppName, pState);
    return retVal;
}

int CustomObjectContainer::getMethodProperty_t(int64_t target, const char* ppName, void*& pState) const
{
    int retVal = sim_propertyret_unknowntarget;
    CustomObject* obj = getItem(target);
    if (obj != nullptr)
        retVal = obj->getMethodProperty(ppName, pState);
    return retVal;
}

int CustomObjectContainer::setMethodProperty_t(int64_t target, const char* ppName, const std::string& pState)
{
    int retVal = sim_propertyret_unknowntarget;
    CustomObject* obj = getItem(target);
    if (obj != nullptr)
        retVal = obj->setMethodProperty(ppName, pState);
    return retVal;
}

int CustomObjectContainer::getMethodProperty_t(int64_t target, const char* ppName, std::string& pState) const
{
    int retVal = sim_propertyret_unknowntarget;
    CustomObject* obj = getItem(target);
    if (obj != nullptr)
        retVal = obj->getMethodProperty(ppName, pState);
    return retVal;
}

int CustomObjectContainer::removeProperty_t(int64_t target, const char* ppName)
{
    int retVal = sim_propertyret_unknowntarget;
    CustomObject* obj = getItem(target);
    if (obj != nullptr)
        retVal = obj->removeProperty(ppName);
    return retVal;
}

int CustomObjectContainer::getPropertyName_t(int64_t target, int& index, std::string& pName, std::string& appartenance, int excludeFlags) const
{
    int retVal = sim_propertyret_unknowntarget;
    CustomObject* obj = getItem(target);
    if (obj != nullptr)
        retVal = obj->getPropertyName(index, pName, appartenance, excludeFlags);
    return retVal;
}

int CustomObjectContainer::getPropertyInfo_t(int64_t target, const char* ppName, int& info, std::string& infoTxt) const
{
    int retVal = sim_propertyret_unknowntarget;
    CustomObject* obj = getItem(target);
    if (obj != nullptr)
        retVal = obj->getPropertyInfo(ppName, info, infoTxt);
    return retVal;
}

int CustomObjectContainer::setPropertyInfo_t(int64_t target, const char* ppName, int info, const char* infoTxt)
{
    int retVal = sim_propertyret_unknowntarget;
    CustomObject* obj = getClass(target);
    if (obj != nullptr)
        retVal = obj->setPropertyInfo(ppName, info, infoTxt);
    else
    {
        obj = getObject(target);
        if (obj != nullptr)
            retVal = sim_propertyret_unavailable;
    }
    return retVal;
}
