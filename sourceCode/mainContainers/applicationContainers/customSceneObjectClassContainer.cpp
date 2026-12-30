#include <customSceneObjectClassContainer.h>
#include <app.h>

CustomSceneObjectClassContainer::CustomSceneObjectClassContainer()
{
}

CustomSceneObjectClassContainer::~CustomSceneObjectClassContainer()
{
    clear();
}

int CustomSceneObjectClassContainer::makeObject(int classHandle)
{
    CSceneObject* classObj = getClass(classHandle);
    CSceneObject* obj = classObj->copyYourself();
    obj->setMetaInfo(classObj->getMetaInfo().c_str());
    obj->setIsClass(false);
    int retVal = App::scene->sceneObjects->addObjectToScene(obj, false, true);
    return retVal;
}

int CustomSceneObjectClassContainer::makeClass(CSceneObject* obj, const char* typeString)
{
    int retVal = -1;
    if (getClass(typeString) == nullptr)
    {
        CSceneObject* copy = obj->copyYourself();
        copy->setIsClass(true);
        copy->setMetaInfo(obj->getMetaInfo().c_str());
        std::string orig = obj->getOriginalObjectTypeStr();
        copy->setObjectTypeStr(typeString);
        copy->setOriginalObjectTypeStr(orig.c_str());
        copy->enableCustomizationPart();
        retVal = sim_object_sceneobjectclassstart;
        while (getClass(retVal) != nullptr)
            retVal++;
        copy->setObjectHandle(retVal);
        _customClasses.insert({typeString, copy});
        /*
        copy->setStringProperty("name", className);
        copy->setPropertyInfo("name", sim_propertyinfo_notwritable | sim_propertyinfo_constant | sim_propertyinfo_modelhashexclude, "");
        copy->setBoolProperty("customClass", true);
        copy->setPropertyInfo("customClass", sim_propertyinfo_notwritable | sim_propertyinfo_constant | sim_propertyinfo_modelhashexclude, "");
        */
        _notifyClassListChanged();
    }
    return retVal;
}

bool CustomSceneObjectClassContainer::removeClass(const char* typeString)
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

bool CustomSceneObjectClassContainer::removeClass(int classHandle)
{
    bool retVal = false;
    for (auto it = _customClasses.begin(); it != _customClasses.end(); ++it)
    {
        if (it->second->getObjectHandle() == classHandle)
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

void CustomSceneObjectClassContainer::clear()
{
    for (auto it = _customClasses.begin(); it != _customClasses.end(); ++it)
        delete it->second;
    _customClasses.clear();
}

CSceneObject* CustomSceneObjectClassContainer::getClass(int classHandle) const
{
    CSceneObject* retVal = nullptr;
    for (auto it = _customClasses.begin(); it != _customClasses.end(); ++it)
    {
        if (it->second->getObjectHandle() == classHandle)
        {
            retVal = it->second;
            break;
        }
    }
    return retVal;
}

CSceneObject* CustomSceneObjectClassContainer::getClass(const char* typeString) const
{
    CSceneObject* retVal = nullptr;
    auto it = _customClasses.find(typeString);
    if (it != _customClasses.end())
        retVal = it->second;
    return retVal;
}

void CustomSceneObjectClassContainer::getAllClassHandles(std::vector<int64_t>& classes) const
{
    classes.clear();
    for (auto it = _customClasses.begin(); it != _customClasses.end(); ++it)
        classes.push_back(it->second->getObjectHandle());
}

void CustomSceneObjectClassContainer::_notifyClassListChanged() const
{
    if ((App::scenes != nullptr) && App::scenes->getEventsEnabled())
    {
        std::vector<int64_t> customClassList;
        getAllClassHandles(customClassList);
        CCbor* ev = App::scenes->createObjectChangedEvent(sim_handle_app, nullptr, true);
        ev->appendKeyHandleArray(prop(PropApp::customSceneObjectClasses).name, customClassList.data(), customClassList.size());
        App::scenes->pushEvent();
    }
}

int CustomSceneObjectClassContainer::setBoolProperty_t(int64_t target, const char* ppName, bool pState)
{
    int retVal = sim_propertyret_unknowntarget;
    CSceneObject* obj = getClass(target);
    if (obj != nullptr)
        retVal = obj->setBoolProperty(ppName, pState);
    return retVal;
}

int CustomSceneObjectClassContainer::getBoolProperty_t(int64_t target, const char* ppName, bool& pState) const
{
    int retVal = sim_propertyret_unknowntarget;
    CSceneObject* obj = getClass(target);
    if (obj != nullptr)
        retVal = obj->getBoolProperty(ppName, pState);
    return retVal;
}

int CustomSceneObjectClassContainer::setIntProperty_t(int64_t target, const char* ppName, int pState)
{
    int retVal = sim_propertyret_unknowntarget;
    CSceneObject* obj = getClass(target);
    if (obj != nullptr)
        retVal = obj->setIntProperty(ppName, pState);
    return retVal;
}

int CustomSceneObjectClassContainer::getIntProperty_t(int64_t target, const char* ppName, int& pState) const
{
    int retVal = sim_propertyret_unknowntarget;
    CSceneObject* obj = getClass(target);
    if (obj != nullptr)
        retVal = obj->getIntProperty(ppName, pState);
    return retVal;
}

int CustomSceneObjectClassContainer::setLongProperty_t(int64_t target, const char* ppName, int64_t pState)
{
    int retVal = sim_propertyret_unknowntarget;
    CSceneObject* obj = getClass(target);
    if (obj != nullptr)
        retVal = obj->setLongProperty(ppName, pState);
    return retVal;
}

int CustomSceneObjectClassContainer::getLongProperty_t(int64_t target, const char* ppName, int64_t& pState) const
{
    int retVal = sim_propertyret_unknowntarget;
    CSceneObject* obj = getClass(target);
    if (obj != nullptr)
        retVal = obj->getLongProperty(ppName, pState);
    return retVal;
}

int CustomSceneObjectClassContainer::setHandleProperty_t(int64_t target, const char* ppName, int64_t pState)
{
    int retVal = sim_propertyret_unknowntarget;
    CSceneObject* obj = getClass(target);
    if (obj != nullptr)
        retVal = obj->setHandleProperty(ppName, pState);
    return retVal;
}

int CustomSceneObjectClassContainer::getHandleProperty_t(int64_t target, const char* ppName, int64_t& pState) const
{
    int retVal = sim_propertyret_unknowntarget;
    CSceneObject* obj = getClass(target);
    if (obj != nullptr)
        retVal = obj->getHandleProperty(ppName, pState);
    return retVal;
}

int CustomSceneObjectClassContainer::setFloatProperty_t(int64_t target, const char* ppName, double pState)
{
    int retVal = sim_propertyret_unknowntarget;
    CSceneObject* obj = getClass(target);
    if (obj != nullptr)
        retVal = obj->setFloatProperty(ppName, pState);
    return retVal;
}

int CustomSceneObjectClassContainer::getFloatProperty_t(int64_t target, const char* ppName, double& pState) const
{
    int retVal = sim_propertyret_unknowntarget;
    CSceneObject* obj = getClass(target);
    if (obj != nullptr)
        retVal = obj->getFloatProperty(ppName, pState);
    return retVal;
}

int CustomSceneObjectClassContainer::setStringProperty_t(int64_t target, const char* ppName, const std::string& pState)
{
    int retVal = sim_propertyret_unknowntarget;
    CSceneObject* obj = getClass(target);
    if (obj != nullptr)
        retVal = obj->setStringProperty(ppName, pState);
    return retVal;
}

int CustomSceneObjectClassContainer::getStringProperty_t(int64_t target, const char* ppName, std::string& pState) const
{
    int retVal = sim_propertyret_unknowntarget;
    CSceneObject* obj = getClass(target);
    if (obj != nullptr)
        retVal = obj->getStringProperty(ppName, pState);
    return retVal;
}

int CustomSceneObjectClassContainer::setTableProperty_t(int64_t target, const char* ppName, const std::string& pState)
{
    int retVal = sim_propertyret_unknowntarget;
    CSceneObject* obj = getClass(target);
    if (obj != nullptr)
        retVal = obj->setTableProperty(ppName, pState);
    return retVal;
}

int CustomSceneObjectClassContainer::getTableProperty_t(int64_t target, const char* ppName, std::string& pState) const
{
    int retVal = sim_propertyret_unknowntarget;
    CSceneObject* obj = getClass(target);
    if (obj != nullptr)
        retVal = obj->getTableProperty(ppName, pState);
    return retVal;
}

int CustomSceneObjectClassContainer::setBufferProperty_t(int64_t target, const char* ppName, const std::string& pState)
{
    int retVal = sim_propertyret_unknowntarget;
    CSceneObject* obj = getClass(target);
    if (obj != nullptr)
        retVal = obj->setBufferProperty(ppName, pState);
    return retVal;
}

int CustomSceneObjectClassContainer::getBufferProperty_t(int64_t target, const char* ppName, std::string& pState) const
{
    int retVal = sim_propertyret_unknowntarget;
    CSceneObject* obj = getClass(target);
    if (obj != nullptr)
        retVal = obj->getBufferProperty(ppName, pState);
    return retVal;
}

int CustomSceneObjectClassContainer::setVector3Property_t(int64_t target, const char* ppName, const C3Vector& pState)
{
    int retVal = sim_propertyret_unknowntarget;
    CSceneObject* obj = getClass(target);
    if (obj != nullptr)
        retVal = obj->setVector3Property(ppName, pState);
    return retVal;
}

int CustomSceneObjectClassContainer::getVector3Property_t(int64_t target, const char* ppName, C3Vector& pState) const
{
    int retVal = sim_propertyret_unknowntarget;
    CSceneObject* obj = getClass(target);
    if (obj != nullptr)
        retVal = obj->getVector3Property(ppName, pState);
    return retVal;
}

int CustomSceneObjectClassContainer::setMatrixProperty_t(int64_t target, const char* ppName, const CMatrix& pState)
{
    int retVal = sim_propertyret_unknowntarget;
    CSceneObject* obj = getClass(target);
    if (obj != nullptr)
        retVal = obj->setMatrixProperty(ppName, pState);
    return retVal;
}

int CustomSceneObjectClassContainer::getMatrixProperty_t(int64_t target, const char* ppName, CMatrix& pState) const
{
    int retVal = sim_propertyret_unknowntarget;
    CSceneObject* obj = getClass(target);
    if (obj != nullptr)
        retVal = obj->getMatrixProperty(ppName, pState);
    return retVal;
}

int CustomSceneObjectClassContainer::setQuaternionProperty_t(int64_t target, const char* ppName, const CQuaternion& pState)
{
    int retVal = sim_propertyret_unknowntarget;
    CSceneObject* obj = getClass(target);
    if (obj != nullptr)
        retVal = obj->setQuaternionProperty(ppName, pState);
    return retVal;
}

int CustomSceneObjectClassContainer::getQuaternionProperty_t(int64_t target, const char* ppName, CQuaternion& pState) const
{
    int retVal = sim_propertyret_unknowntarget;
    CSceneObject* obj = getClass(target);
    if (obj != nullptr)
        retVal = obj->getQuaternionProperty(ppName, pState);
    return retVal;
}

int CustomSceneObjectClassContainer::setPoseProperty_t(int64_t target, const char* ppName, const CPose& pState)
{
    int retVal = sim_propertyret_unknowntarget;
    CSceneObject* obj = getClass(target);
    if (obj != nullptr)
        retVal = obj->setPoseProperty(ppName, pState);
    return retVal;
}

int CustomSceneObjectClassContainer::getPoseProperty_t(int64_t target, const char* ppName, CPose& pState) const
{
    int retVal = sim_propertyret_unknowntarget;
    CSceneObject* obj = getClass(target);
    if (obj != nullptr)
        retVal = obj->getPoseProperty(ppName, pState);
    return retVal;
}

int CustomSceneObjectClassContainer::setColorProperty_t(int64_t target, const char* ppName, const float* pState)
{
    int retVal = sim_propertyret_unknowntarget;
    CSceneObject* obj = getClass(target);
    if (obj != nullptr)
        retVal = obj->setColorProperty(ppName, pState);
    return retVal;
}

int CustomSceneObjectClassContainer::getColorProperty_t(int64_t target, const char* ppName, float* pState) const
{
    int retVal = sim_propertyret_unknowntarget;
    CSceneObject* obj = getClass(target);
    if (obj != nullptr)
        retVal = obj->getColorProperty(ppName, pState);
    return retVal;
}

int CustomSceneObjectClassContainer::setVectorProperty_t(int64_t target, const char* ppName, const std::vector<double>& pState)
{
    int retVal = sim_propertyret_unknowntarget;
    CSceneObject* obj = getClass(target);
    if (obj != nullptr)
        retVal = obj->setVectorProperty(ppName, pState);
    return retVal;
}

int CustomSceneObjectClassContainer::getVectorProperty_t(int64_t target, const char* ppName, std::vector<double>& pState) const
{
    int retVal = sim_propertyret_unknowntarget;
    CSceneObject* obj = getClass(target);
    if (obj != nullptr)
        retVal = obj->getVectorProperty(ppName, pState);
    return retVal;
}

int CustomSceneObjectClassContainer::setFloatArrayProperty_t(int64_t target, const char* ppName, const std::vector<double>& pState)
{
    int retVal = sim_propertyret_unknowntarget;
    CSceneObject* obj = getClass(target);
    if (obj != nullptr)
        retVal = obj->setFloatArrayProperty(ppName, pState);
    return retVal;
}

int CustomSceneObjectClassContainer::getFloatArrayProperty_t(int64_t target, const char* ppName, std::vector<double>& pState) const
{
    int retVal = sim_propertyret_unknowntarget;
    CSceneObject* obj = getClass(target);
    if (obj != nullptr)
        retVal = obj->getFloatArrayProperty(ppName, pState);
    return retVal;
}

int CustomSceneObjectClassContainer::setIntArrayProperty_t(int64_t target, const char* ppName, const std::vector<int>& pState)
{
    int retVal = sim_propertyret_unknowntarget;
    CSceneObject* obj = getClass(target);
    if (obj != nullptr)
        retVal = obj->setIntArrayProperty(ppName, pState);
    return retVal;
}

int CustomSceneObjectClassContainer::getIntArrayProperty_t(int64_t target, const char* ppName, std::vector<int>& pState) const
{
    int retVal = sim_propertyret_unknowntarget;
    CSceneObject* obj = getClass(target);
    if (obj != nullptr)
        retVal = obj->getIntArrayProperty(ppName, pState);
    return retVal;
}

int CustomSceneObjectClassContainer::setLongArrayProperty_t(int64_t target, const char* ppName, const std::vector<int64_t>& pState)
{
    int retVal = sim_propertyret_unknowntarget;
    CSceneObject* obj = getClass(target);
    if (obj != nullptr)
        retVal = obj->setLongArrayProperty(ppName, pState);
    return retVal;
}

int CustomSceneObjectClassContainer::getLongArrayProperty_t(int64_t target, const char* ppName, std::vector<int64_t>& pState) const
{
    int retVal = sim_propertyret_unknowntarget;
    CSceneObject* obj = getClass(target);
    if (obj != nullptr)
        retVal = obj->getLongArrayProperty(ppName, pState);
    return retVal;
}

int CustomSceneObjectClassContainer::setHandleArrayProperty_t(int64_t target, const char* ppName, const std::vector<int64_t>& pState)
{
    int retVal = sim_propertyret_unknowntarget;
    CSceneObject* obj = getClass(target);
    if (obj != nullptr)
        retVal = obj->setHandleArrayProperty(ppName, pState);
    return retVal;
}

int CustomSceneObjectClassContainer::getHandleArrayProperty_t(int64_t target, const char* ppName, std::vector<int64_t>& pState) const
{
    int retVal = sim_propertyret_unknowntarget;
    CSceneObject* obj = getClass(target);
    if (obj != nullptr)
        retVal = obj->getHandleArrayProperty(ppName, pState);
    return retVal;
}

int CustomSceneObjectClassContainer::setStringArrayProperty_t(int64_t target, const char* ppName, const std::vector<std::string>& pState)
{
    int retVal = sim_propertyret_unknowntarget;
    CSceneObject* obj = getClass(target);
    if (obj != nullptr)
        retVal = obj->setStringArrayProperty(ppName, pState);
    return retVal;
}

int CustomSceneObjectClassContainer::getStringArrayProperty_t(int64_t target, const char* ppName, std::vector<std::string>& pState) const
{
    int retVal = sim_propertyret_unknowntarget;
    CSceneObject* obj = getClass(target);
    if (obj != nullptr)
        retVal = obj->getStringArrayProperty(ppName, pState);
    return retVal;
}

int CustomSceneObjectClassContainer::setMethodProperty_t(int64_t target, const char* ppName, const void* pState)
{
    int retVal = sim_propertyret_unknowntarget;
    CSceneObject* obj = getClass(target);
    if (obj != nullptr)
        retVal = obj->setMethodProperty(ppName, pState);
    return retVal;
}

int CustomSceneObjectClassContainer::getMethodProperty_t(int64_t target, const char* ppName, void*& pState) const
{
    int retVal = sim_propertyret_unknowntarget;
    CSceneObject* obj = getClass(target);
    if (obj != nullptr)
        retVal = obj->getMethodProperty(ppName, pState);
    return retVal;
}

int CustomSceneObjectClassContainer::setMethodProperty_t(int64_t target, const char* ppName, const std::string& pState)
{
    int retVal = sim_propertyret_unknowntarget;
    CSceneObject* obj = getClass(target);
    if (obj != nullptr)
        retVal = obj->setMethodProperty(ppName, pState);
    return retVal;
}

int CustomSceneObjectClassContainer::getMethodProperty_t(int64_t target, const char* ppName, std::string& pState) const
{
    int retVal = sim_propertyret_unknowntarget;
    CSceneObject* obj = getClass(target);
    if (obj != nullptr)
        retVal = obj->getMethodProperty(ppName, pState);
    return retVal;
}

int CustomSceneObjectClassContainer::removeProperty_t(int64_t target, const char* ppName)
{
    int retVal = sim_propertyret_unknowntarget;
    CSceneObject* obj = getClass(target);
    if (obj != nullptr)
        retVal = obj->removeProperty(ppName);
    return retVal;
}

int CustomSceneObjectClassContainer::getPropertyName_t(int64_t target, int& index, std::string& pName, std::string& appartenance, int excludeFlags) const
{
    int retVal = sim_propertyret_unknowntarget;
    CSceneObject* obj = getClass(target);
    if (obj != nullptr)
        retVal = obj->getPropertyName(index, pName, appartenance, excludeFlags);
    return retVal;
}

int CustomSceneObjectClassContainer::getPropertyInfo_t(int64_t target, const char* ppName, int& info, std::string& infoTxt) const
{
    int retVal = sim_propertyret_unknowntarget;
    CSceneObject* obj = getClass(target);
    if (obj != nullptr)
        retVal = obj->getPropertyInfo(ppName, info, infoTxt);
    return retVal;
}

int CustomSceneObjectClassContainer::setPropertyInfo_t(int64_t target, const char* ppName, int info, const char* infoTxt)
{
    int retVal = sim_propertyret_unknowntarget;
    CSceneObject* obj = getClass(target);
    if (obj != nullptr)
        retVal = obj->setPropertyInfo(ppName, info, infoTxt);
    return retVal;
}
