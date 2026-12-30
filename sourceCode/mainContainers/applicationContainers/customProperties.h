#pragma once

#include <obj.h>

#define SET_SUFFIX "_set_"
#define GET_SUFFIX "_get_"

class CCustomProperties
{
  public:
    CCustomProperties();
    virtual ~CCustomProperties();

    void setGroupProperty(const char* pName);
    int setBoolProperty(const char* pName, bool pState, bool& valueChange);
    int getBoolProperty(const char* pName, bool& pState) const;
    int setIntProperty(const char* pName, int pState, bool& valueChange);
    int getIntProperty(const char* pName, int& pState) const;
    int setLongProperty(const char* pName, int64_t pState, bool& valueChange);
    int getLongProperty(const char* pName, int64_t& pState) const;
    int setFloatProperty(const char* pName, double pState, bool& valueChange);
    int getFloatProperty(const char* pName, double& pState) const;
    int setHandleProperty(const char* pName, int64_t pState, bool& valueChange);
    int getHandleProperty(const char* pName, int64_t& pState) const;
    int setStringProperty(const char* pName, const std::string& pState, bool& valueChange);
    int getStringProperty(const char* pName, std::string& pState) const;
    int setTableProperty(const char* pName, const std::string& pState, bool& valueChange);
    int getTableProperty(const char* pName, std::string& pState) const;
    int setBufferProperty(const char* pName, const std::string& pState, bool& valueChange);
    int getBufferProperty(const char* pName, std::string& pState) const;
    int setVector3Property(const char* pName, const C3Vector& pState, bool& valueChange);
    int getVector3Property(const char* pName, C3Vector& pState) const;
    int setMatrixProperty(const char* pName, const CMatrix& pState, bool& valueChange);
    int getMatrixProperty(const char* pName, CMatrix& pState) const;
    int setQuaternionProperty(const char* pName, const CQuaternion& pState, bool& valueChange);
    int getQuaternionProperty(const char* pName, CQuaternion& pState) const;
    int setPoseProperty(const char* pName, const CPose& pState, bool& valueChange);
    int getPoseProperty(const char* pName, CPose& pState) const;
    int setColorProperty(const char* pName, const float* pState, bool& valueChange);
    int getColorProperty(const char* pName, float* pState) const;
    int setVectorProperty(const char* pName, const std::vector<double>& pState, bool& valueChange);
    int getVectorProperty(const char* pName, std::vector<double>& pState) const;
    int setFloatArrayProperty(const char* pName, const std::vector<double>& pState, bool& valueChange);
    int getFloatArrayProperty(const char* pName, std::vector<double>& pState) const;
    int setIntArrayProperty(const char* pName, const std::vector<int>& pState, bool& valueChange);
    int getIntArrayProperty(const char* pName, std::vector<int>& pState) const;
    int setLongArrayProperty(const char* pName, const std::vector<int64_t>& pState, bool& valueChange);
    int getLongArrayProperty(const char* pName, std::vector<int64_t>& pState) const;
    int setHandleArrayProperty(const char* pName, const std::vector<int64_t>& pState, bool& valueChange);
    int getHandleArrayProperty(const char* pName, std::vector<int64_t>& pState) const;
    int setStringArrayProperty(const char* pName, const std::vector<std::string>& pState, bool& valueChange);
    int getStringArrayProperty(const char* pName, std::vector<std::string>& pState) const;
    int setMethodProperty(const char* pName, const void* pState, bool& valueChange);
    int getMethodProperty(const char* pName, void*& pState) const;
    int setMethodProperty(const char* pName, const std::string& pState, bool& valueChange);
    int getMethodProperty(const char* pName, std::string& pState) const;

    int removeProperty(const char* pName);
    int getPropertyName(int& index, std::string& pName, std::string& appartenance, int excludeFlags) const;
    int getPropertyInfo(const char* pName, int& info, std::string& infoTxt) const;
    int setPropertyInfo(const char* pName, int info, const char* infoTxt);

    void copyFromExceptMethods(const CCustomProperties* source);

    bool saveToFile(const char* filename) const;
    bool loadFromFile(const char* filename);

    std::string serialize() const;
    bool deserialize(const std::string& data);

    void clear();
    size_t getPropertyCount() const;
    void getAllPropertyData(std::vector<std::string>& names, std::vector<std::string>& data) const;
    void setAllPropertyData(const std::vector<std::string>& names, const std::vector<std::string>& data);
    bool hasTypedProperty(const char* pName, int propType) const;

  protected:
    // Layout of value buffer:
    //   [0..3]   int32: property type
    //   [4..7]   int32: property info/flags
    //   [8..11]  int32: length of info text (N)
    //   [12..12+N-1]: info text bytes
    //   [12+N..]: property data bytes

    std::map<std::string, std::string> _properties;

    static std::string _packHeader(int propType, int propInfo, const std::string& infoTxt);
    static bool _unpackHeader(const std::string& buffer, int& propType, int& propInfo, std::string& infoTxt, size_t& dataOffset);

    static void _writeInt32(std::string& buf, size_t offset, int32_t val);
    static int32_t _readInt32(const std::string& buf, size_t offset);

    static std::string _packProperty(int propType, int propInfo, const std::string& infoTxt, const char* data, size_t dataLen);

    bool _findProperty(const char* pName, int& propType, int& propInfo, std::string& infoTxt, const char*& dataPtr, size_t& dataLen) const;
    bool _hasProperty(const char* pName) const;

    void _setPropertyRaw(const char* pName, int propType, int propInfo, const std::string& infoTxt, const char* data, size_t dataLen);
    bool _updatePropertyData(const char* pName, const char* data, size_t dataLen);

    void _checkNeedForPropertyGroup(const char* pName);
};
