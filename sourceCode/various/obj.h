#pragma once

#include <simLib/simConst.h>
#include <simLib/simTypes.h>
#include <string>
#include <vector>
#include <map>
#include <simMath/3Vector.h>
#include <simMath/4Vector.h>
#include <QJsonDocument>
#include <QJsonObject>
#include <propertiesAndMethods.h>
#include <cbor.h>

static std::vector<std::pair<int, std::string>> propertyTypes = {
    {sim_propertytype_bool, proptypetag_bool},
    {sim_propertytype_int, proptypetag_int},
    {sim_propertytype_float, proptypetag_float},
    {sim_propertytype_string, proptypetag_string},
    {sim_propertytype_intarray2, proptypetag_intarray2},
    {sim_propertytype_long, proptypetag_long},
    {sim_propertytype_vector3, proptypetag_vector3},
    {sim_propertytype_quaternion, proptypetag_quaternion},
    {sim_propertytype_pose, proptypetag_pose},
    {sim_propertytype_color, proptypetag_color},
    {sim_propertytype_floatarray, proptypetag_floatarray},
    {sim_propertytype_intarray, proptypetag_intarray},
    {sim_propertytype_table, proptypetag_table},
    {sim_propertytype_matrix, proptypetag_matrix},
    {sim_propertytype_null, proptypetag_null},
    {sim_propertytype_array, proptypetag_array},
    {sim_propertytype_map, proptypetag_map},
    {sim_propertytype_handle, proptypetag_handle},
    {sim_propertytype_handlearray, proptypetag_handlearray},
    {sim_propertytype_longarray, proptypetag_longarray},
    {sim_propertytype_stringarray, proptypetag_stringarray},
    {sim_propertytype_enum, proptypetag_enum},
    {sim_propertytype_group, proptypetag_group},
    {sim_propertytype_color3, proptypetag_color3},
    {sim_propertytype_vector, proptypetag_vector},

    {sim_propertytype_buffer, proptypetag_buffer}, // keep always at the end
};

static std::map<int, std::string> propertyStrings = {
    {sim_propertytype_bool, proptypetag_bool},
    {sim_propertytype_int, proptypetag_int},
    {sim_propertytype_float, proptypetag_float},
    {sim_propertytype_string, proptypetag_string},
    {sim_propertytype_intarray2, proptypetag_intarray2},
    {sim_propertytype_long, proptypetag_long},
    {sim_propertytype_vector3, proptypetag_vector3},
    {sim_propertytype_quaternion, proptypetag_quaternion},
    {sim_propertytype_pose, proptypetag_pose},
    {sim_propertytype_color, proptypetag_color},
    {sim_propertytype_floatarray, proptypetag_floatarray},
    {sim_propertytype_intarray, proptypetag_intarray},
    {sim_propertytype_table, proptypetag_table},
    {sim_propertytype_matrix, proptypetag_matrix},
    {sim_propertytype_null, proptypetag_null},
    {sim_propertytype_array, proptypetag_array},
    {sim_propertytype_map, proptypetag_map},
    {sim_propertytype_handle, proptypetag_handle},
    {sim_propertytype_handlearray, proptypetag_handlearray},
    {sim_propertytype_longarray, proptypetag_longarray},
    {sim_propertytype_stringarray, proptypetag_stringarray},
    {sim_propertytype_enum, proptypetag_enum},
    {sim_propertytype_group, proptypetag_group},
    {sim_propertytype_color3, proptypetag_color3},
    {sim_propertytype_vector, proptypetag_vector},

    {sim_propertytype_buffer, proptypetag_buffer},
};

class Obj
{
  public:
    Obj();
    Obj(int64_t objectHandle, const char* objectTypeStr, const char* metaInfo);
    virtual ~Obj();

    virtual void pushNakedGenesisEvents(CCbor* ev = nullptr);
    virtual void pushDependencyDataEvents(CCbor* ev = nullptr) const;

    void copyYourselfInto(Obj* it) const;
    int64_t getObjectHandle() const;
    void setOriginalObjectTypeStr(const char* originalObjectTypeStr);
    std::string getOriginalObjectTypeStr() const;
    void setObjectTypeStr(const char* objectTypeStr);
    std::string getObjectTypeStr() const;
    void setMetaInfo(const char* info);
    void setMetaInfo(const std::vector<std::string>& superClass, const std::vector<std::string>& nameSpaces);
    std::string getMetaInfo() const;
    void setIsClass(bool isClass);
    bool isClass() const;
    bool isSceneObject() const;

    virtual int setBoolProperty(const char* pName, bool pState) { return sim_propertyret_unknownproperty; }
    virtual int getBoolProperty(const char* pName, bool& pState) const;
    virtual int setIntProperty(const char* pName, int pState) { return sim_propertyret_unknownproperty; }
    virtual int getIntProperty(const char* pName, int& pState) const { return sim_propertyret_unknownproperty; }
    virtual int setLongProperty(const char* pName, int64_t pState);
    virtual int getLongProperty(const char* pName, int64_t& pState) const;
    virtual int setFloatProperty(const char* pName, double pState) { return sim_propertyret_unknownproperty; }
    virtual int getFloatProperty(const char* pName, double& pState) const { return sim_propertyret_unknownproperty; }
    virtual int setHandleProperty(const char* pName, int64_t pState) { return sim_propertyret_unknownproperty; }
    virtual int getHandleProperty(const char* pName, int64_t& pState) const { return sim_propertyret_unknownproperty; }
    virtual int setStringProperty(const char* pName, const std::string& pState) { return sim_propertyret_unknownproperty; }
    virtual int getStringProperty(const char* pName, std::string& pState) const;
    virtual int setTableProperty(const char* pName, const std::string& pState) { return sim_propertyret_unknownproperty; }
    virtual int getTableProperty(const char* pName, std::string& pState) const { return sim_propertyret_unknownproperty; }
    virtual int setBufferProperty(const char* pName, const std::string& pState) { return sim_propertyret_unknownproperty; }
    virtual int getBufferProperty(const char* pName, std::string& pState) const { return sim_propertyret_unknownproperty; }
    virtual int setVector3Property(const char* pName, const C3Vector& pState) { return sim_propertyret_unknownproperty; }
    virtual int getVector3Property(const char* pName, C3Vector& pState) const { return sim_propertyret_unknownproperty; }
    virtual int setMatrixProperty(const char* pName, const CMatrix& pState) { return sim_propertyret_unknownproperty; }
    virtual int getMatrixProperty(const char* pName, CMatrix& pState) const { return sim_propertyret_unknownproperty; }
    virtual int setQuaternionProperty(const char* pName, const CQuaternion& pState) { return sim_propertyret_unknownproperty; }
    virtual int getQuaternionProperty(const char* pName, CQuaternion& pState) const { return sim_propertyret_unknownproperty; }
    virtual int setPoseProperty(const char* pName, const CPose& pState) { return sim_propertyret_unknownproperty; }
    virtual int getPoseProperty(const char* pName, CPose& pState) const { return sim_propertyret_unknownproperty; }
    virtual int setColorProperty(const char* pName, const float* pState) { return sim_propertyret_unknownproperty; }
    virtual int getColorProperty(const char* pName, float* pState) const { return sim_propertyret_unknownproperty; }
    virtual int setVectorProperty(const char* pName, const std::vector<double>& pState) { return sim_propertyret_unknownproperty; }
    virtual int getVectorProperty(const char* pName, std::vector<double>& pState) const { return sim_propertyret_unknownproperty; }
    virtual int setFloatArrayProperty(const char* pName, const std::vector<double>& pState) { return sim_propertyret_unknownproperty; }
    virtual int getFloatArrayProperty(const char* pName, std::vector<double>& pState) const { return sim_propertyret_unknownproperty; }
    virtual int setIntArrayProperty(const char* pName, const std::vector<int>& pState) { return sim_propertyret_unknownproperty; }
    virtual int getIntArrayProperty(const char* pName, std::vector<int>& pState) const { return sim_propertyret_unknownproperty; }
    virtual int setLongArrayProperty(const char* pName, const std::vector<int64_t>& pState) { return sim_propertyret_unknownproperty; }
    virtual int getLongArrayProperty(const char* pName, std::vector<int64_t>& pState) const { return sim_propertyret_unknownproperty; }
    virtual int setHandleArrayProperty(const char* pName, const std::vector<int64_t>& pState) { return sim_propertyret_unknownproperty; }
    virtual int getHandleArrayProperty(const char* pName, std::vector<int64_t>& pState) const { return sim_propertyret_unknownproperty; }
    virtual int setStringArrayProperty(const char* pName, const std::vector<std::string>& pState) { return sim_propertyret_unknownproperty; }
    virtual int getStringArrayProperty(const char* pName, std::vector<std::string>& pState) const;
    virtual int setMethodProperty(const char* pName, const void* pState) { return sim_propertyret_unknownproperty; }
    virtual int getMethodProperty(const char* pName, void*& pState) const  { return sim_propertyret_unknownproperty; }
    virtual int setMethodProperty(const char* pName, const std::string& pState)  { return sim_propertyret_unknownproperty; }
    virtual int getMethodProperty(const char* pName, std::string& pState) const  { return sim_propertyret_unknownproperty; }

    virtual int removeProperty(const char* pName) { return sim_propertyret_unknownproperty; }
    virtual int getPropertyName(int& index, std::string& pName, std::string& appartenance, int excludeFlags) const;
    virtual int getPropertyInfo(const char* pName, int& info, std::string& infoTxt) const;
    virtual int setPropertyInfo(const char* pName, int info, const char* infoTxt) { return sim_propertyret_unknownproperty; };

  protected:
    int64_t _objectHandle;
    std::string _objectTypeStr;
    std::vector<std::string> _superClass;
    std::vector<std::string> _nameSpaces;
    std::string _originalObjectTypeStr;
    bool _isClass;
    bool _isSceneObject;
};
