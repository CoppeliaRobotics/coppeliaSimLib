#pragma once

#include <ser.h>
#include <sceneObject.h>
#include <array>

struct CMultiSIt
{
    std::multiset<float>::iterator itX;
    std::multiset<float>::iterator itY;
    std::multiset<float>::iterator itZ;
    std::multiset<float>::iterator itnX;
    std::multiset<float>::iterator itnY;
    std::multiset<float>::iterator itnZ;
};

struct CItemPointIts {
    std::array<CMultiSIt, 3> its;
};

class CMarker : public CSceneObject
{
  public:
    CMarker(int type = sim_markertype_points, unsigned char col[3] = nullptr, double size[3] = nullptr, int maxCnt = 0, int options = 0, float duplicateTol = 0.0f, const std::vector<float>* vertices = nullptr, const std::vector<int>* indices = nullptr, const std::vector<float>* normals = nullptr);

    virtual ~CMarker();

    // Following functions are inherited from CSceneObject
    void pushNakedGenesisEvents(CCbor* ev = nullptr) override;
    void pushDependencyDataEvents(CCbor* ev = nullptr) const override;
    CSceneObject* copyYourself() override;
    void removeSceneDependencies() override;
    void scaleObject(double scalingFactor) override;
    void serialize(CSer& ar) override;
    void simulationAboutToStart() override;
    void simulationEnded() override;
    void initializeInitialValues(bool simulationAlreadyRunning) override;
    void computeBoundingBox() override;
    std::string getObjectTypeInfoExtended() const override;
    int setBoolProperty(const char* pName, bool pState) override;
    int getBoolProperty(const char* pName, bool& pState) const override;
    int setIntProperty(const char* pName, int pState) override;
    int getIntProperty(const char* pName, int& pState) const override;
    int setLongProperty(const char* pName, int64_t pState) override;
    int getLongProperty(const char* pName, int64_t& pState) const override;
    int getHandleProperty(const char* pName, int64_t& pState) const override;
    int setFloatProperty(const char* pName, double pState) override;
    int getFloatProperty(const char* pName, double& pState) const override;
    int setStringProperty(const char* pName, const std::string& pState) override;
    int getStringProperty(const char* pName, std::string& pState) const override;
    int getBufferProperty(const char* pName, std::string& pState) const override;
    int getVector3Property(const char* pName, C3Vector& pState) const  override;
    int getMatrixProperty(const char* pName, CMatrix& pState) const  override;
    int setColorProperty(const char* pName, const float* pState) override;
    int getColorProperty(const char* pName, float* pState) const override;
    int getIntArrayProperty(const char* pName, std::vector<int>& pState) const override;
    int getLongArrayProperty(const char* pName, std::vector<int64_t>& pState) const override;
    int getFloatArrayProperty(const char* pName, std::vector<double>& pState) const override;
    int getPropertyName(int& index, std::string& pName, std::string& appartenance, int excludeFlags) const override;
    int getPropertyInfo(const char* pName, int& info, std::string& infoTxt) const override;

    int getMarkerOptions() const;
    int getMarkerType() const;
    std::string getMarkerTypeStr() const;

    void addItems(const std::vector<float>* pts, const std::vector<float>* quats, const std::vector<unsigned char>* rgbas, const std::vector<float>* sizes, bool transform = true, std::vector<int64_t>* newIds = nullptr);
    void remItems(int itemCnt, bool triggerEvent = true);
    void remItems(const std::vector<int64_t>* ids);

    int getData(const float** pts, const float** quats, const unsigned char** rgbas, const float** sizes, const float** vertices, int* vcnt, const int** indices, int* icnt, const float** normals) const;
    void display_extRenderer(CViewableBase* renderingObject, int displayAttrib);

  protected:
    void _addItems(const std::vector<float>* pts, const std::vector<float>* quats, const std::vector<unsigned char>* rgbas, const std::vector<float>* sizes, bool transform = true, std::vector<int64_t>* newIds = nullptr);
    void _updateMarkerEvent(bool incremental);
    void _initialize();
    void _rebuildMarkerBoundingBox();

    int _itemType;
    unsigned char _itemCol[4];
    double _itemSize[3];
    double _customItemExtentX[2];
    double _customItemExtentY[2];
    double _customItemExtentZ[2];
    int _itemMaxCnt;
    int _itemOptions;
    float _itemDuplicateTol;
    int _itemPointCnt; // 1, 2 (lines) or 3 (triangles)
    // For custom items:
    std::vector<float> _vertices;
    std::vector<int> _indices;
    std::vector<float> _normals; // per tri corner

    std::vector<float> _pts; // 3 * _itemPointCnt per item
    std::vector<float> _quats; // 4 per item (qx, qy, qz, qw) (or 0 with lines and triangles, pts and similar)
    std::vector<unsigned char> _rgba; // 4 * _itemPointCnt per item
    std::vector<float> _sizes; // 3 per item (or 0 with lines and triangles, pts and similar)
    std::vector<int64_t> _ids; // 1 item

    bool _sendFullEvent;
    int64_t _nextId;
    int _newItemsCnt;
    std::vector<int64_t> _remIds;

    // For bounding box calculation:
    std::multiset<float> _xs;
    std::multiset<float> _ys;
    std::multiset<float> _zs;
    std::unordered_map<int64_t, CItemPointIts> _itemIts;

#ifdef SIM_WITH_GUI
  public:
    void display(CViewableBase* renderingObject, int displayAttrib) override;
    void displayOverlay(CViewableBase* renderingObject, int displayAttrib);
    void drawItems(int displayAttrib, const double normalVectorForLinesAndPoints[3], bool overlay) const;
    void _drawPoints(int displayAttrib, const double normalVectorForLinesAndPoints[3]) const;
    void _drawLines(int displayAttrib, const double normalVectorForLinesAndPoints[3]) const;
    void _drawTubeLines(int displayAttrib, const double normalVectorForLinesAndPoints[3]) const;
    void _drawAxesPoints(int displayAttrib, const double normalVectorForLinesAndPoints[3]) const;
    void _drawTriangles(int displayAttrib, const double normalVectorForLinesAndPoints[3]) const;
    void _drawQuadPoints(int displayAttrib, const double normalVectorForLinesAndPoints[3]) const;
    void _drawDiscPoints(int displayAttrib, const double normalVectorForLinesAndPoints[3]) const;
    void _drawCubePoints(int displayAttrib, const double normalVectorForLinesAndPoints[3]) const;
    void _drawSpherePoints(int displayAttrib, const double normalVectorForLinesAndPoints[3]) const;
    void _drawCylinderPoints(int displayAttrib, const double normalVectorForLinesAndPoints[3]) const;
    void _drawCustomPoints(int displayAttrib, const double normalVectorForLinesAndPoints[3]) const;
#endif
};
