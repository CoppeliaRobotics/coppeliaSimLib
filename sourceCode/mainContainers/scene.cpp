#include <scene.h>
#include <mesh.h>
#include <utils.h>
#include <tt.h>
#include <app.h>
#include <simFlavor.h>
#include <interfaceStackBool.h>
#include <interfaceStackNumber.h>
#include <interfaceStackInteger.h>
#include <interfaceStackString.h>
#include <interfaceStackTable.h>
#include <interfaceStackMatrix.h>
#include <interfaceStackHandle.h>
#include <interfaceStackQuaternion.h>
#include <interfaceStackPose.h>
#include <interfaceStackColor.h>
#include <interfaceStackHandleArray.h>
#ifdef SIM_WITH_GUI
#include <guiApp.h>
#endif

static std::string OBJECT_TYPE = "scene";

std::vector<SLoadOperationIssue> CScene::_loadOperationIssues;
#ifdef USE_INT64_HANDLES
std::vector<bool> CScene::oldHandles(SIM_OLDIDEND_MESH, false);
std::map<int, S_UID> CScene::uidFromOldHandle;
std::map<UID, S_OID> CScene::oldHandleFromUid;
int CScene::_nextOldSerializationHandle_object = SIM_OLDIDSTART_SCENEOBJECT + 5000;
int CScene::_nextOldSerializationHandle_collection = SIM_OLDIDSTART_COLLECTION + 5000;
int CScene::_nextOldSerializationHandle_script = SIM_OLDIDSTART_LUASCRIPT + 5000;
int CScene::_nextOldSerializationHandle_texture = SIM_OLDIDSTART_TEXTURE + 5000;
int CScene::_nextOldSerializationHandle_mesh = SIM_OLDUIDSTART + 5000;
std::map<UID, S_OID> CScene::oldSerializationHandleFromUid;
#endif
CScene::CScene()
{
    _objectHandle = sim_handle_scene;
    _objectTypeStr = OBJECT_TYPE;
    setMetaInfo("superClass: object; nameSpaces: customData, signal");
    collections = nullptr;
    distances_old = nullptr;
    collisions_old = nullptr;
    ikGroups_old = nullptr;
    sceneObjects = nullptr;
    customObjects = nullptr;
    commTubeContainer_old = nullptr;
    dynamics = nullptr;
    undoBufferContainer = nullptr;
    outsideCommandQueue_old = nullptr;
    buttonBlockContainer_old = nullptr;
    environment = nullptr;
    pages = nullptr;
    mainSettings_old = nullptr;
    pathPlanning_old = nullptr;
    textures = nullptr;
    simulation = nullptr;
    customSceneData_old = nullptr;
    cacheData = nullptr;
    drawingCont_old = nullptr;
    pointCloudCont_old = nullptr;
    ghostObjectCont_old = nullptr;
    bannerCont_old = nullptr;
}

CScene::~CScene()
{
}

void CScene::removeScene_oldIk()
{
    App::scenes->pluginContainer->oldIkPlugin_emptyEnvironment();
    sceneObjects->remove_oldIk();
    ikGroups_old->remove_oldIk();
}

void CScene::initializeScene()
{
    customSceneData_volatile.setItemsAreVolatile();
    undoBufferContainer = new CUndoBufferCont();
    outsideCommandQueue_old = new COutsideCommandQueue();
    buttonBlockContainer_old = new CButtonBlockContainer(true);
    simulation = new CSimulation();
    textures = new CTextureContainer();
    ikGroups_old = new CIkGroupContainer();
    collections = new CCollectionContainer();
    distances_old = new CDistanceObjectContainer_old();
    collisions_old = new CCollisionObjectContainer_old();
    sceneObjects = new CSceneObjectContainer();
    customObjects = new CustomObjectContainer(sim_handle_scene);
    pathPlanning_old = new CRegisteredPathPlanningTasks();
    environment = new CEnvironment();
    pages = new CPageContainer();
    mainSettings_old = new CMainSettings();
    customSceneData_old = new CCustomData_old();
    cacheData = new CCacheCont();
    drawingCont_old = new CDrawingContainer();
    pointCloudCont_old = new CPointCloudContainer_old();
    ghostObjectCont_old = new CGhostObjectContainer();
    bannerCont_old = new CBannerContainer();
    dynamics = new CDynamicsContainer();
    commTubeContainer_old = new CCommTubeContainer();
    customObjects->init();
}

void CScene::clearScene(bool notCalledFromUndoFunction)
{
#ifdef SIM_WITH_GUI
    if (GuiApp::mainWindow != nullptr)
        GuiApp::mainWindow->codeEditorContainer->sceneClosed(environment->getSceneUniqueID());
#endif

    if (notCalledFromUndoFunction)
        undoBufferContainer->emptySceneProcedure();
    environment->setSceneIsClosingFlag(true);
    customObjects->clear();
    sceneObjects->eraseAllObjects(true);
    collections->removeAllCollections();
    collections->setUpDefaultValues();
    ikGroups_old->removeAllIkGroups();
    distances_old->removeAllDistanceObjects();
    distances_old->setUpDefaultValues();
    collisions_old->removeAllCollisionObjects();
    collisions_old->setUpDefaultValues();
    pathPlanning_old->removeAllTasks();

    simulation->setUpDefaultValues();
    if (buttonBlockContainer_old != nullptr)
        buttonBlockContainer_old->removeAllBlocks(false);
    environment->setUpDefaultValues();
    pages->emptySceneProcedure();

    simulation->setUpDefaultValues();
    pages->emptySceneProcedure();

    customSceneData.setData(nullptr, nullptr, 0, true);
    customSceneData_volatile.setData(nullptr, nullptr, 0, true);
    customSceneData_old->removeAllData();
    if (notCalledFromUndoFunction)
        mainSettings_old->setUpDefaultValues();
    cacheData->clearCache();
    environment->setSceneIsClosingFlag(false);
}

void CScene::deleteScene()
{
    delete undoBufferContainer;
    undoBufferContainer = nullptr;
    delete dynamics;
    dynamics = nullptr;
    delete mainSettings_old;
    mainSettings_old = nullptr;
    delete pages;
    pages = nullptr;
    delete environment;
    environment = nullptr;
    delete pathPlanning_old;
    pathPlanning_old = nullptr;
    delete customObjects;
    customObjects = nullptr;
    delete sceneObjects;
    sceneObjects = nullptr;
    delete collisions_old;
    collisions_old = nullptr;
    delete distances_old;
    distances_old = nullptr;
    delete collections;
    collections = nullptr;
    delete ikGroups_old;
    ikGroups_old = nullptr;
    delete textures;
    textures = nullptr;
    delete simulation;
    simulation = nullptr;
    delete buttonBlockContainer_old;
    buttonBlockContainer_old = nullptr;
    delete outsideCommandQueue_old;
    outsideCommandQueue_old = nullptr;
    delete customSceneData_old;
    customSceneData_old = nullptr;
    delete cacheData;
    cacheData = nullptr;
    delete drawingCont_old;
    drawingCont_old = nullptr;
    delete pointCloudCont_old;
    pointCloudCont_old = nullptr;
    delete ghostObjectCont_old;
    ghostObjectCont_old = nullptr;
    delete bannerCont_old;
    bannerCont_old = nullptr;
    delete commTubeContainer_old;
    commTubeContainer_old = nullptr;
}

void CScene::rebuildScene_oldIk()
{
    sceneObjects->buildOrUpdate_oldIk();
    sceneObjects->connect_oldIk();
    ikGroups_old->buildOrUpdate_oldIk();
    ikGroups_old->connect_oldIk();
}

bool CScene::loadScene(CSer& ar, bool forUndoRedoOperation)
{
    bool retVal = false;
    App::scenes->disableEvents();
    sceneObjects->eraseAllObjects(true);
    if (ar.getFileType() == CSer::filetype_csim_xml_simplescene_file)
    {
        retVal = _loadSimpleXmlSceneOrModel(ar);
        sceneObjects->deselectObjects();
    }
    else
    {
        retVal = _loadModelOrScene(ar, false, true, false, false, nullptr, nullptr, nullptr);
        if (!forUndoRedoOperation)
        {
            App::scenes->pluginContainer->sendEventCallbackMessageToAllPlugins(
                sim_message_eventcallback_sceneloaded);
            App::scenes->setModificationFlag(8); // scene loaded
            outsideCommandQueue_old->addCommand(sim_message_scene_loaded, 0, 0, 0, 0, nullptr, 0);
        }
    }

    App::scenes->callScripts(sim_syscb_afterload, nullptr, nullptr);
    App::scenes->enableEvents();
    App::pushGenesisEvents();
    return retVal;
}

void CScene::saveScene(CSer& ar, bool regularSave /*= true*/)
{
    CInterfaceStack* stackForSaveCallback = App::scenes->interfaceStackContainer->createStack();
    stackForSaveCallback->pushTableOntoStack();
    stackForSaveCallback->pushTextOntoStack("file");
    stackForSaveCallback->pushTextOntoStack(ar.getFilename().c_str());
    stackForSaveCallback->insertDataIntoStackTable();
    stackForSaveCallback->pushTextOntoStack("regularSave");
    stackForSaveCallback->pushBoolOntoStack(regularSave);
    stackForSaveCallback->insertDataIntoStackTable();

    if (ar.getFileType() == CSer::filetype_csim_xml_simplescene_file)
    {
        App::scenes->callScripts(sim_syscb_beforesave, stackForSaveCallback, nullptr);
        _saveSimpleXmlScene(ar);
        App::scenes->callScripts(sim_syscb_aftersave, stackForSaveCallback, nullptr);
        App::scenes->interfaceStackContainer->destroyStack(stackForSaveCallback);
        return;
    }

    App::scenes->callScripts(sim_syscb_beforesave, stackForSaveCallback, nullptr);

    // **** Following needed to save existing calculation structures:
    environment->setSaveExistingCalculationStructuresTemp(false);
    if (!undoBufferContainer->isUndoSavingOrRestoringUnderWay())
    { // real saving!
        if (environment->getSaveExistingCalculationStructures())
            environment->setSaveExistingCalculationStructuresTemp(true);
    }
    // ************************************************************

    //***************************************************
    if (ar.isBinary())
    {
        ar.storeDataName(SER_MODEL_THUMBNAIL);
        ar.setCountingMode();
        environment->modelThumbnail_notSerializedHere.serialize(ar, false);
        if (ar.setWritingMode())
            environment->modelThumbnail_notSerializedHere.serialize(ar, false);
    }
    else
    {
        ar.xmlPushNewNode(SERX_MODEL_THUMBNAIL);
        environment->modelThumbnail_notSerializedHere.serialize(ar, false);
        ar.xmlPopNode();
    }
    //****************************************************

    // Textures:
    int textCnt = 0;
    while (textures->getObjectAtIndex(textCnt) != nullptr)
    {
        CTextureObject* it = textures->getObjectAtIndex(textCnt);
        if (ar.isBinary())
            textures->storeTextureObject(ar, it);
        else
        {
            ar.xmlPushNewNode(SERX_TEXTURE);
            textures->storeTextureObject(ar, it);
            ar.xmlPopNode();
        }
        textCnt++;
    }

    // DynMaterial objects:
    // We only save this for backward compatibility, but not needed for CoppeliaSim's from 3.4.0 on:
    //------------------------------------------------------------
    if (ar.isBinary())
    {
        int dynObjId = SIM_IDSTART_DYNMATERIAL_old;
        for (size_t i = 0; i < sceneObjects->getObjectCount(sim_sceneobject_shape); i++)
        {
            CShape* it = sceneObjects->getShapeFromIndex(i);
            CDynMaterialObject* mat = it->getDynMaterial();
            it->getMesh()->setDynMaterialId_old(dynObjId);
            mat->setObjectID(dynObjId++);
            ar.storeDataName(SER_DYNMATERIAL);
            ar.setCountingMode();
            mat->serialize(ar);
            if (ar.setWritingMode())
                mat->serialize(ar);
        }
    }
    //------------------------------------------------------------

    // Handle the heavy data here so we don't have duplicates (vertices, indices, normals and edges):
    //------------------------------------------------------------
    if (ar.isBinary())
    {
        CMesh::clearTempVerticesIndicesNormalsAndEdges();
        for (size_t i = 0; i < sceneObjects->getObjectCount(sim_sceneobject_shape); i++)
        {
            CShape* it = sceneObjects->getShapeFromIndex(i);
            it->prepareVerticesIndicesNormalsAndEdgesForSerialization();
        }
        ar.storeDataName(SER_VERTICESINDICESNORMALSEDGES);
        ar.setCountingMode();
        CMesh::serializeTempVerticesIndicesNormalsAndEdges(ar);
        if (ar.setWritingMode())
            CMesh::serializeTempVerticesIndicesNormalsAndEdges(ar);
        CMesh::clearTempVerticesIndicesNormalsAndEdges();
    }
    //------------------------------------------------------------

    // Save objects in hierarchial order!
    std::vector<CSceneObject*> allObjects;
    sceneObjects->getObjects_hierarchyOrder(allObjects);
    for (size_t i = 0; i < allObjects.size(); i++)
    {
        CSceneObject* it = allObjects[i];
        if (ar.isBinary())
            sceneObjects->writeSceneObject(ar, it);
        else
        {
            ar.xmlPushNewNode(SERX_SCENEOBJECT);
            sceneObjects->writeSceneObject(ar, it);
            ar.xmlPopNode();
        }
    }

    // Old:
    // --------------------------
    if (ar.isBinary())
    {
        ar.storeDataName(SER_GHOSTS);
        ar.setCountingMode();
        ghostObjectCont_old->serialize(ar);
        if (ar.setWritingMode())
            ghostObjectCont_old->serialize(ar);
    }
    else
    {
        ar.xmlPushNewNode(SERX_GHOSTS);
        ghostObjectCont_old->serialize(ar);
        ar.xmlPopNode();
    }
    // --------------------------

    if (ar.isBinary())
    {
        ar.storeDataName(SER_SETTINGS);
        ar.setCountingMode();
        mainSettings_old->serialize(ar);
        if (ar.setWritingMode())
            mainSettings_old->serialize(ar);
    }
    else
    {
        ar.xmlPushNewNode(SERX_SETTINGS);
        mainSettings_old->serialize(ar);
        ar.xmlPopNode();
    }

    if (ar.isBinary())
    {
        ar.storeDataName(SER_ENVIRONMENT);
        ar.setCountingMode();
        environment->serialize(ar);
        if (ar.setWritingMode())
            environment->serialize(ar);
    }
    else
    {
        ar.xmlPushNewNode(SERX_ENVIRONMENT);
        environment->serialize(ar);
        ar.xmlPopNode();
    }

    // Old:
    // --------------------------
    for (size_t i = 0; i < collisions_old->getObjectCount(); i++)
    {
        CCollisionObject_old* collObj = collisions_old->getObjectFromIndex(i);
        if (ar.isBinary())
        {
            ar.storeDataName(SER_COLLISION);
            ar.setCountingMode();
            collObj->serialize(ar);
            if (ar.setWritingMode())
                collObj->serialize(ar);
        }
        else
        {
            ar.xmlPushNewNode(SERX_COLLISION);
            collObj->serialize(ar);
            ar.xmlPopNode();
        }
    }
    for (size_t i = 0; i < distances_old->getObjectCount(); i++)
    {
        CDistanceObject_old* distObj = distances_old->getObjectFromIndex(i);
        if (ar.isBinary())
        {
            ar.storeDataName(SER_DISTANCE);
            ar.setCountingMode();
            distObj->serialize(ar);
            if (ar.setWritingMode())
                distObj->serialize(ar);
        }
        else
        {
            ar.xmlPushNewNode(SERX_DISTANCE);
            distObj->serialize(ar);
            ar.xmlPopNode();
        }
    }
    for (size_t i = 0; i < ikGroups_old->getObjectCount(); i++)
    {
        CIkGroup_old* ikg = ikGroups_old->getObjectFromIndex(i);
        if (ar.isBinary())
        {
            ar.storeDataName(SER_IK);
            ar.setCountingMode();
            ikg->serialize(ar);
            if (ar.setWritingMode())
                ikg->serialize(ar);
        }
        else
        {
            ar.xmlPushNewNode(SERX_IK);
            ikg->serialize(ar);
            ar.xmlPopNode();
        }
    }
    if (ar.isBinary())
    {
        for (size_t i = 0; i < pathPlanning_old->allObjects.size(); i++)
        {
            ar.storeDataName(SER_PATH_PLANNING);
            ar.setCountingMode();
            pathPlanning_old->allObjects[i]->serialize(ar);
            if (ar.setWritingMode())
                pathPlanning_old->allObjects[i]->serialize(ar);
        }
    }
    // --------------------------

    if (ar.isBinary())
    {
        ar.storeDataName(SER_DYNAMICS);
        ar.setCountingMode();
        dynamics->serialize(ar);
        if (ar.setWritingMode())
            dynamics->serialize(ar);
    }
    else
    {
        ar.xmlPushNewNode(SERX_DYNAMICS);
        dynamics->serialize(ar);
        ar.xmlPopNode();
    }

    if (ar.isBinary())
    {
        ar.storeDataName(SER_SIMULATION);
        ar.setCountingMode();
        simulation->serialize(ar);
        if (ar.setWritingMode())
            simulation->serialize(ar);
    }
    else
    {
        ar.xmlPushNewNode(SERX_SIMULATION);
        simulation->serialize(ar);
        ar.xmlPopNode();
    }
    if (ar.isBinary())
    {
        ar.storeDataName(SER_SCENE_CUSTOM_DATA);
        ar.setCountingMode();
        customSceneData.serializeData(ar, nullptr);
        if (ar.setWritingMode())
            customSceneData.serializeData(ar, nullptr);
    }
    else
    {
        ar.xmlPushNewNode(SERX_SCENE_CUSTOM_DATA);
        customSceneData.serializeData(ar, nullptr);
        ar.xmlPopNode();
    }

    if (ar.isBinary())
    {
        ar.storeDataName(SER_CUSTOMOBJECTS);
        ar.setCountingMode();
        customObjects->serialize(ar);
        if (ar.setWritingMode())
            customObjects->serialize(ar);
    }
    else
    {
        ar.xmlPushNewNode(SERX_CUSTOMOBJECTS);
        customObjects->serialize(ar);
        ar.xmlPopNode();
    }


    // Keep a while for backward compatibility (e.g. until V4.4.0)
    //------------------------------------------------------------
    if (ar.isBinary())
    {
        ar.storeDataName(SER_SCENE_CUSTOM_DATA_OLD);
        ar.setCountingMode();
        customSceneData_old->serializeData(ar, nullptr, -1);
        if (ar.setWritingMode())
            customSceneData_old->serializeData(ar, nullptr, -1);
    }
    else
    {
        ar.xmlPushNewNode(SERX_SCENE_CUSTOM_DATA_OLD);
        customSceneData_old->serializeData(ar, nullptr, -1);
        ar.xmlPopNode();
    }
    //------------------------------------------------------------

    if (ar.isBinary())
    {
        ar.storeDataName(SER_VIEWS);
        ar.setCountingMode();
        pages->serialize(ar);
        if (ar.setWritingMode())
            pages->serialize(ar);
    }
    else
    {
        ar.xmlPushNewNode(SERX_VIEWS);
        pages->serialize(ar);
        ar.xmlPopNode();
    }

    // Old:
    // --------------------------
    for (size_t i = 0; i < collections->getObjectCount(); i++)
    {
        CCollection* coll = collections->getObjectFromIndex(i);
        if (coll->getCreatorHandle() == -2)
        {
            if (ar.isBinary())
            {
                ar.storeDataName(SER_COLLECTION);
                ar.setCountingMode();
                coll->serialize(ar);
                if (ar.setWritingMode())
                    collections->getObjectFromIndex(i)->serialize(ar);
            }
            else
            {
                ar.xmlPushNewNode(SERX_COLLECTION);
                coll->serialize(ar);
                ar.xmlPopNode();
            }
        }
    }
    if (ar.isBinary() && (!App::userSettings->disableOpenGlBasedCustomUi))
    {
        for (size_t i = 0; i < buttonBlockContainer_old->allBlocks.size(); i++)
        {
            CButtonBlock* bblk = buttonBlockContainer_old->allBlocks[i];
            if ((bblk->getAttributes() & sim_ui_property_systemblock) == 0)
            {
                ar.storeDataName(SER_BUTTON_BLOCK_old);
                ar.setCountingMode();
                bblk->serialize(ar);
                if (ar.setWritingMode())
                    bblk->serialize(ar);
            }
        }
    }
    // --------------------------

    // We serialize the old scripts (not the add-on scripts nor the sandbox script):
    for (size_t i = 0; i < sceneObjects->embeddedScriptContainer->allScripts.size(); i++)
    {
        CScript* it = sceneObjects->embeddedScriptContainer->allScripts[i];
        if (it->isSimulatonCustomizationOrMainScript())
        {
            if (ar.isBinary())
            {
                ar.storeDataName(SER_LUA_SCRIPT);
                ar.setCountingMode();
                it->serialize(ar);
                if (ar.setWritingMode())
                    it->serialize(ar);
            }
            else
            {
                ar.xmlPushNewNode(SERX_LUA_SCRIPT);
                it->serialize(ar);
                ar.xmlPopNode();
            }
        }
    }

    if (ar.isBinary())
        ar.storeDataName(SER_END_OF_FILE);
    CMesh::clearTempVerticesIndicesNormalsAndEdges();

    App::scenes->callScripts(sim_syscb_aftersave, stackForSaveCallback, nullptr);
    App::scenes->interfaceStackContainer->destroyStack(stackForSaveCallback);
}

bool CScene::loadModel(CSer& ar, bool justLoadThumbnail, bool forceModelAsCopy, CPose* optionalModelTr, C3Vector* optionalModelBoundingBoxSize, double* optionalModelNonDefaultTranslationStepSize)
{
    bool retVal;
    if (ar.getFileType() == CSer::filetype_csim_xml_simplemodel_file)
        retVal = _loadSimpleXmlSceneOrModel(ar);
    else
        retVal = _loadModelOrScene(ar, true, false, justLoadThumbnail, forceModelAsCopy, optionalModelTr, optionalModelBoundingBoxSize, optionalModelNonDefaultTranslationStepSize);
    if (!justLoadThumbnail)
    {
        App::scenes->pluginContainer->sendEventCallbackMessageToAllPlugins(
            sim_message_eventcallback_modelloaded);
        App::scenes->pluginContainer->sendEventCallbackMessageToAllPlugins(
            sim_message_model_loaded); // for backward compatibility

        outsideCommandQueue_old->addCommand(sim_message_model_loaded, 0, 0, 0, 0, nullptr, 0); // only for Lua
        App::scenes->setModificationFlag(4);                                           // model loaded
    }
    return retVal;
}

void CScene::instancePass()
{
    sceneObjects->instancePass();
}

void CScene::simulationAboutToStart()
{
    TRACE_INTERNAL;

#ifdef SIM_WITH_GUI
    SUIThreadCommand cmdIn;
    SUIThreadCommand cmdOut;
    cmdIn.cmdId = SIMULATION_ABOUT_TO_START_UITHREADCMD;
    GuiApp::uiThread->executeCommandViaUiThread(&cmdIn, &cmdOut);
#endif

    App::scenes->callScripts(sim_syscb_beforesimulation, nullptr, nullptr);

    _initialObjectUniqueIdentifiersForRemovingNewObjects.clear();
    for (size_t i = 0; i < sceneObjects->getObjectCount(); i++)
    {
        CSceneObject* it = sceneObjects->getObjectFromIndex(i);
        _initialObjectUniqueIdentifiersForRemovingNewObjects.push_back(it->getObjectUid());
    }
    App::undoRedo_sceneChanged("");

#ifdef SIM_WITH_GUI
    _savedMouseMode = GuiApp::getMouseMode();
    if (GuiApp::mainWindow != nullptr)
        GuiApp::mainWindow->codeEditorContainer->simulationAboutToStart();
#endif

    if (!App::scenes->pluginContainer->isGeomPluginAvailable())
    {
#ifdef SIM_WITH_GUI
        if (GuiApp::canShowDialogs())
            GuiApp::uiThread->messageBox_warning(
                GuiApp::mainWindow, "Warning",
                "The 'Geometric' plugin could not be initialized. Collision detection, distance calculation, and "
                "proximity sensor simulation will not work.",
                VMESSAGEBOX_OKELI, VMESSAGEBOX_REPLY_OK);
#endif
        App::logMsg(sim_verbosity_errors, "the 'Geometric' plugin could not be initialized. Collision detection,\n     "
                                          "  distance calculation, and proximity sensor simulation will not work.");
    }

    buttonBlockContainer_old->simulationAboutToStart(); // old
    sceneObjects->simulationAboutToStart();
    dynamics->simulationAboutToStart();
    pages->simulationAboutToStart();
    collisions_old->simulationAboutToStart(); // old
    distances_old->simulationAboutToStart();  // old
    collections->simulationAboutToStart();
    ikGroups_old->simulationAboutToStart();     // old
    pathPlanning_old->simulationAboutToStart(); // old
    simulation->simulationAboutToStart();

    App::scenes->calcInfo->simulationAboutToStart();

    App::scenes->pluginContainer->sendEventCallbackMessageToAllPlugins(
        sim_message_eventcallback_simulationabouttostart);

    App::scenes->setModificationFlag(2048); // simulation started

#ifdef SIM_WITH_GUI
    SSimulationThreadCommand cmd;
    cmd.cmdId = DISPLAY_VARIOUS_WARNING_MESSAGES_DURING_SIMULATION_CMD;
    App::appendSimulationThreadCommand(cmd, 1.0);
#endif

#ifdef SIM_WITH_GUI
    GuiApp::setToolbarRefreshFlag();
    GuiApp::setFullDialogRefreshFlag();
    if (GuiApp::canShowDialogs())
        GuiApp::mainWindow->simulationRecorder->startRecording(false);
#endif
}

void CScene::simulationPaused()
{
    CScript* mainScript = sceneObjects->embeddedScriptContainer->getMainScript();
    if (mainScript != nullptr)
        mainScript->systemCallMainScript(sim_syscb_suspend, nullptr, nullptr);

#ifdef SIM_WITH_GUI
    GuiApp::setToolbarRefreshFlag();
    GuiApp::setFullDialogRefreshFlag();
#endif
}

void CScene::simulationAboutToResume()
{
    CScript* mainScript = sceneObjects->embeddedScriptContainer->getMainScript();
    if (mainScript != nullptr)
        mainScript->systemCallMainScript(sim_syscb_resume, nullptr, nullptr);

#ifdef SIM_WITH_GUI
    GuiApp::setToolbarRefreshFlag();
    GuiApp::setFullDialogRefreshFlag();
#endif
}

void CScene::simulationAboutToStep()
{
    ikGroups_old->resetCalculationResults();
}

void CScene::simulationAboutToEnd()
{
    TRACE_INTERNAL;

    App::scenes->pluginContainer->sendEventCallbackMessageToAllPlugins(sim_message_eventcallback_simulationabouttoend);

    sceneObjects->simulationAboutToEnd();

#ifdef SIM_WITH_GUI
    if (GuiApp::mainWindow != nullptr)
        GuiApp::mainWindow->codeEditorContainer->simulationAboutToEnd();
#endif
}

void CScene::simulationEnded(bool removeNewObjects)
{
    TRACE_INTERNAL;
    App::undoRedo_sceneChanged(""); // keeps this (this has the objects in their last position, including additional objects)

    App::scenes->pluginContainer->sendEventCallbackMessageToAllPlugins(sim_message_eventcallback_simulationended);
    App::scenes->setModificationFlag(4096); // simulation ended

    if (removeNewObjects)
    {
        std::vector<int> savedSelection(sceneObjects->getSelectedObjectHandlesPtr()[0]);
        std::vector<int> toRemove;
        for (size_t i = 0; i < sceneObjects->getObjectCount(); i++)
        {
            CSceneObject* it = sceneObjects->getObjectFromIndex(i);
            bool found = false;
            for (size_t j = 0; j < _initialObjectUniqueIdentifiersForRemovingNewObjects.size(); j++)
            {
                if (it->getObjectUid() == _initialObjectUniqueIdentifiersForRemovingNewObjects[j])
                {
                    found = true;
                    break;
                }
            }
            if (!found)
                toRemove.push_back(it->getObjectHandle());
        }
        sceneObjects->eraseObjects(&toRemove, true);
        sceneObjects->setSelectedObjectHandles(savedSelection.data(), savedSelection.size());
    }
    _initialObjectUniqueIdentifiersForRemovingNewObjects.clear();

    drawingCont_old->simulationEnded();
    pointCloudCont_old->simulationEnded();
    bannerCont_old->simulationEnded();
    buttonBlockContainer_old->simulationEnded();
    dynamics->simulationEnded();
    sceneObjects->simulationEnded();
    pages->simulationEnded();
    collisions_old->simulationEnded();
    distances_old->simulationEnded();
    collections->simulationEnded();
    ikGroups_old->simulationEnded();
    pathPlanning_old->simulationEnded();
    simulation->simulationEnded();
    commTubeContainer_old->simulationEnded();
    App::scenes->calcInfo->simulationEnded();
#ifdef SIM_WITH_GUI
    App::scenes->serialPortContainer->simulationEnded();
    SUIThreadCommand cmdIn;
    SUIThreadCommand cmdOut;
    cmdIn.cmdId = SIMULATION_JUST_ENDED_UITHREADCMD;
    GuiApp::uiThread->executeCommandViaUiThread(&cmdIn, &cmdOut);
    GuiApp::setMouseMode(_savedMouseMode);
    GuiApp::setToolbarRefreshFlag();
    GuiApp::setFullDialogRefreshFlag();
#endif

    App::undoRedo_sceneChanged(""); // keeps this (additional objects were removed, and object positions were reset)

    App::scenes->callScripts(sim_syscb_aftersimulation, nullptr, nullptr);
    for (size_t i = 0; i < sceneObjects->getObjectCount(sim_sceneobject_script); i++)
    {
        CScriptObject* scriptObject = sceneObjects->getScriptObjectFromIndex(i);
        scriptObject->reinitAfterSimulationIfNeeded();
    }
}

int CScene::addGeneralObjectsToSceneAndPerformMappings(
    std::vector<CSceneObject*>* loadedObjectList, std::vector<CCollection*>* loadedCollectionList,
    std::vector<CCollisionObject_old*>* loadedCollisionList, std::vector<CDistanceObject_old*>* loadedDistanceList,
    std::vector<CIkGroup_old*>* loadedIkGroupList, std::vector<CPathPlanningTask*>* loadedPathPlanningTaskList,
    std::vector<CButtonBlock*>* loadedButtonBlockList, std::vector<CScript*>* loadedLuaScriptList,
    std::vector<CTextureObject*>& loadedTextureObjectList,
    std::vector<CDynMaterialObject*>& loadedDynMaterialObjectList, bool model, int fileSimVersion,
    bool forceModelAsCopy)
{
    TRACE_INTERNAL;
    int retVal = -1; // model base is returned, if we have a model load operation
    // We check what suffix offset is needed for this model (in case of a scene, the offset is ignored since we won't
    // introduce the objects as copies!):
    int suffixOffset = _getSuffixOffsetForGeneralObjectToAdd(
        false, loadedObjectList, loadedCollectionList, loadedCollisionList, loadedDistanceList, loadedIkGroupList,
        loadedPathPlanningTaskList, loadedButtonBlockList, loadedLuaScriptList);
    // We have 3 cases:
    // 1. We are loading a scene, 2. We are loading a model, 3. We are pasting objects
    // We add objects to the scene as copies only if we also add at least one associated script and we don't have a
    // scene. Otherwise objects are added and no '#' (or no modified suffix) will appear in their names. Following line
    // summarizes this:
    bool objectIsACopy = (((loadedLuaScriptList->size() != 0) || forceModelAsCopy) && model); // scenes are not treated like copies!

    // Texture data:
    std::map<int, int> textureMapping;
    for (size_t i = 0; i < loadedTextureObjectList.size(); i++)
    {
        int oldHandle = int(loadedTextureObjectList[i]->getObjectHandle());
        CTextureObject* handler = textures->getObject(textures->addObjectWithSuffixOffset(loadedTextureObjectList[i], objectIsACopy, suffixOffset)); // if a same object is found, the object is destroyed in addObject!
        if (handler != loadedTextureObjectList[i])
            loadedTextureObjectList[i] = handler; // this happens when a similar object is already present
        textureMapping[oldHandle] = int(handler->getObjectHandle());
    }

    // We add all sceneObjects:
    sceneObjects->enableObjectActualization(false);
    std::map<int, int> objectMapping;
    for (size_t i = 0; i < loadedObjectList->size(); i++)
    {
        loadedObjectList->at(i)->performTextureObjectLoadingMapping(&textureMapping, model);
        int oldHandle = loadedObjectList->at(i)->getObjectHandle();
        sceneObjects->addObjectToSceneWithSuffixOffset(loadedObjectList->at(i), objectIsACopy, suffixOffset, false);
        objectMapping[oldHandle] = loadedObjectList->at(i)->getObjectHandle();
        if (loadedObjectList->at(i)->getObjectType() == sim_sceneobject_shape)
        {
            CShape* shape = (CShape*)loadedObjectList->at(i);
            int matId = shape->getMesh()->getDynMaterialId_old();
            if ((fileSimVersion < 30303) && (matId >= 0))
            { // for backward compatibility(29/10/2016), when the dyn material was stored separaterly and shared among
                // shapes
                for (size_t j = 0; j < loadedDynMaterialObjectList.size(); j++)
                {
                    if (loadedDynMaterialObjectList[j]->getObjectID() == matId)
                    {
                        CDynMaterialObject* mat = loadedDynMaterialObjectList[j]->copyYourself();
                        shape->setDynMaterial(mat);
                        break;
                    }
                }
            }
            if (fileSimVersion < 30301)
            { // Following for backward compatibility (09/03/2016)
                CDynMaterialObject* mat = shape->getDynMaterial();
                if (mat->getEngineBoolParam_old(sim_bullet_body_sticky, nullptr))
                { // Formely sticky contact objects need to be adjusted for the new Bullet:
                    if (shape->getStatic())
                        mat->setFloatProperty(prop(PropShape::bulletFriction).name, mat->getFloatPropertyValue(prop(PropShape::bulletFriction0).name)); // the new Bullet friction
                    else
                        mat->setFloatProperty(prop(PropShape::bulletFriction).name, 0.25); // the new Bullet friction
                }
            }
            shape->getMesh()->setDynMaterialId_old(-1);
        }
    }
    sceneObjects->enableObjectActualization(true);
    sceneObjects->actualizeObjectInformation();

    // Remove any material that was loaded from a previous file version, where materials were still shared (until
    // V3.3.2)
    for (size_t i = 0; i < loadedDynMaterialObjectList.size(); i++)
        delete loadedDynMaterialObjectList[i];

    // Old:
    // -----------------
    // We add all the collections:
    std::map<int, int> collectionMapping;
    for (size_t i = 0; i < loadedCollectionList->size(); i++)
    {
        int oldHandle = int(loadedCollectionList->at(i)->getObjectHandle());
        collections->addCollectionWithSuffixOffset(loadedCollectionList->at(i), objectIsACopy, suffixOffset);
        collectionMapping[oldHandle] = int(loadedCollectionList->at(i)->getObjectHandle());
    }
    // We add all the collisions:
    std::map<int, int> collisionMapping;
    for (size_t i = 0; i < loadedCollisionList->size(); i++)
    {
        int oldHandle = loadedCollisionList->at(i)->getObjectHandle();
        collisions_old->addObjectWithSuffixOffset(loadedCollisionList->at(i), objectIsACopy, suffixOffset);
        collisionMapping[oldHandle] = loadedCollisionList->at(i)->getObjectHandle();
    }
    // We add all the distances:
    std::map<int, int> distanceMapping;
    for (size_t i = 0; i < loadedDistanceList->size(); i++)
    {
        int oldHandle = loadedDistanceList->at(i)->getObjectHandle();
        distances_old->addObjectWithSuffixOffset(loadedDistanceList->at(i), objectIsACopy, suffixOffset);
        distanceMapping[oldHandle] = loadedDistanceList->at(i)->getObjectHandle();
    }
    // We add all the ik groups:
    std::map<int, int> ikGroupMapping;
    for (size_t i = 0; i < loadedIkGroupList->size(); i++)
    {
        int oldHandle = loadedIkGroupList->at(i)->getObjectHandle();
        ikGroups_old->addIkGroupWithSuffixOffset(loadedIkGroupList->at(i), objectIsACopy, suffixOffset);
        ikGroupMapping[oldHandle] = loadedIkGroupList->at(i)->getObjectHandle();
    }
    // We add all the path planning tasks:
    std::map<int, int> pathPlanningTaskMapping;
    for (size_t i = 0; i < loadedPathPlanningTaskList->size(); i++)
    {
        int oldHandle = loadedPathPlanningTaskList->at(i)->getObjectID();
        pathPlanning_old->addObjectWithSuffixOffset(loadedPathPlanningTaskList->at(i), objectIsACopy, suffixOffset);
        pathPlanningTaskMapping[oldHandle] = loadedPathPlanningTaskList->at(i)->getObjectID();
    }
    // We add all the button blocks:
    std::map<int, int> buttonBlockMapping;
    for (size_t i = 0; i < loadedButtonBlockList->size(); i++)
    {
        int oldHandle = loadedButtonBlockList->at(i)->getBlockID();
        buttonBlockContainer_old->insertBlockWithSuffixOffset(loadedButtonBlockList->at(i), objectIsACopy, suffixOffset);
        buttonBlockMapping[oldHandle] = loadedButtonBlockList->at(i)->getBlockID();
    }
    // -----------------

    // We add all the old scripts:
    std::map<int, int> luaScriptMapping;
    for (size_t i = 0; i < loadedLuaScriptList->size(); i++)
    {
        int oldHandle = loadedLuaScriptList->at(i)->getSceneObjectOrNakedScriptHandle();
        sceneObjects->embeddedScriptContainer->insertScript(loadedLuaScriptList->at(i));
        luaScriptMapping[oldHandle] = loadedLuaScriptList->at(i)->getSceneObjectOrNakedScriptHandle();
    }

    sceneObjects->enableObjectActualization(false);

    // We do the mapping for the sceneObjects:
    for (size_t i = 0; i < loadedObjectList->size(); i++)
    {
        CSceneObject* it = loadedObjectList->at(i);
        it->performObjectLoadingMapping(&objectMapping, model);
        it->performScriptLoadingMapping(&luaScriptMapping, model);
        it->performCollectionLoadingMapping(&collectionMapping, model);
        it->performCollisionLoadingMapping(&collisionMapping, model);
        it->performDistanceLoadingMapping(&distanceMapping, model);
        it->performIkLoadingMapping(&ikGroupMapping, model);
    }
    // We do the mapping for the collections (OLD):
    for (size_t i = 0; i < loadedCollectionList->size(); i++)
    {
        CCollection* it = loadedCollectionList->at(i);
        it->performObjectLoadingMapping(&objectMapping, model);
    }
    // We do the mapping for the collisions (OLD):
    for (size_t i = 0; i < loadedCollisionList->size(); i++)
    {
        CCollisionObject_old* it = loadedCollisionList->at(i);
        it->performObjectLoadingMapping(&objectMapping);
        it->performCollectionLoadingMapping(&collectionMapping);
    }
    // We do the mapping for the distances (OLD):
    for (size_t i = 0; i < loadedDistanceList->size(); i++)
    {
        CDistanceObject_old* it = loadedDistanceList->at(i);
        it->performObjectLoadingMapping(&objectMapping, model);
        it->performCollectionLoadingMapping(&collectionMapping);
    }
    // We do the mapping for the ik groups (OLD):
    for (size_t i = 0; i < loadedIkGroupList->size(); i++)
    {
        CIkGroup_old* it = loadedIkGroupList->at(i);
        it->performObjectLoadingMapping(&objectMapping);
        it->performIkGroupLoadingMapping(&ikGroupMapping);
    }
    // We do the mapping for the path planning tasks (OLD):
    for (size_t i = 0; i < loadedPathPlanningTaskList->size(); i++)
    {
        CPathPlanningTask* it = loadedPathPlanningTaskList->at(i);
        it->performObjectLoadingMapping(&objectMapping);
        it->performCollectionLoadingMapping(&collectionMapping);
    }
    // We do the mapping for the 2D Elements (OLD):
    for (size_t i = 0; i < loadedButtonBlockList->size(); i++)
    {
        CButtonBlock* it = loadedButtonBlockList->at(i);
        it->performSceneObjectLoadingMapping(&objectMapping);
        it->performTextureObjectLoadingMapping(&textureMapping);
    }
    // We do the mapping for the Lua scripts:
    for (size_t i = 0; i < loadedLuaScriptList->size(); i++)
    {
        CScript* it = loadedLuaScriptList->at(i);
        it->performSceneObjectLoadingMapping(&objectMapping);
    }

    // We do the mapping for the ghost objects (OLD):
    if (!model)
        ghostObjectCont_old->performObjectLoadingMapping(&objectMapping);

    // We set ALL texture object dependencies (not just for loaded objects):
    // We cannot use textureCont->updateAllDependencies, since the shape list is not yet actualized!
    textures->clearAllDependencies();
    sceneObjects->setTextureDependencies();

    sceneObjects->enableObjectActualization(true);
    sceneObjects->actualizeObjectInformation();

    if (!model)
        pages->performObjectLoadingMapping(&objectMapping);

    // sceneObjects->actualizeObjectInformation();

    // Now clean-up suffixes equal or above those added, but only for models or objects copied into the scene (global
    // suffix clean-up can be done in the environment dialog):
    if (model) // condition was added on 29/9/2014
        cleanupHashNames_allObjects(suffixOffset - 1);

    /* Until 4/10/2013. Global suffix name clean-up. This was confusing!
        if (App::wc->simulation->isSimulationStopped()) // added on 2010/02/20 (otherwise objects can get automatically
       renamed during simulation!!) cleanupHashNames(-1);
    */

    //************ We need to initialize all object types (also because an object copied during simulation hasn't the
    // simulationEnded routine called!)
    bool simulationAlreadyRunning = !simulation->isSimulationStopped();
    if (simulationAlreadyRunning)
    {
        for (size_t i = 0; i < loadedObjectList->size(); i++)
            loadedObjectList->at(i)->initializeInitialValues(simulationAlreadyRunning);
        for (size_t i = 0; i < loadedButtonBlockList->size(); i++)
            loadedButtonBlockList->at(i)->initializeInitialValues(simulationAlreadyRunning);
        for (size_t i = 0; i < loadedCollisionList->size(); i++)
            loadedCollisionList->at(i)->initializeInitialValues(simulationAlreadyRunning);
        for (size_t i = 0; i < loadedDistanceList->size(); i++)
            loadedDistanceList->at(i)->initializeInitialValues(simulationAlreadyRunning);
        for (size_t i = 0; i < loadedCollectionList->size(); i++)
            loadedCollectionList->at(i)->initializeInitialValues(simulationAlreadyRunning);
        for (size_t i = 0; i < loadedIkGroupList->size(); i++)
            loadedIkGroupList->at(i)->initializeInitialValues(simulationAlreadyRunning);
        for (size_t i = 0; i < loadedPathPlanningTaskList->size(); i++)
            loadedPathPlanningTaskList->at(i)->initializeInitialValues(simulationAlreadyRunning);
        for (size_t i = 0; i < loadedLuaScriptList->size(); i++)
            loadedLuaScriptList->at(i)->initializeInitialValues(simulationAlreadyRunning);

        // Here we call the initializeInitialValues for all pages & views
        for (size_t i = 0; i < loadedObjectList->size(); i++)
            pages->initializeInitialValues(simulationAlreadyRunning, loadedObjectList->at(i)->getObjectHandle());
    }
    //**************************************************************************************

    // Here make sure that referenced objects still exists (when keeping original references):
    // ------------------------------------------------
    if (model)
    {
        std::map<std::string, int> uniquePersistentIds;
        for (size_t i = 0; i < sceneObjects->getObjectCount(); i++)
        {
            CSceneObject* obj = sceneObjects->getObjectFromIndex(i);
            uniquePersistentIds[obj->getUniquePersistentIdString()] = obj->getObjectHandle();
        }
        for (size_t i = 0; i < collisions_old->getObjectCount(); i++)
            uniquePersistentIds[collisions_old->getObjectFromIndex(i)->getUniquePersistentIdString()] = collisions_old->getObjectFromIndex(i)->getObjectHandle();
        for (size_t i = 0; i < distances_old->getObjectCount(); i++)
            uniquePersistentIds[distances_old->getObjectFromIndex(i)->getUniquePersistentIdString()] = distances_old->getObjectFromIndex(i)->getObjectHandle();
        for (size_t i = 0; i < ikGroups_old->getObjectCount(); i++)
            uniquePersistentIds[ikGroups_old->getObjectFromIndex(i)->getUniquePersistentIdString()] = ikGroups_old->getObjectFromIndex(i)->getObjectHandle();
        for (size_t i = 0; i < collections->getObjectCount(); i++)
            uniquePersistentIds[collections->getObjectFromIndex(i)->getUniquePersistentIdString()] = int(collections->getObjectFromIndex(i)->getObjectHandle());
        for (size_t i = 0; i < loadedObjectList->size(); i++)
            loadedObjectList->at(i)->checkReferencesToOriginal(uniquePersistentIds);
    }
    // ------------------------------------------------

    // Now display the load operation issues:
    for (size_t i = 0; i < _loadOperationIssues.size(); i++)
    {
        int handle = _loadOperationIssues[i].objectHandle;
        std::string newTxt("NAME_NOT_FOUND");
        int handle2 = getLoadingMapping(&luaScriptMapping, handle);
        CScript* script = sceneObjects->embeddedScriptContainer->getScriptFromHandle(handle2);
        if (script != nullptr)
            newTxt = script->getShortDescriptiveName();
        std::string msg(_loadOperationIssues[i].message);
        utils::replaceSubstring(msg, "@@REPLACE@@", newTxt.c_str());
        App::logMsg(_loadOperationIssues[i].verbosity, msg.c_str());
    }
    appendLoadOperationIssue(-1, nullptr, -1); // clears it

    if (loadedIkGroupList->size() > 0)
    { // OLD
        for (size_t i = 0; i < loadedObjectList->size(); i++)
            loadedObjectList->at(i)->buildOrUpdate_oldIk();
        for (size_t i = 0; i < loadedObjectList->size(); i++)
            loadedObjectList->at(i)->connect_oldIk();
        for (size_t i = 0; i < loadedIkGroupList->size(); i++)
            loadedIkGroupList->at(i)->buildOrUpdate_oldIk();
        for (size_t i = 0; i < loadedIkGroupList->size(); i++)
            loadedIkGroupList->at(i)->connect_oldIk();
    }

    // We select what was loaded if we have a model loaded through the GUI:
    sceneObjects->deselectObjects();
    if (model)
    {
        for (size_t i = 0; i < loadedObjectList->size(); i++)
        {
            if (loadedObjectList->at(i)->getParent() == nullptr)
                retVal = loadedObjectList->at(i)->getObjectHandle(); // model base
            sceneObjects->addObjectToSelection(loadedObjectList->at(i)->getObjectHandle());
        }
    }
    return retVal;
}

void CScene::cleanupHashNames_allObjects(int suffix)
{ // This function will try to use the lowest hash naming possible (e.g. model#59 --> model and model#67 --> model#0 if
    // possible)
    // if suffix is -1, then all suffixes are cleaned, otherwise only those equal or above 'suffix'

    // 1. we get all object's smallest and biggest suffix:
    int smallestSuffix, biggestSuffix;
    _getMinAndMaxNameSuffixes(smallestSuffix, biggestSuffix);
    if (suffix <= 0)
        suffix = 0;
    for (int i = suffix; i <= biggestSuffix; i++)
    {
        for (int j = -1; j < i; j++)
        {
            if (_canSuffix1BeSetToSuffix2(i, j))
            {
                _setSuffix1ToSuffix2(i, j);
                break;
            }
        }
    }
}

void CScene::announceTextureWillBeErased(CTextureObject* object)
{
    sceneObjects->announceTextureWillBeErased(object);
}

void CScene::announceSceneObjectWillBeErased(CSceneObject* object)
{
    App::announceObjectWillBeErased(object->getObjectHandle());
    sceneObjects->announceSceneObjectWillBeErased(object);
    textures->announceSceneObjectWillBeErased(object->getObjectHandle(), -1);
    pages->announceObjectWillBeErased(object->getObjectHandle()); // might trigger a view destruction!

    // Old:
    drawingCont_old->announceSceneObjectWillBeErased(object);
    buttonBlockContainer_old->announceObjectWillBeErased(object->getObjectHandle());
    pathPlanning_old->announceObjectWillBeErased(object->getObjectHandle());
    collisions_old->announceObjectWillBeErased(object->getObjectHandle());
    distances_old->announceObjectWillBeErased(object->getObjectHandle());
    pointCloudCont_old->announceObjectWillBeErased(object->getObjectHandle());
    ghostObjectCont_old->announceObjectWillBeErased(object->getObjectHandle());
    bannerCont_old->announceObjectWillBeErased(object->getObjectHandle());
    collections->announceObjectWillBeErased(object->getObjectHandle()); // can trigger distance, collision
    ikGroups_old->announceObjectWillBeErased(object->getObjectHandle());
}

void CScene::announceScriptWillBeErased(int scriptOrnakedScriptHandle, bool simulationScript, bool sceneSwitchPersistentScript)
{
    sceneObjects->announceScriptWillBeErased(scriptOrnakedScriptHandle, simulationScript, sceneSwitchPersistentScript);
}

void CScene::announceScriptStateWillBeErased(int nakedScriptHandle, bool simulationScript, bool sceneSwitchPersistentScript)
{
    collections->announceScriptStateWillBeErased(nakedScriptHandle, simulationScript, sceneSwitchPersistentScript);
    drawingCont_old->announceScriptStateWillBeErased(nakedScriptHandle, simulationScript, sceneSwitchPersistentScript);
}

CScript* CScene::getScriptFromHandle(int scriptHandle) const
{
    CScript* retVal = nullptr;
    if (sceneObjects != nullptr)
        retVal = sceneObjects->getScriptFromHandle(scriptHandle);
    return (retVal);
}

CScript* CScene::getScriptFromUid(int uid) const
{
    CScript* retVal = nullptr;
    if (sceneObjects != nullptr)
        retVal = sceneObjects->getScriptFromUid(uid);
    return (retVal);
}

void CScene::getActiveScripts(std::vector<CScript*>& scripts, bool reverse /*= false*/, bool alsoLegacyScripts /*= false*/) const
{
    TRACE_INTERNAL;
    sceneObjects->getActiveScripts(scripts, reverse, alsoLegacyScripts);
}

void CScene::callScripts(int callType, const CInterfaceStack* inStack, CInterfaceStack* outStack, CSceneObject* objectBranch /*=nullptr*/, int nakedScriptToExclude /*=-1*/)
{
    TRACE_INTERNAL;
    sceneObjects->callScripts(callType, inStack, outStack, objectBranch, nakedScriptToExclude);
}

void CScene::pushGenesisEvents()
{
    if (App::scenes->getEventsEnabled())
    {
        sceneObjects->embeddedScriptContainer->pushMainScriptGenesisEvent(); // first
        textures->pushGenesisEvents();
        drawingCont_old->pushGenesisEvents();

        CCbor* ev = App::scenes->createObjectChangedEvent(sim_handle_scene, nullptr, false);
        Obj::pushNakedGenesisEvents(ev);
        simulation->appendGenesisData(ev);
        environment->appendGenesisData(ev);
        customSceneData.appendEventData(nullptr, ev);
        customSceneData_volatile.appendEventData(nullptr, ev);
        dynamics->appendGenesisData(ev);

        std::vector<int64_t> customObjectList;
        customObjects->getAllObjectHandles(customObjectList);
        ev->appendKeyHandleArray(prop(PropScene::customObjects).name, customObjectList.data(), customObjectList.size());

        sceneObjects->appendNonObjectGenesisData(ev);
        App::scenes->pushEvent();

        sceneObjects->pushGenesisEvents_allObjects();
        customObjects->pushGenesisEvents();
        collections->pushGenesisEvents();

        pointCloudCont_old->pushGenesisEvents();
    }
}

// Old:
// -----------
void CScene::announceIkGroupWillBeErased(int ikGroupHandle)
{
    sceneObjects->announceIkGroupWillBeErased(ikGroupHandle);
    ikGroups_old->announceIkGroupWillBeErased(ikGroupHandle);
}

void CScene::announceCollectionWillBeErased(int collectionHandle)
{
    sceneObjects->announceCollectionWillBeErased(collectionHandle);
    collisions_old->announceCollectionWillBeErased(collectionHandle); // This can trigger a collision destruction!
    distances_old->announceCollectionWillBeErased(collectionHandle);  // This can trigger a distance destruction!
    pathPlanning_old->announceCollectionWillBeErased(
        collectionHandle); // This can trigger a path planning object destruction!
}

void CScene::announceCollisionWillBeErased(int collisionHandle)
{
    sceneObjects->announceCollisionWillBeErased(collisionHandle);
}

void CScene::announceDistanceWillBeErased(int distanceHandle)
{
    sceneObjects->announceDistanceWillBeErased(distanceHandle);
}

void CScene::announce2DElementWillBeErased(int elementID)
{
}

void CScene::announce2DElementButtonWillBeErased(int elementID, int buttonID)
{
}
// -----------

bool CScene::_loadModelOrScene(CSer& ar, bool selectLoaded, bool isScene, bool justLoadThumbnail, bool forceModelAsCopy, CPose* optionalModelTr, C3Vector* optionalModelBoundingBoxSize, double* optionalModelNonDefaultTranslationStepSize)
{
    appendLoadOperationIssue(-1, nullptr, -1); // clear

    CMesh::clearTempVerticesIndicesNormalsAndEdges();
    sceneObjects->deselectObjects();

    std::vector<CSceneObject*> loadedObjectList;
    std::vector<CTextureObject*> loadedTextureList;
    std::vector<CDynMaterialObject*> loadedDynMaterialList;
    std::vector<CCollection*> loadedCollectionList;
    std::vector<CCollisionObject_old*> loadedCollisionList;
    std::vector<CDistanceObject_old*> loadedDistanceList;
    std::vector<CIkGroup_old*> loadedIkGroupList;
    std::vector<CPathPlanningTask*> pathPlanningTaskList;
    std::vector<CButtonBlock*> loadedButtonBlockList;
    std::vector<CScript*> loadedLuaScriptList;

    bool hasThumbnail = false;
    if (ar.isBinary())
    {
        int byteQuantity;
        std::string theName = "";
        while (theName.compare(SER_END_OF_FILE) != 0)
        {
            theName = ar.readDataName();
            if (theName.compare(SER_END_OF_FILE) != 0)
            {
                bool noHit = true;
                if (theName.compare(SER_MODEL_THUMBNAIL_INFO) == 0)
                {
                    ar >> byteQuantity;
                    CPose tr;
                    C3Vector bbs;
                    double ndss;
                    environment->modelThumbnail_notSerializedHere.serializeAdditionalModelInfos(ar, tr, bbs, ndss);
                    if (optionalModelTr != nullptr)
                        optionalModelTr[0] = tr;
                    if (optionalModelBoundingBoxSize != nullptr)
                        optionalModelBoundingBoxSize[0] = bbs;
                    if (optionalModelNonDefaultTranslationStepSize != nullptr)
                        optionalModelNonDefaultTranslationStepSize[0] = ndss;
                    noHit = false;
                }

                if (theName.compare(SER_MODEL_THUMBNAIL) == 0)
                {
                    ar >> byteQuantity;
                    environment->modelThumbnail_notSerializedHere.serialize(ar);
                    noHit = false;
                    if (justLoadThumbnail)
                        return (true);
                    hasThumbnail = true;
                }

                // Handle the heavy data here so we don't have duplicates (vertices, indices, normals and edges):
                //------------------------------------------------------------
                if (theName.compare(SER_VERTICESINDICESNORMALSEDGES) == 0)
                {
                    CMesh::clearTempVerticesIndicesNormalsAndEdges();
                    ar >> byteQuantity;
                    CMesh::serializeTempVerticesIndicesNormalsAndEdges(ar);
                    noHit = false;
                }
                //------------------------------------------------------------

                CSceneObject* it = sceneObjects->readSceneObject(ar, theName.c_str(), noHit);
                if (it != nullptr)
                {
                    loadedObjectList.push_back(it);
                    noHit = false;
                }

                CTextureObject* theTextureData = textures->loadTextureObject(ar, theName, noHit);
                if (theTextureData != nullptr)
                {
                    loadedTextureList.push_back(theTextureData);
                    noHit = false;
                }
                if (theName.compare(SER_DYNMATERIAL) == 0)
                { // Following for backward compatibility (i.e. files written prior CoppeliaSim 3.4.0) (30/10/2016)
                    ar >> byteQuantity;
                    CDynMaterialObject* myNewObject = new CDynMaterialObject();
                    myNewObject->serialize(ar);
                    loadedDynMaterialList.push_back(myNewObject);
                    noHit = false;
                }
                if (theName.compare(SER_GHOSTS) == 0)
                {
                    ar >> byteQuantity;
                    ghostObjectCont_old->serialize(ar);
                    noHit = false;
                }
                if (theName.compare(SER_SETTINGS) == 0)
                {
                    ar >> byteQuantity;
                    mainSettings_old->serialize(ar);
                    noHit = false;
                }
                if (theName.compare(SER_ENVIRONMENT) == 0)
                {
                    ar >> byteQuantity;
                    environment->serialize(ar);
                    noHit = false;
                }
                if (theName.compare(SER_DYNAMICS) == 0)
                {
                    ar >> byteQuantity;
                    dynamics->serialize(ar);
                    noHit = false;
                }
                if (theName.compare(SER_SIMULATION) == 0)
                {
                    ar >> byteQuantity;
                    simulation->serialize(ar);
                    noHit = false;

                    // For backward compatibility (3/1/2012):
                    //************************************************
                    if (mainSettings_old->forBackwardCompatibility_03_01_2012_stillUsingStepSizeDividers)
                    { // This needs to be done AFTER simulation settings are loaded!
                        double bulletStepSize =
                            simulation->getTimeStep() /
                            double(mainSettings_old->dynamicsBULLETStepSizeDivider_forBackwardCompatibility_03_01_2012);
                        dynamics->setDesiredStepSize(bulletStepSize);
                    }
                    //************************************************
                }
                if (theName.compare(SER_VIEWS) == 0)
                {
                    ar >> byteQuantity;
                    pages->serialize(ar);
                    noHit = false;
                }
                if (theName.compare(SER_COLLECTION) == 0)
                { // for backward compatibility 18.11.2020
                    if (CSimFlavor::getBoolVal(18))
                        App::logMsg(sim_verbosity_errors, "Contains collections...");
                    ar >> byteQuantity;
                    CCollection* it = new CCollection(-2);
                    it->serialize(ar);
                    loadedCollectionList.push_back(it);
                    noHit = false;
                }
                if (theName.compare(SER_BUTTON_BLOCK_old) == 0)
                {
                    if (CSimFlavor::getBoolVal(18))
                        App::logMsg(sim_verbosity_errors, "Contains old custom UIs...");
                    if (!App::userSettings->disableOpenGlBasedCustomUi)
                    {
                        ar >> byteQuantity;
                        CButtonBlock* it = new CButtonBlock(1, 1, 10, 10, 0);
                        it->serialize(ar);
                        loadedButtonBlockList.push_back(it);
                        noHit = false;
                    }
                }
                if (theName.compare(SER_LUA_SCRIPT) == 0)
                {
                    ar >> byteQuantity;
                    CScript* it = new CScript(-1);
                    it->serialize(ar);
                    if ((it->getScriptType() == sim_scripttype_jointctrlcallback_old) ||
                        (it->getScriptType() == sim_scripttype_generalcallback_old) ||
                        (it->getScriptType() == sim_scripttype_contactcallback_old))
                    { // joint callback, contact callback and general callback scripts are not supported anymore since
                        // V3.6.1.rev2
                        std::string ml(it->getScriptText());
                        if (it->getScriptType() == sim_scripttype_jointctrlcallback_old)
                            ml = "the file contains a joint control callback script, which is a script type that is "
                                 "not supported anymore (since CoppeliaSim V3.6.1 rev2).\nUse a joint callback "
                                 "function instead. Following the script content:\n" +
                                 ml;
                        if (it->getScriptType() == sim_scripttype_generalcallback_old)
                            ml = "the file contains a general callback script, which is a script type that is not "
                                 "supported anymore (since CoppeliaSim V3.6.1 rev2):\n" +
                                 ml;
                        if (it->getScriptType() == sim_scripttype_contactcallback_old)
                            ml = "the file contains a contact callback script, which is a script type that is not "
                                 "supported anymore (since CoppeliaSim V3.6.1 rev2).\nUse a contact callback functions "
                                 "instead. Following the script content:\n" +
                                 ml;
                        App::logMsg(sim_verbosity_errors, ml.c_str());
                        CScript::destroy(it, false);
                    }
                    else
                        loadedLuaScriptList.push_back(it);
                    noHit = false;
                }
                if (theName.compare(SER_SCENE_CUSTOM_DATA) == 0)
                {
                    ar >> byteQuantity;
                    customSceneData.serializeData(ar, nullptr);
                    noHit = false;
                }
                if (theName.compare(SER_CUSTOMOBJECTS) == 0)
                {
                    ar >> byteQuantity;
                    customObjects->serialize(ar);
                    noHit = false;
                }
                if (theName.compare(SER_SCENE_CUSTOM_DATA_OLD) == 0)
                { // for backward compatibility
                    ar >> byteQuantity;
                    customSceneData_old->serializeData(ar, nullptr, -1);
                    noHit = false;
                    if (customSceneData.getDataCount() == 0)
                        customSceneData_old->initNewFormat(customSceneData, false);
                }
                if (theName.compare(SER_COLLISION) == 0)
                {
                    if (CSimFlavor::getBoolVal(18))
                        App::logMsg(sim_verbosity_errors, "Contains collision objects...");
                    ar >> byteQuantity;
                    CCollisionObject_old* it = new CCollisionObject_old();
                    it->serialize(ar);
                    loadedCollisionList.push_back(it);
                    noHit = false;
                }
                if (theName.compare(SER_DISTANCE) == 0)
                {
                    if (CSimFlavor::getBoolVal(18))
                        App::logMsg(sim_verbosity_errors, "Contains distance objects...");
                    ar >> byteQuantity;
                    CDistanceObject_old* it = new CDistanceObject_old();
                    it->serialize(ar);
                    loadedDistanceList.push_back(it);
                    noHit = false;
                }
                if (theName.compare(SER_IK) == 0)
                {
                    if (CSimFlavor::getBoolVal(18))
                        App::logMsg(sim_verbosity_errors, "Contains IK objects...");
                    ar >> byteQuantity;
                    CIkGroup_old* it = new CIkGroup_old();
                    it->serialize(ar);
                    loadedIkGroupList.push_back(it);
                    noHit = false;
                }
                if (theName == SER_PATH_PLANNING)
                {
                    if (CSimFlavor::getBoolVal(18))
                        App::logMsg(sim_verbosity_errors, "Contains path planning objects...");
                    ar >> byteQuantity;
                    CPathPlanningTask* it = new CPathPlanningTask();
                    it->serialize(ar);
                    pathPlanningTaskList.push_back(it);
                    noHit = false;
                }
                if (noHit)
                    ar.loadUnknownData();
            }
        }
    }
    else
    {
        std::string dummy1;
        bool dummy2;
        if (ar.xmlPushChildNode(SERX_MODEL_THUMBNAIL))
        {
            environment->modelThumbnail_notSerializedHere.serialize(ar);
            ar.xmlPopNode();
            hasThumbnail = true;
        }
        if (ar.xmlPushChildNode(SERX_SCENEOBJECT, false))
        {
            while (true)
            {
                bool dummy2;
                CSceneObject* it = sceneObjects->readSceneObject(ar, "", dummy2);
                if (it != nullptr)
                    loadedObjectList.push_back(it);
                if (!ar.xmlPushSiblingNode(SERX_SCENEOBJECT, false))
                    break;
            }
            ar.xmlPopNode();
        }
        if (ar.xmlPushChildNode(SERX_TEXTURE, false))
        {
            while (true)
            {
                CTextureObject* theTextureData = textures->loadTextureObject(ar, dummy1, dummy2);
                if (theTextureData != nullptr)
                    loadedTextureList.push_back(theTextureData);
                if (!ar.xmlPushSiblingNode(SERX_TEXTURE, false))
                    break;
            }
            ar.xmlPopNode();
        }
        if (ar.xmlPushChildNode(SERX_GHOSTS, isScene))
        {
            ghostObjectCont_old->serialize(ar);
            ar.xmlPopNode();
        }
        if (ar.xmlPushChildNode(SERX_SETTINGS, isScene))
        {
            mainSettings_old->serialize(ar);
            ar.xmlPopNode();
        }
        if (ar.xmlPushChildNode(SERX_ENVIRONMENT, isScene))
        {
            environment->serialize(ar);
            ar.xmlPopNode();
        }
        if (ar.xmlPushChildNode(SERX_DYNAMICS, isScene))
        {
            dynamics->serialize(ar);
            ar.xmlPopNode();
        }
        if (ar.xmlPushChildNode(SERX_SIMULATION, isScene))
        {
            simulation->serialize(ar);
            ar.xmlPopNode();
        }
        if (ar.xmlPushChildNode(SERX_SCENE_CUSTOM_DATA, false))
        {
            customSceneData.serializeData(ar, nullptr);
            ar.xmlPopNode();
        }
        if (ar.xmlPushChildNode(SERX_CUSTOMOBJECTS, false))
        {
            customObjects->serialize(ar);
            ar.xmlPopNode();
        }
        if (ar.xmlPushChildNode(SERX_SCENE_CUSTOM_DATA_OLD, false))
        { // for backward compatibility
            customSceneData_old->serializeData(ar, nullptr, -1);
            ar.xmlPopNode();
            if (customSceneData.getDataCount() == 0)
                customSceneData_old->initNewFormat(customSceneData, false);
        }
        if (ar.xmlPushChildNode(SERX_VIEWS, isScene))
        {
            pages->serialize(ar);
            ar.xmlPopNode();
        }
        if (ar.xmlPushChildNode(SERX_COLLISION, false))
        {
            while (true)
            {
                CCollisionObject_old* it = new CCollisionObject_old();
                it->serialize(ar);
                loadedCollisionList.push_back(it);
                if (!ar.xmlPushSiblingNode(SERX_COLLISION, false))
                    break;
            }
            ar.xmlPopNode();
        }
        if (ar.xmlPushChildNode(SERX_DISTANCE, false))
        {
            while (true)
            {
                CDistanceObject_old* it = new CDistanceObject_old();
                it->serialize(ar);
                loadedDistanceList.push_back(it);
                if (!ar.xmlPushSiblingNode(SERX_DISTANCE, false))
                    break;
            }
            ar.xmlPopNode();
        }
        if (ar.xmlPushChildNode(SERX_COLLECTION, false))
        { // for backward compatibility 18.11.2020
            while (true)
            {
                CCollection* it = new CCollection(-2);
                it->serialize(ar);
                loadedCollectionList.push_back(it);
                if (!ar.xmlPushSiblingNode(SERX_COLLECTION, false))
                    break;
            }
            ar.xmlPopNode();
        }
        if (ar.xmlPushChildNode(SERX_IK, false))
        {
            while (true)
            {
                CIkGroup_old* it = new CIkGroup_old();
                it->serialize(ar);
                loadedIkGroupList.push_back(it);
                if (!ar.xmlPushSiblingNode(SERX_IK, false))
                    break;
            }
            ar.xmlPopNode();
        }
        if (ar.xmlPushChildNode(SERX_LUA_SCRIPT, false))
        {
            while (true)
            {
                CScript* it = new CScript(-1);
                it->serialize(ar);
                loadedLuaScriptList.push_back(it);
                if (!ar.xmlPushSiblingNode(SERX_LUA_SCRIPT, false))
                    break;
            }
            ar.xmlPopNode();
        }
    }

    CMesh::clearTempVerticesIndicesNormalsAndEdges();

    int fileSimVersion = ar.getCoppeliaSimVersionThatWroteThisFile();

    // All object have been loaded and are in:
    // loadedObjectList
    // loadedCollectionList
    // ...
    App::scenes->disableEvents();
    addGeneralObjectsToSceneAndPerformMappings(&loadedObjectList, &loadedCollectionList, &loadedCollisionList,
                                               &loadedDistanceList, &loadedIkGroupList, &pathPlanningTaskList,
                                               &loadedButtonBlockList, &loadedLuaScriptList, loadedTextureList,
                                               loadedDynMaterialList, !isScene, fileSimVersion, forceModelAsCopy);
    std::vector<CSceneObject*> newObjects(loadedObjectList);
    CMesh::clearTempVerticesIndicesNormalsAndEdges();

    appendLoadOperationIssue(-1, nullptr, -1); // clear

    if (!isScene)
    {
        CInterfaceStack* stack = App::scenes->interfaceStackContainer->createStack();
        stack->pushTableOntoStack();

        std::vector<int> hand;
        for (size_t i = 0; i < loadedObjectList.size(); i++)
            hand.push_back(loadedObjectList[i]->getObjectHandle());
        stack->insertKeyHandleArrayIntoStackTable("objectList", hand.data(), hand.size());

        stack->pushTextOntoStack("objects"); // deprecated
        stack->pushInt32ArrayOntoStack(hand.data(), hand.size());
        stack->insertDataIntoStackTable();
        stack->pushTextOntoStack("objectHandles"); // deprecated
        stack->pushTableOntoStack();
        for (size_t i = 0; i < loadedObjectList.size(); i++)
        {
            stack->pushInt32OntoStack(int(i + 1)); // key or index
            stack->pushInt32OntoStack(loadedObjectList[i]->getObjectHandle());
            stack->insertDataIntoStackTable();
        }
        stack->insertDataIntoStackTable();
        // --------------------------------------

        App::scenes->callScripts(sim_syscb_aftercreate, stack, nullptr);
        App::scenes->interfaceStackContainer->destroyStack(stack);
    }

    // Following for backward compatibility for vision sensor filters:
    for (size_t i = 0; i < sceneObjects->getObjectCount(sim_sceneobject_visionsensor); i++)
    {
        CVisionSensor* it = sceneObjects->getVisionSensorFromIndex(i);
        CComposedFilter* cf = it->getComposedFilter();
        std::string txt(cf->scriptEquivalent);
        if (txt.size() > 0)
        {
            cf->scriptEquivalent.clear();
            CScript* script = sceneObjects->embeddedScriptContainer->getScriptFromObjectAttachedTo(sim_scripttype_customization, it->getObjectHandle());
            if (script == nullptr)
            {
                txt = std::string("function sysCall_init()\nend\n\n") + txt;
                script = new CScript(sim_scripttype_customization);
                script->setLang("lua;lua;--;--[=[;--]=]");
                sceneObjects->embeddedScriptContainer->insertScript(script);
                script->setObjectHandleThatScriptIsAttachedTo(it->getObjectHandle());
            }
            std::string t(script->getScriptText());
            t = txt + t;
            script->setScriptText(t.c_str());
        }
    }

    // Following for backward compatibility (Lua script parameters are now attached to objects, and not scripts anymore):
    for (size_t i = 0; i < loadedLuaScriptList.size(); i++)
    {
        CScript* script = sceneObjects->embeddedScriptContainer->getScriptFromHandle(loadedLuaScriptList[i]->getSceneObjectOrNakedScriptHandle());
        if (script != nullptr)
        {
            CUserParameters* params = script->getScriptParametersObject_backCompatibility();
            int obj = script->getObjectHandleThatScriptIsAttachedTo(sim_scripttype_simulation);
            CSceneObject* theObj = sceneObjects->getObjectFromHandle(obj);
            if ((theObj != nullptr) && (params != nullptr))
            {
                if (params->userParamEntries.size() > 0)
                {
                    theObj->setUserScriptParameterObject(params->copyYourself());
                    params->userParamEntries.clear();
                }
            }
        }
    }

    // Following for backward compatibility for script exec priorities:
    if (ar.getCoppeliaSimVersionThatWroteThisFile() < 40400)
    {
        for (size_t i = 0; i < loadedObjectList.size(); i++)
        {
            int p = sceneObjects->embeddedScriptContainer->getEquivalentScriptExecPriority_old(loadedObjectList[i]->getObjectHandle());
            if (p >= sim_scriptexecorder_first)
            {
                CSceneObject* it = sceneObjects->getObjectFromHandle(loadedObjectList[i]->getObjectHandle());
                it->setScriptExecPriority_raw(p);
            }
        }
    }

    // Convert old embedded scripts to script-type objects (or vice-versa):
    if (App::userSettings->scriptConversion == 1)
    { // convert from old to new (except for very old threaded scripts (blue icon)):
        for (size_t i = 0; i < loadedObjectList.size(); i++)
        {
            CScript* nakedScript = sceneObjects->embeddedScriptContainer->getScriptFromObjectAttachedTo(sim_scripttype_customization, loadedObjectList[i]->getObjectHandle());
            if (nakedScript != nullptr)
            {
                sceneObjects->embeddedScriptContainer->extractScript(nakedScript->getSceneObjectOrNakedScriptHandle());
                CScriptObject* scriptObject = new CScriptObject(nakedScript);
                nakedScript->setParentIsProxy(true);
                scriptObject->setVisibilityLayer(0);
                sceneObjects->addObjectToScene(scriptObject, false, false);
                sceneObjects->setObjectParent(scriptObject, loadedObjectList[i], false);
                if (loadedObjectList[i]->getChildCount() == 1)
                {
                    loadedObjectList[i]->setModelBase(true);
                    loadedObjectList[i]->setObjectProperty(loadedObjectList[i]->getObjectProperty() | sim_objectproperty_collapsed);
                }
                sceneObjects->setObjectSequence(scriptObject, 0);
                sceneObjects->setObjectAlias(scriptObject, "autoConvertedScript", false);
                std::string nn("autoConvertedSimulationScript_");
                nn += loadedObjectList[i]->getObjectName_old();
                sceneObjects->setObjectName_old(scriptObject, nn.c_str(), false);
                newObjects.push_back(scriptObject);
            }
            nakedScript = sceneObjects->embeddedScriptContainer->getScriptFromObjectAttachedTo(sim_scripttype_simulation, loadedObjectList[i]->getObjectHandle());
            if (nakedScript != nullptr)
            {
                sceneObjects->embeddedScriptContainer->extractScript(nakedScript->getSceneObjectOrNakedScriptHandle());
                CScriptObject* scriptObject = new CScriptObject(nakedScript);
                nakedScript->setParentIsProxy(true);
                scriptObject->setVisibilityLayer(0);
                sceneObjects->addObjectToScene(scriptObject, false, false);
                sceneObjects->setObjectParent(scriptObject, loadedObjectList[i], false);
                if (loadedObjectList[i]->getChildCount() == 1)
                {
                    loadedObjectList[i]->setModelBase(true);
                    loadedObjectList[i]->setObjectProperty(loadedObjectList[i]->getObjectProperty() | sim_objectproperty_collapsed);
                }
                sceneObjects->setObjectSequence(scriptObject, 0);
                sceneObjects->setObjectAlias(scriptObject, "autoConvertedScript", false);
                std::string nn("autoConvertedCustomizationScript_");
                nn += loadedObjectList[i]->getObjectName_old();
                sceneObjects->setObjectName_old(scriptObject, nn.c_str(), false);
                newObjects.push_back(scriptObject);
            }
        }
    }

    if (App::userSettings->scriptConversion == -1)
    { // convert from new to old:
        std::vector<int> objectsToRemove;
        for (size_t i = 0; i < loadedObjectList.size(); i++)
        {
            CSceneObject* it = loadedObjectList[i];
            if (it->getObjectType() != sim_sceneobject_script)
            {
                int itemDone = 0; // bit 0 simulation script, bit 1 custom. script
                for (size_t j = 0; j < it->getChildCount(); j++)
                {
                    CSceneObject* c = it->getChildFromIndex(j);
                    if (c->getObjectType() == sim_sceneobject_script)
                    {
                        CScriptObject* scriptObject = (CScriptObject*)c;
                        int id = itemDone;
                        if (((itemDone & 1) == 0) && (scriptObject->nakedScript->getScriptType() == sim_scripttype_simulation))
                            itemDone |= 1;
                        if (((itemDone & 2) == 0) && (scriptObject->nakedScript->getScriptType() == sim_scripttype_customization))
                            itemDone |= 2;
                        if (itemDone != id)
                        {
                            scriptObject->nakedScript->setHandle();
                            sceneObjects->embeddedScriptContainer->insertScript(scriptObject->nakedScript);
                            scriptObject->nakedScript->setIsSceneObjectScript(false);
                            scriptObject->nakedScript->setObjectHandleThatScriptIsAttachedTo(it->getObjectHandle());
                            scriptObject->nakedScript = nullptr;
                        }
                        objectsToRemove.push_back(scriptObject->getObjectHandle());
                        for (size_t j = 0; j < newObjects.size(); j++)
                        {
                            if (newObjects[j] == scriptObject)
                            {
                                newObjects.erase(newObjects.begin() + j);
                                break;
                            }
                        }
                    }
                }
            }
        }
        sceneObjects->eraseObjects(&objectsToRemove, false);
    }

    // Enable scripts (we previously didn't want to have them react to object add event, etc., during the load operation)
    sceneObjects->setScriptsTemporarilySuspended(false);
    App::scenes->enableEvents();
    if (!isScene)
    {
        textures->pushGenesisEvents(&loadedTextureList);
        sceneObjects->pushGenesisEvents_someObjects(newObjects); // scene load gets the genesis event anyways
    }
    return true;
}

bool CScene::_loadSimpleXmlSceneOrModel(CSer& ar)
{
    bool retVal = true;
    bool isScene = (ar.getFileType() == CSer::filetype_csim_xml_simplescene_file);
    removeScene_oldIk();
    if (isScene && ar.xmlPushChildNode(SERX_ENVIRONMENT, false))
    {
        environment->serialize(ar);
        ar.xmlPopNode();
    }

    if (isScene && ar.xmlPushChildNode(SERX_SETTINGS, false))
    {
        mainSettings_old->serialize(ar);
        ar.xmlPopNode();
    }

    if (isScene && ar.xmlPushChildNode(SERX_DYNAMICS, false))
    {
        dynamics->serialize(ar);
        ar.xmlPopNode();
    }

    if (isScene && ar.xmlPushChildNode(SERX_SIMULATION, false))
    {
        simulation->serialize(ar);
        ar.xmlPopNode();
    }

    std::vector<CCollection*> allLoadedCollections;
    std::map<std::string, CCollection*> _collectionLoadNamesMap;
    if (ar.xmlPushChildNode(SERX_COLLECTION, false))
    { // for backward compatibility 18.11.2020
        while (true)
        {
            CCollection* it = new CCollection(-2);
            it->serialize(ar);
            allLoadedCollections.push_back(it);
            _collectionLoadNamesMap[it->getCollectionLoadName()] = it;
            if (!ar.xmlPushSiblingNode(SERX_COLLECTION, false))
                break;
        }
        ar.xmlPopNode();
    }

    std::vector<CIkGroup_old*> allLoadedIkGroups;
    if (ar.xmlPushChildNode(SERX_IK, false))
    {
        while (true)
        {
            CIkGroup_old* it = new CIkGroup_old();
            it->serialize(ar);
            allLoadedIkGroups.push_back(it);
            if (!ar.xmlPushSiblingNode(SERX_IK, false))
                break;
        }
        ar.xmlPopNode();
    }

    if (isScene && (sceneObjects->embeddedScriptContainer->getMainScript() == nullptr))
        sceneObjects->embeddedScriptContainer->insertDefaultScript(sim_scripttype_main, false, "lua;lua;--;--[=[;--]=]");

    CCamera* mainCam = nullptr;

    CPose ident;
    ident.setIdentity();
    std::vector<SSimpleXmlSceneObject> simpleXmlObjects;
    sceneObjects->readAndAddToSceneSimpleXmlSceneObjects(ar, nullptr, ident, simpleXmlObjects);

    bool hasAScriptAttached = false;
    std::vector<CSceneObject*> allLoadedObjects;
    for (size_t i = 0; i < simpleXmlObjects.size(); i++)
    {
        CSceneObject* it = simpleXmlObjects[i].object;
        CSceneObject* pit = simpleXmlObjects[i].parentObject;
        CScript* childScript = simpleXmlObjects[i].childScript;
        CScript* customizationScript = simpleXmlObjects[i].customizationScript;
        allLoadedObjects.push_back(it);
        if (it->getObjectType() == sim_sceneobject_camera)
        {
            if ((mainCam == nullptr) || ((CCamera*)it)->getIsMainCamera())
                mainCam = (CCamera*)it;
        }
        sceneObjects->setObjectParent(it, pit, false);
        if (childScript != nullptr)
        { // old scripts
            hasAScriptAttached = true;
            sceneObjects->embeddedScriptContainer->insertScript(childScript);
            childScript->setObjectHandleThatScriptIsAttachedTo(it->getObjectHandle());
        }
        if (customizationScript != nullptr)
        { // old scripts
            hasAScriptAttached = true;
            sceneObjects->embeddedScriptContainer->insertScript(customizationScript);
            customizationScript->setObjectHandleThatScriptIsAttachedTo(it->getObjectHandle());
        }
    }
    if ((mainCam != nullptr) && isScene)
    {
        pages->setUpDefaultPages(true);
#ifdef SIM_WITH_GUI
        CSPage* page = pages->getPage(pages->getActivePageIndex());
        CSView* view = page->getView(0);
        if (view != nullptr)
            view->setLinkedObjectID(mainCam->getObjectHandle(), false);
#endif
    }

    // Now adjust the names:
    int suffixOffset = _getSuffixOffsetForGeneralObjectToAdd(true, &allLoadedObjects, &allLoadedCollections, nullptr,
                                                             nullptr, &allLoadedIkGroups, nullptr, nullptr, nullptr);
    // We add objects to the scene as copies only if we also add at least one associated script and we don't have a
    // scene. Otherwise objects are added and no '#' (or no modified suffix) will appear in their names. Following line
    // summarizes this:
    bool objectIsACopy =
        (hasAScriptAttached &&
         (ar.getFileType() == CSer::filetype_csim_xml_simplemodel_file)); // scenes are not treated like copies!
    std::map<std::string, CSceneObject*> _objectAliasesMap;
    std::map<std::string, CSceneObject*> _objectTempNamesMap;
    for (size_t i = 0; i < allLoadedObjects.size(); i++)
    {
        CSceneObject* it = allLoadedObjects[i];
        _objectAliasesMap[it->getObjectTempAlias()] = it;

        // Old, for backward compatibility:
        // ----------------------------
        _objectTempNamesMap[it->getObjectTempName_old()] = it;
        std::string newObjName = it->getObjectTempName_old();
        if (objectIsACopy)
            newObjName = tt::generateNewName_hash(newObjName.c_str(), suffixOffset);
        else
        {
            if (sceneObjects->getObjectFromName_old(newObjName.c_str()) != nullptr)
            {
                // Following faster with many objects:
                std::string baseName(tt::getNameWithoutSuffixNumber(newObjName.c_str(), false));
                int initialSuffix = tt::getNameSuffixNumber(newObjName.c_str(), false);
                std::vector<int> suffixes;
                std::vector<int> dummyValues;
                for (size_t i = 0; i < sceneObjects->getObjectCount(); i++)
                { //
                    CSceneObject* itt = sceneObjects->getObjectFromIndex(i);
                    std::string baseNameIt(tt::getNameWithoutSuffixNumber(itt->getObjectName_old().c_str(), false));
                    if (baseName.compare(baseNameIt) == 0)
                    {
                        suffixes.push_back(tt::getNameSuffixNumber(itt->getObjectName_old().c_str(), false));
                        dummyValues.push_back(0);
                    }
                }
                tt::orderAscending(suffixes, dummyValues);
                int lastS = -1;
                for (size_t i = 0; i < suffixes.size(); i++)
                {
                    if ((suffixes[i] > initialSuffix) && (suffixes[i] > lastS + 1))
                        break;
                    lastS = suffixes[i];
                }
                newObjName = tt::generateNewName_noHash(baseName.c_str(), lastS + 1 + 1);
            }
        }
        sceneObjects->setObjectName_old(it, newObjName.c_str(), true);

        // Now a similar procedure, but with the alt object names:
        std::string newObjAltName = it->getObjectTempAltName_old();
        if (sceneObjects->getObjectFromAltName_old(newObjAltName.c_str()) != nullptr)
        {
            // Following faster with many objects:
            std::string baseAltName(tt::getNameWithoutSuffixNumber(newObjAltName.c_str(), false));
            int initialSuffix = tt::getNameSuffixNumber(newObjAltName.c_str(), false);
            std::vector<int> suffixes;
            std::vector<int> dummyValues;
            for (size_t i = 0; i < sceneObjects->getObjectCount(); i++)
            {
                CSceneObject* itt = sceneObjects->getObjectFromIndex(i);
                std::string baseAltNameIt(tt::getNameWithoutSuffixNumber(itt->getObjectAltName_old().c_str(), false));
                if (baseAltName.compare(baseAltNameIt) == 0)
                {
                    suffixes.push_back(tt::getNameSuffixNumber(itt->getObjectAltName_old().c_str(), false));
                    dummyValues.push_back(0);
                }
            }
            tt::orderAscending(suffixes, dummyValues);
            int lastS = -1;
            for (size_t i = 0; i < suffixes.size(); i++)
            {
                if ((suffixes[i] > initialSuffix) && (suffixes[i] > lastS + 1))
                    break;
                lastS = suffixes[i];
            }
            newObjAltName = tt::generateNewName_noHash(baseAltName.c_str(), lastS + 1 + 1);
        }
        sceneObjects->setObjectAltName_old(it, newObjAltName.c_str(), true);
        // ----------------------------
    }

    // Old, for backward compatibility when persistent collections & Ik groups are present:
    // -----------------------
    for (size_t i = 0; i < allLoadedCollections.size(); i++)
    {
        CCollection* it = allLoadedCollections[i];
        for (size_t j = 0; j < it->getElementCount(); j++)
        {
            CCollectionElement* el = it->getElementFromIndex(j);
            std::map<std::string, CSceneObject*>::const_iterator elIt =
                _objectTempNamesMap.find(el->getMainObjectTempName());
            if ((el->getMainObjectTempName().size() > 0) && (elIt != _objectTempNamesMap.end()))
                el->setMainObject(elIt->second->getObjectHandle());
            else
            {
                if (el->getElementType() != sim_collectionelement_all)
                {
                    it->removeCollectionElementFromHandle(el->getElementHandle());
                    j--; // reprocess this position
                }
            }
        }
        if (it->getElementCount() > 0)
        {
            collections->addCollectionWithSuffixOffset(it, objectIsACopy, suffixOffset);
            it->actualizeCollection();
        }
        else
        {
            delete it;
            allLoadedCollections.erase(allLoadedCollections.begin() + i);
            i--; // reprocess this position
        }
    }
    for (size_t i = 0; i < allLoadedIkGroups.size(); i++)
    {
        CIkGroup_old* it = allLoadedIkGroups[i];
        for (size_t j = 0; j < it->getIkElementCount(); j++)
        {
            CIkElement_old* el = it->getIkElementFromIndex(j);
            std::map<std::string, CSceneObject*>::const_iterator elIt = _objectTempNamesMap.find(el->getTipLoadName());
            if ((el->getTipLoadName().size() > 0) && (elIt != _objectTempNamesMap.end()))
            {
                el->setTipHandle(elIt->second->getObjectHandle());
                elIt = _objectTempNamesMap.find(el->getBaseLoadName());
                if ((el->getBaseLoadName().size() > 0) && (elIt != _objectTempNamesMap.end()))
                    el->setBase(elIt->second->getObjectHandle());
                elIt = _objectTempNamesMap.find(el->getAltBaseLoadName());
                if ((el->getAltBaseLoadName().size() > 0) && (elIt != _objectTempNamesMap.end()))
                    el->setAlternativeBaseForConstraints(elIt->second->getObjectHandle());
            }
            else
            {
                it->removeIkElement(el->getObjectHandle());
                j = -1; // start the loop over again
            }
        }
        if (it->getIkElementCount() > 0)
            ikGroups_old->addIkGroupWithSuffixOffset(it, objectIsACopy, suffixOffset);
        else
        {
            delete it;
            allLoadedIkGroups.erase(allLoadedIkGroups.begin() + i);
            i--; // reprocess this position
        }
    }
    // -----------------------

    for (size_t i = 0; i < allLoadedObjects.size(); i++)
    {
        CSceneObject* obj = allLoadedObjects[i];
        // Handle dummy-dummy linking:
        if (obj->getObjectType() == sim_sceneobject_dummy)
        {
            CDummy* dummy = (CDummy*)obj;
            std::map<std::string, CSceneObject*>::const_iterator it =
                _objectAliasesMap.find(dummy->getLinkedDummyLoadAlias());
            if ((dummy->getLinkedDummyLoadAlias().size() > 0) && (it != _objectAliasesMap.end()))
                dummy->setLinkedDummyHandle(it->second->getObjectHandle(), true);
            else
            { // for backward compatibility
                if (dummy->getLinkedDummyLoadName_old().size() > 0)
                {
                    it = _objectTempNamesMap.find(dummy->getLinkedDummyLoadName_old());
                    if (it != _objectTempNamesMap.end())
                        dummy->setLinkedDummyHandle(it->second->getObjectHandle(), true);
                }
            }
        }
        // Handle joint-joint linking:
        if (obj->getObjectType() == sim_sceneobject_joint)
        {
            CJoint* joint = (CJoint*)obj;
            std::map<std::string, CSceneObject*>::const_iterator it =
                _objectAliasesMap.find(joint->getDependencyJointLoadAlias());
            if ((joint->getDependencyJointLoadAlias().size() > 0) && (it != _objectAliasesMap.end()))
                joint->setDependencyMasterJointHandle(it->second->getObjectHandle());
            else
            { // for backward compatibility
                if (joint->getDependencyJointLoadName_old().size() > 0)
                {
                    it = _objectTempNamesMap.find(joint->getDependencyJointLoadName_old());
                    if (it != _objectTempNamesMap.end())
                        joint->setDependencyMasterJointHandle(it->second->getObjectHandle());
                }
            }
        }
        // Handle camera tracking:
        if (obj->getObjectType() == sim_sceneobject_camera)
        {
            CCamera* camera = (CCamera*)obj;
            std::map<std::string, CSceneObject*>::const_iterator it =
                _objectAliasesMap.find(camera->getTrackedObjectLoadAlias());
            if ((camera->getTrackedObjectLoadAlias().size() > 0) && (it != _objectAliasesMap.end()))
                camera->setTrackedObjectHandle(it->second->getObjectHandle());
            else
            { // for backward compatibility
                if (camera->getTrackedObjectLoadName_old().size() > 0)
                {
                    it = _objectTempNamesMap.find(camera->getTrackedObjectLoadName_old());
                    if (it != _objectTempNamesMap.end())
                        camera->setTrackedObjectHandle(it->second->getObjectHandle());
                }
            }
        }
        // Handle proximitySensor sensable entity linking:
        if (obj->getObjectType() == sim_sceneobject_proximitysensor)
        {
            CProxSensor* proxSensor = (CProxSensor*)obj;
            std::map<std::string, CSceneObject*>::const_iterator it =
                _objectAliasesMap.find(proxSensor->getSensableObjectLoadAlias());
            if ((proxSensor->getSensableObjectLoadAlias().size() > 0) && (it != _objectAliasesMap.end()))
                proxSensor->setSensableObject(it->second->getObjectHandle());
            else
            { // for backward compatibility
                if (proxSensor->getSensableObjectLoadName_old().size() > 0)
                {
                    it = _objectTempNamesMap.find(proxSensor->getSensableObjectLoadName_old());
                    if (it != _objectTempNamesMap.end())
                        proxSensor->setSensableObject(it->second->getObjectHandle());
                    else
                    {
                        std::map<std::string, CCollection*>::const_iterator itColl =
                            _collectionLoadNamesMap.find(proxSensor->getSensableObjectLoadName_old());
                        if (itColl != _collectionLoadNamesMap.end())
                            proxSensor->setSensableObject(int(itColl->second->getObjectHandle()));
                    }
                }
            }
        }
        // Handle visionSensor renderable entity linking:
        if (obj->getObjectType() == sim_sceneobject_visionsensor)
        {
            CVisionSensor* visionSensor = (CVisionSensor*)obj;
            std::map<std::string, CSceneObject*>::const_iterator it =
                _objectAliasesMap.find(visionSensor->getDetectableEntityLoadAlias());
            if ((visionSensor->getDetectableEntityLoadAlias().size() > 0) && (it != _objectAliasesMap.end()))
                visionSensor->setDetectableEntityHandle(it->second->getObjectHandle());
            else
            { // for backward compatibility
                if (visionSensor->getDetectableEntityLoadName_old().size() > 0)
                {
                    it = _objectTempNamesMap.find(visionSensor->getDetectableEntityLoadName_old());
                    if (it != _objectTempNamesMap.end())
                        visionSensor->setDetectableEntityHandle(it->second->getObjectHandle());
                    else
                    {
                        std::map<std::string, CCollection*>::const_iterator itColl =
                            _collectionLoadNamesMap.find(visionSensor->getDetectableEntityLoadName_old());
                        if (itColl != _collectionLoadNamesMap.end())
                            visionSensor->setDetectableEntityHandle(int(itColl->second->getObjectHandle()));
                    }
                }
            }
        }
    }

    rebuildScene_oldIk();

    // Enable scripts (we previously didn't want to have them react to object add event, etc., during the load operation)
    sceneObjects->setScriptsTemporarilySuspended(false);

    return (retVal);
}

bool CScene::_saveSimpleXmlScene(CSer& ar)
{
    bool retVal = true;
    bool isScene = (ar.getFileType() == CSer::filetype_csim_xml_simplescene_file);

    ar.xmlAddNode_comment(" 'environment' tag: has no effect when loading a model ", false);
    ar.xmlPushNewNode(SERX_ENVIRONMENT);
    environment->serialize(ar);
    ar.xmlPopNode();

    ar.xmlAddNode_comment(" 'settings' tag: has no effect when loading a model ", false);
    ar.xmlPushNewNode(SERX_SETTINGS);
    mainSettings_old->serialize(ar);
    ar.xmlPopNode();

    ar.xmlAddNode_comment(" 'dynamics' tag: has no effect when loading a model ", false);
    ar.xmlPushNewNode(SERX_DYNAMICS);
    dynamics->serialize(ar);
    ar.xmlPopNode();

    ar.xmlAddNode_comment(" 'simulation' tag: has no effect when loading a model ", false);
    ar.xmlPushNewNode(SERX_SIMULATION);
    simulation->serialize(ar);
    ar.xmlPopNode();

    for (size_t i = 0; i < collections->getObjectCount(); i++)
    { // Old:
        ar.xmlPushNewNode(SERX_COLLECTION);
        collections->getObjectFromIndex(i)->serialize(ar);
        ar.xmlPopNode();
    }

    for (size_t i = 0; i < ikGroups_old->getObjectCount(); i++)
    { // Old:
        ar.xmlPushNewNode(SERX_IK);
        ikGroups_old->getObjectFromIndex(i)->serialize(ar);
        ar.xmlPopNode();
    }

    for (size_t i = 0; i < sceneObjects->getOrphanCount(); i++)
        sceneObjects->writeSimpleXmlSceneObjectTree(ar, sceneObjects->getOrphanFromIndex(i));

    return (retVal);
}

void CScene::_getMinAndMaxNameSuffixes(int& smallestSuffix, int& biggestSuffix) const
{
    smallestSuffix = SIM_MAX_INT;
    biggestSuffix = -1;
    int minS, maxS;
    buttonBlockContainer_old->getMinAndMaxNameSuffixes(minS, maxS);
    if (minS < smallestSuffix)
        smallestSuffix = minS;
    if (maxS > biggestSuffix)
        biggestSuffix = maxS;
    sceneObjects->getMinAndMaxNameSuffixes(minS, maxS);
    if (minS < smallestSuffix)
        smallestSuffix = minS;
    if (maxS > biggestSuffix)
        biggestSuffix = maxS;
    collisions_old->getMinAndMaxNameSuffixes(minS, maxS);
    if (minS < smallestSuffix)
        smallestSuffix = minS;
    if (maxS > biggestSuffix)
        biggestSuffix = maxS;
    distances_old->getMinAndMaxNameSuffixes(minS, maxS);
    if (minS < smallestSuffix)
        smallestSuffix = minS;
    if (maxS > biggestSuffix)
        biggestSuffix = maxS;
    collections->getMinAndMaxNameSuffixes(minS, maxS);
    if (minS < smallestSuffix)
        smallestSuffix = minS;
    if (maxS > biggestSuffix)
        biggestSuffix = maxS;
    ikGroups_old->getMinAndMaxNameSuffixes(minS, maxS);
    if (minS < smallestSuffix)
        smallestSuffix = minS;
    if (maxS > biggestSuffix)
        biggestSuffix = maxS;
    pathPlanning_old->getMinAndMaxNameSuffixes(minS, maxS);
    if (minS < smallestSuffix)
        smallestSuffix = minS;
    if (maxS > biggestSuffix)
        biggestSuffix = maxS;
}

int CScene::_getSuffixOffsetForGeneralObjectToAdd(
    bool tempNames, std::vector<CSceneObject*>* loadedObjectList, std::vector<CCollection*>* loadedCollectionList,
    std::vector<CCollisionObject_old*>* loadedCollisionList, std::vector<CDistanceObject_old*>* loadedDistanceList,
    std::vector<CIkGroup_old*>* loadedIkGroupList, std::vector<CPathPlanningTask*>* loadedPathPlanningTaskList,
    std::vector<CButtonBlock*>* loadedButtonBlockList, std::vector<CScript*>* loadedLuaScriptList) const
{
    // 1. We find out about the smallest suffix to paste:
    int smallestSuffix = SIM_MAX_INT;
    // sceneObjects:
    if (loadedObjectList != nullptr)
    {
        for (size_t i = 0; i < loadedObjectList->size(); i++)
        {
            std::string str(loadedObjectList->at(i)->getObjectName_old());
            if (tempNames)
                str = loadedObjectList->at(i)->getObjectTempName_old();
            int s = tt::getNameSuffixNumber(str.c_str(), true);
            if (i == 0)
                smallestSuffix = s;
            else
            {
                if (s < smallestSuffix)
                    smallestSuffix = s;
            }
        }
    }
    // Collections:
    if (loadedCollectionList != nullptr)
    {
        for (size_t i = 0; i < loadedCollectionList->size(); i++)
        {
            int s = tt::getNameSuffixNumber(loadedCollectionList->at(i)->getCollectionName().c_str(), true);
            if (s < smallestSuffix)
                smallestSuffix = s;
        }
    }
    // Collisions:
    if (loadedCollisionList != nullptr)
    {
        for (size_t i = 0; i < loadedCollisionList->size(); i++)
        {
            int s = tt::getNameSuffixNumber(loadedCollisionList->at(i)->getObjectName().c_str(), true);
            if (s < smallestSuffix)
                smallestSuffix = s;
        }
    }
    // Distances:
    if (loadedDistanceList != nullptr)
    {
        for (size_t i = 0; i < loadedDistanceList->size(); i++)
        {
            int s = tt::getNameSuffixNumber(loadedDistanceList->at(i)->getObjectName().c_str(), true);
            if (s < smallestSuffix)
                smallestSuffix = s;
        }
    }
    // IK Groups:
    if (loadedIkGroupList != nullptr)
    {
        for (size_t i = 0; i < loadedIkGroupList->size(); i++)
        {
            int s = tt::getNameSuffixNumber(loadedIkGroupList->at(i)->getObjectName().c_str(), true);
            if (s < smallestSuffix)
                smallestSuffix = s;
        }
    }
    // Path planning tasks:
    if (loadedPathPlanningTaskList != nullptr)
    {
        for (size_t i = 0; i < loadedPathPlanningTaskList->size(); i++)
        {
            int s = tt::getNameSuffixNumber(loadedPathPlanningTaskList->at(i)->getObjectName().c_str(), true);
            if (s < smallestSuffix)
                smallestSuffix = s;
        }
    }
    // 2D Elements:
    if (loadedButtonBlockList != nullptr)
    {
        for (size_t i = 0; i < loadedButtonBlockList->size(); i++)
        {
            int s = tt::getNameSuffixNumber(loadedButtonBlockList->at(i)->getBlockName().c_str(), true);
            if (s < smallestSuffix)
                smallestSuffix = s;
        }
    }

    // 2. Now we find out about the highest suffix among existing objects (already in the scene):
    int biggestSuffix, smallestSuffixDummy;

    _getMinAndMaxNameSuffixes(smallestSuffixDummy, biggestSuffix);
    return (biggestSuffix - smallestSuffix + 1);
}

bool CScene::_canSuffix1BeSetToSuffix2(int suffix1, int suffix2) const
{
    if (!sceneObjects->canSuffix1BeSetToSuffix2(suffix1, suffix2))
        return (false);
    if (!buttonBlockContainer_old->canSuffix1BeSetToSuffix2(suffix1, suffix2))
        return (false);
    if (!collisions_old->canSuffix1BeSetToSuffix2(suffix1, suffix2))
        return (false);
    if (!distances_old->canSuffix1BeSetToSuffix2(suffix1, suffix2))
        return (false);
    if (!collections->canSuffix1BeSetToSuffix2(suffix1, suffix2))
        return (false);
    if (!ikGroups_old->canSuffix1BeSetToSuffix2(suffix1, suffix2))
        return (false);
    if (!pathPlanning_old->canSuffix1BeSetToSuffix2(suffix1, suffix2))
        return (false);
    return (true);
}

void CScene::_setSuffix1ToSuffix2(int suffix1, int suffix2)
{
    sceneObjects->setSuffix1ToSuffix2(suffix1, suffix2);
    buttonBlockContainer_old->setSuffix1ToSuffix2(suffix1, suffix2);
    collisions_old->setSuffix1ToSuffix2(suffix1, suffix2);
    distances_old->setSuffix1ToSuffix2(suffix1, suffix2);
    collections->setSuffix1ToSuffix2(suffix1, suffix2);
    ikGroups_old->setSuffix1ToSuffix2(suffix1, suffix2);
    pathPlanning_old->setSuffix1ToSuffix2(suffix1, suffix2);
}

void CScene::appendLoadOperationIssue(int verbosity, const char* text, int objectId)
{
    if (text == nullptr)
        _loadOperationIssues.clear();
    else
    {
        SLoadOperationIssue issue;
        issue.verbosity = verbosity;
        issue.message = text;
        issue.objectHandle = objectId;
        _loadOperationIssues.push_back(issue);
    }
}

int CScene::getLoadingMapping(const std::map<int, int>* map, int oldVal)
{
    int retVal = -1;
    auto it = map->find(oldVal);
    if (it != map->end())
        retVal = it->second;
    return (retVal);
}

void CScene::registerNewHandle(UID newHandle, int objectType)
{ // we only need to register handles that might have an old handle counterpart
#ifdef USE_INT64_HANDLES
    // select a free, old handle:
    int indexStart = -1;
    int indexEnd = -1;
    if (objectType == sim_objecttype_sceneobject)
    {
        indexStart = SIM_OLDIDSTART_SCENEOBJECT + 10;
        indexEnd = SIM_OLDIDEND_SCENEOBJECT;
    }
    if (objectType == sim_objecttype_collection)
    {
        indexStart = SIM_OLDIDSTART_COLLECTION;
        indexEnd = SIM_OLDIDEND_COLLECTION;
    }
    if (objectType == sim_objecttype_script)
    {
        indexStart = SIM_OLDIDSTART_LUASCRIPT;
        indexEnd = SIM_OLDIDEND_LUASCRIPT;
    }
    if (objectType == sim_objecttype_interfacestack)
    {
        indexStart = SIM_OLDIDSTART_INTERFACESTACK;
        indexEnd = SIM_OLDIDEND_INTERFACESTACK;
    }
    if (objectType == sim_objecttype_texture)
    {
        indexStart = SIM_OLDIDSTART_TEXTURE;
        indexEnd = SIM_OLDIDEND_TEXTURE;
    }
    if (objectType == sim_objecttype_mesh)
    {
        indexStart = SIM_OLDUIDSTART;
        indexEnd = SIM_OLDUIDSTART + ;
    }
    if (indexStart != -1)
    {
        int oldHandle = indexStart;
        while (oldHandles[oldHandle])
        {
            oldHandle++;
            if (oldHandle >= indexEnd)
            { // too many old handles. Should never happen
                oldHandle = -1;
                break;
            }
        }
        if (oldHandle != -1)
        {
            oldHandles[oldHandle] = true;
            oldHandleFromUid[newHandle] = oldHandle;
            uidFromOldHandle[oldHandle] = newHandle;
        }
    }
#endif
}

void CScene::releaseNewHandle(UID newHandle, int objectType /*= -1*/)
{
#ifdef USE_INT64_HANDLES
    if (newHandle >= 0)
    { // release just one
        oldHandleFromUid.erase(newHandle);
        for (auto it = uidFromOldHandle.begin(); it != uidFromOldHandle.end(); ++it)
        {
            if (it->second.uid == newHandle)
            {
                oldHandles[it->first] = false;
                uidFromOldHandle.erase(it->first);
                break;
            }
        }
    }
    else
    { // release all of the same type
        std::vector<UID> newHandlesToRemove;
        std::vector<int> oldHandlesToRemove;
        for (auto it = oldHandleFromUid.begin(); it != oldHandleFromUid.end(); ++it)
        {
            if (it->second.objectType == objectType)
            {
                newHandlesToRemove.push_back(it->first);
                oldHandlesToRemove.push_back(it->second.oldHandle);
            }
        }
        for (size_t i = 0; i < newHandlesToRemove.size(); i++)
            oldHandleFromUid.erase(newHandlesToRemove[i]);
        for (size_t i = 0; i < oldHandlesToRemove.size(); i++)
        {
            oldHandles[oldHandlesToRemove[i]] = false;
            uidFromOldHandle.erase(oldHandlesToRemove[i]);
        }
    }
#endif
}

UID CScene::getNewHandleFromOldHandle(int oldHandle)
{
    UID retVal = oldHandle;
#ifdef USE_INT64_HANDLES
    if (oldHandle >= 0)
    {
        UID handleFlags = oldHandle & sim_handleflag_flagmask;
        oldHandle = oldHandle & sim_handleflag_handlemask;

        auto s = uidFromOldHandle.find(oldHandle);
        if (s != uidFromOldHandle.end())
            retVal = s->second.uid | (handleFlags * 0x100000000);
        else
            retVal = -1;
    }
#endif
    return retVal;
}

int CScene::getOldHandleFromNewHandle(UID newHandle)
{
    int retVal = int(newHandle);
#ifdef USE_INT64_HANDLES
    if (newHandle >= 0)
    {
        UID handleFlags = newHandle & 0x3c0000000000000;
        newHandle = newHandle & 0x03fffffffffffff;
        auto s = oldHandleFromUid.find(newHandle);
        if (s != oldHandleFromUid.end())
            retVal = s->second | int(handleFlags / 0x100000000);
        else
            retVal = -1;
    }
#endif
    return retVal;
}

int CScene::getOldSerializationHandleFromNewHandle(UID newHandle, int objectType)
{
#ifdef USE_INT64_HANDLES
    int retVal = -1;
    auto s = oldSerializationHandleFromUid.find(newHandle);
    if (s != oldSerializationHandleFromUid.end())
        retVal = s->second;
    else
    {
        if (objectType == sim_objecttype_sceneobject)
            retVal = _nextOldSerializationHandle_object++;
        if (objectType == sim_objecttype_collection)
            retVal = _nextOldSerializationHandle_collection++;
        if (objectType == sim_objecttype_script)
            retVal = _nextOldSerializationHandle_script++;
        if (objectType == sim_objecttype_texture)
            retVal = _nextOldSerializationHandle_texture++;
        if (objectType == sim_objecttype_mesh)
            retVal = _nextOldSerializationHandle_mesh++;
        if (retVal != -1)
            oldSerializationHandleFromUid[newHandle] = retVal;
    }
#else
    int retVal = newHandle;
#endif
    return retVal;
}

void CScene::resetOldSerializationHandles()
{
#ifdef USE_INT64_HANDLES
    _nextOldSerializationHandle_object = SIM_OLDIDSTART_SCENEOBJECT + 5000;
    _nextOldSerializationHandle_collection = SIM_OLDIDSTART_COLLECTION + 5000;
    _nextOldSerializationHandle_script = SIM_OLDIDSTART_LUASCRIPT + 5000;
    _nextOldSerializationHandle_texture = SIM_OLDIDSTART_TEXTURE + 5000;
    _nextOldSerializationHandle_mesh = SIM_OLDUIDSTART + 5000;
    oldSerializationHandleFromUid.clear();
#endif
}

int CScene::setBoolProperty_t(int64_t target, const char* ppName, bool pState)
{
    int retVal = sim_propertyret_unknownproperty;

    if (target == sim_handle_scene)
    {
        const char* pName = ppName;
        if (dynamics != nullptr)
            retVal = dynamics->setBoolProperty(pName, pState);
        if ((retVal == sim_propertyret_unknownproperty) && (simulation != nullptr))
            retVal = simulation->setBoolProperty(pName, pState);
        if ((retVal == sim_propertyret_unknownproperty) && (environment != nullptr))
            retVal = environment->setBoolProperty(pName, pState);
        if ((retVal == sim_propertyret_unknownproperty) && (sceneObjects != nullptr))
            retVal = sceneObjects->setBoolProperty_t(-1, pName, pState);
        if (retVal == sim_propertyret_unknownproperty)
        {
        }
    }
    else if (((target >= sim_object_sceneobjectstart) && (target <= sim_object_sceneobjectend)) || (target >= sim_object_variousstart))
    {
        const char* pName = ppName;
        retVal = sceneObjects->setBoolProperty_t(target, pName, pState);
    }
    else if ((target >= sim_object_collectionstart) && (target <= sim_object_collectionend))
    {
    }
    else if ((target >= sim_object_drawingstart) && (target <= sim_object_drawingend))
    {
    }
    else if ((target >= sim_object_customscenestart) && (target < sim_object_customsceneend))
        retVal = customObjects->setBoolProperty_t(target, ppName, pState);
    else
        retVal = sim_propertyret_unknowntarget;
    return retVal;
}

int CScene::getBoolProperty_t(int64_t target, const char* ppName, bool& pState) const
{
    int retVal = sim_propertyret_unknownproperty;

    if (target == sim_handle_scene)
    {
        const char* pName = ppName;
        retVal = Obj::getBoolProperty(ppName, pState);
        if (retVal == sim_propertyret_unknownproperty)
        {
            if (dynamics != nullptr)
                retVal = dynamics->getBoolProperty(pName, pState);
            if ((retVal == sim_propertyret_unknownproperty) && (simulation != nullptr))
                retVal = simulation->getBoolProperty(pName, pState);
            if ((retVal == sim_propertyret_unknownproperty) && (environment != nullptr))
                retVal = environment->getBoolProperty(pName, pState);
            if ((retVal == sim_propertyret_unknownproperty) && (sceneObjects != nullptr))
                retVal = sceneObjects->getBoolProperty_t(-1, pName, pState);
            if (retVal == sim_propertyret_unknownproperty)
            {
            }
        }
    }
    else if (((target >= sim_object_sceneobjectstart) && (target <= sim_object_sceneobjectend)) || (target >= sim_object_variousstart))
    {
        const char* pName = ppName;
        retVal = sceneObjects->getBoolProperty_t(target, pName, pState);
    }
    else if ((target >= sim_object_collectionstart) && (target <= sim_object_collectionend))
    {
        retVal = collections->getBoolProperty_t(target, ppName, pState);
    }
    else if ((target >= sim_object_texturestart) && (target <= sim_object_textureend))
    {
        retVal = textures->getBoolProperty_t(target, ppName, pState);
    }
    else if ((target >= sim_object_drawingstart) && (target <= sim_object_drawingend))
    {
        retVal = drawingCont_old->getBoolProperty_t(target, ppName, pState);
    }
    else if ((target >= sim_object_customscenestart) && (target < sim_object_customsceneend))
        retVal = customObjects->getBoolProperty_t(target, ppName, pState);
    else
        retVal = sim_propertyret_unknowntarget;
    return retVal;
}

int CScene::setIntProperty_t(int64_t target, const char* ppName, int pState)
{
    int retVal = sim_propertyret_unknownproperty;

    if (target == sim_handle_scene)
    {
        const char* pName = ppName;
        if (dynamics != nullptr)
            retVal = dynamics->setIntProperty(pName, pState);
        if ((retVal == sim_propertyret_unknownproperty) && (simulation != nullptr))
            retVal = simulation->setIntProperty(pName, pState);
        if ((retVal == sim_propertyret_unknownproperty) && (environment != nullptr))
            retVal = environment->setIntProperty(pName, pState);
        if ((retVal == sim_propertyret_unknownproperty) && (sceneObjects != nullptr))
            retVal = sceneObjects->setIntProperty_t(-1, pName, pState);
        if (retVal == sim_propertyret_unknownproperty)
        {
        }
    }
    else if (((target >= sim_object_sceneobjectstart) && (target <= sim_object_sceneobjectend)) || (target >= sim_object_variousstart))
    {
        const char* pName = ppName;
        retVal = sceneObjects->setIntProperty_t(target, pName, pState);
    }
    else if ((target >= sim_object_collectionstart) && (target <= sim_object_collectionend))
    {
    }
    else if ((target >= sim_object_drawingstart) && (target <= sim_object_drawingend))
    {
    }
    else if ((target >= sim_object_customscenestart) && (target < sim_object_customsceneend))
        retVal = customObjects->setIntProperty_t(target, ppName, pState);
    else
        retVal = sim_propertyret_unknowntarget;
    return retVal;
}

int CScene::getIntProperty_t(int64_t target, const char* ppName, int& pState) const
{
    int retVal = sim_propertyret_unknownproperty;

    if (target == sim_handle_scene)
    {
        const char* pName = ppName;
        if (dynamics != nullptr)
            retVal = dynamics->getIntProperty(pName, pState);
        if ((retVal == sim_propertyret_unknownproperty) && (simulation != nullptr))
            retVal = simulation->getIntProperty(pName, pState);
        if ((retVal == sim_propertyret_unknownproperty) && (environment != nullptr))
            retVal = environment->getIntProperty(pName, pState);
        if ((retVal == sim_propertyret_unknownproperty) && (sceneObjects != nullptr))
            retVal = sceneObjects->getIntProperty_t(-1, pName, pState);
        if (retVal == sim_propertyret_unknownproperty)
        {
        }
    }
    else if (((target >= sim_object_sceneobjectstart) && (target <= sim_object_sceneobjectend)) || (target >= sim_object_variousstart))
    {
        const char* pName = ppName;
        retVal = sceneObjects->getIntProperty_t(target, pName, pState);
    }
    else if ((target >= sim_object_collectionstart) && (target <= sim_object_collectionend))
    {
    }
    else if ((target >= sim_object_drawingstart) && (target <= sim_object_drawingend))
    {
    }
    else if ((target >= sim_object_customscenestart) && (target < sim_object_customsceneend))
        retVal = customObjects->getIntProperty_t(target, ppName, pState);
    else
        retVal = sim_propertyret_unknowntarget;
    return retVal;
}

int CScene::setLongProperty_t(int64_t target, const char* ppName, int64_t pState)
{
    int retVal = sim_propertyret_unknownproperty;

    if (target == sim_handle_scene)
    {
        const char* pName = ppName;
        /*
        if (dynamicsContainer != nullptr)
            retVal = dynamicsContainer->setLongProperty(pName, pState);
        if ( (retVal == sim_propertyret_unknownproperty) && (simulation != nullptr) )
            retVal = simulation->setLongProperty(pName, pState);
        if ( (retVal == sim_propertyret_unknownproperty) && (environment != nullptr) )
            retVal = environment->setLongProperty(pName, pState);
        if ( (retVal == sim_propertyret_unknownproperty) && (sceneObjects != nullptr) )
            retVal = sceneObjects->setLongProperty_t(-1, pName, pState);
        if ((retVal == sim_propertyret_unknownproperty) && (collections != nullptr))
            retVal = collections->setLongProperty_t(-1, pName, pState);
        if ((retVal == sim_propertyret_unknownproperty) && (drawingCont != nullptr))
            retVal = drawingCont->setLongProperty_t(-1, pName, pState);
        if (retVal == sim_propertyret_unknownproperty)
        {
        }
        */
    }
    else if (((target >= sim_object_sceneobjectstart) && (target <= sim_object_sceneobjectend)) || (target >= sim_object_variousstart))
    {
        const char* pName = ppName;
        retVal = sceneObjects->setLongProperty_t(target, pName, pState);
    }
    else if ((target >= sim_object_collectionstart) && (target <= sim_object_collectionend))
    {
    }
    else if ((target >= sim_object_drawingstart) && (target <= sim_object_drawingend))
    {
    }
    else if ((target >= sim_object_customscenestart) && (target < sim_object_customsceneend))
        retVal = customObjects->setLongProperty_t(target, ppName, pState);
    else
        retVal = sim_propertyret_unknowntarget;
    return retVal;
}

int CScene::getLongProperty_t(int64_t target, const char* ppName, int64_t& pState) const
{
    int retVal = sim_propertyret_unknownproperty;

    if (target == sim_handle_scene)
    {
        retVal = Obj::getLongProperty(ppName, pState);
        if (retVal == sim_propertyret_unknownproperty)
            retVal = environment->getLongProperty(ppName, pState);
    }
    else if (((target >= sim_object_sceneobjectstart) && (target <= sim_object_sceneobjectend)) || (target >= sim_object_variousstart))
    {
        const char* pName = ppName;
        retVal = sceneObjects->getLongProperty_t(target, pName, pState);
    }
    else if ((target >= sim_object_collectionstart) && (target <= sim_object_collectionend))
    {
        retVal = collections->getLongProperty_t(target, ppName, pState);
    }
    else if ((target >= sim_object_texturestart) && (target <= sim_object_textureend))
    {
        retVal = textures->getLongProperty_t(target, ppName, pState);
    }
    else if ((target >= sim_object_drawingstart) && (target <= sim_object_drawingend))
    {
        retVal = drawingCont_old->getLongProperty_t(target, ppName, pState);
    }
    else if ((target >= sim_object_customscenestart) && (target < sim_object_customsceneend))
        retVal = customObjects->getLongProperty_t(target, ppName, pState);
    else
        retVal = sim_propertyret_unknowntarget;
    return retVal;
}

int CScene::setHandleProperty_t(int64_t target, const char* ppName, int64_t pState)
{
    int retVal = sim_propertyret_unknownproperty;

    if (target == sim_handle_scene)
    {
      //const char* pName = ppName;
    }
    else if (((target >= sim_object_sceneobjectstart) && (target <= sim_object_sceneobjectend)) || (target >= sim_object_variousstart))
    {
        const char* pName = ppName;
        retVal = sceneObjects->setHandleProperty_t(target, pName, pState);
    }
    else if ((target >= sim_object_collectionstart) && (target <= sim_object_collectionend))
    {
    }
    else if ((target >= sim_object_drawingstart) && (target <= sim_object_drawingend))
    {
    }
    else if ((target >= sim_object_customscenestart) && (target < sim_object_customsceneend))
        retVal = customObjects->setHandleProperty_t(target, ppName, pState);
    else
        retVal = sim_propertyret_unknowntarget;
    return retVal;
}

int CScene::getHandleProperty_t(int64_t target, const char* ppName, int64_t& pState) const
{
    int retVal = sim_propertyret_unknownproperty;

    if (target == sim_handle_scene)
    {
        retVal = environment->getHandleProperty(ppName, pState);
    }
    else if (((target >= sim_object_sceneobjectstart) && (target <= sim_object_sceneobjectend)) || (target >= sim_object_variousstart))
    {
        retVal = sceneObjects->getHandleProperty_t(target, ppName, pState);
    }
    else if ((target >= sim_object_collectionstart) && (target <= sim_object_collectionend))
    {
        retVal = collections->getHandleProperty_t(target, ppName, pState);
    }
    else if ((target >= sim_object_drawingstart) && (target <= sim_object_drawingend))
    {
        retVal = drawingCont_old->getHandleProperty_t(target, ppName, pState);
    }
    else if ((target >= sim_object_customscenestart) && (target < sim_object_customsceneend))
        retVal = customObjects->getHandleProperty_t(target, ppName, pState);
    else
        retVal = sim_propertyret_unknowntarget;
    return retVal;
}

int CScene::setFloatProperty_t(int64_t target, const char* ppName, double pState)
{
    int retVal = sim_propertyret_unknownproperty;

    if (target == sim_handle_scene)
    {
        const char* pName = ppName;
        if (dynamics != nullptr)
            retVal = dynamics->setFloatProperty(pName, pState);
        if ((retVal == sim_propertyret_unknownproperty) && (simulation != nullptr))
            retVal = simulation->setFloatProperty(pName, pState);
        if ((retVal == sim_propertyret_unknownproperty) && (sceneObjects != nullptr))
            retVal = sceneObjects->setFloatProperty_t(-1, pName, pState);
        if (retVal == sim_propertyret_unknownproperty)
        {
        }
    }
    else if (((target >= sim_object_sceneobjectstart) && (target <= sim_object_sceneobjectend)) || (target >= sim_object_variousstart))
    {
        const char* pName = ppName;
        retVal = sceneObjects->setFloatProperty_t(target, pName, pState);
    }
    else if ((target >= sim_object_collectionstart) && (target <= sim_object_collectionend))
    {
    }
    else if ((target >= sim_object_drawingstart) && (target <= sim_object_drawingend))
    {
    }
    else if ((target >= sim_object_customscenestart) && (target < sim_object_customsceneend))
        retVal = customObjects->setFloatProperty_t(target, ppName, pState);
    else
        retVal = sim_propertyret_unknowntarget;
    return retVal;
}

int CScene::getFloatProperty_t(int64_t target, const char* ppName, double& pState) const
{
    int retVal = sim_propertyret_unknownproperty;

    if (target == sim_handle_scene)
    {
        const char* pName = ppName;
        if (dynamics != nullptr)
            retVal = dynamics->getFloatProperty(pName, pState);
        if ((retVal == sim_propertyret_unknownproperty) && (simulation != nullptr))
            retVal = simulation->getFloatProperty(pName, pState);
        if ((retVal == sim_propertyret_unknownproperty) && (sceneObjects != nullptr))
            retVal = sceneObjects->getFloatProperty_t(-1, pName, pState);
        if (retVal == sim_propertyret_unknownproperty)
        {
        }
    }
    else if (((target >= sim_object_sceneobjectstart) && (target <= sim_object_sceneobjectend)) || (target >= sim_object_variousstart))
    {
        const char* pName = ppName;
        retVal = sceneObjects->getFloatProperty_t(target, pName, pState);
    }
    else if ((target >= sim_object_collectionstart) && (target <= sim_object_collectionend))
    {
    }
    else if ((target >= sim_object_drawingstart) && (target <= sim_object_drawingend))
    {
    }
    else if ((target >= sim_object_customscenestart) && (target < sim_object_customsceneend))
        retVal = customObjects->getFloatProperty_t(target, ppName, pState);
    else
        retVal = sim_propertyret_unknowntarget;
    return retVal;
}

int CScene::setStringProperty_t(int64_t target, const char* ppName, const std::string& pState)
{
    int retVal = sim_propertyret_unknownproperty;

    if (target == sim_handle_scene)
    {
        const char* pName = ppName;
        if (dynamics != nullptr)
            retVal = dynamics->setStringProperty(pName, pState);
        if ((retVal == sim_propertyret_unknownproperty) && (environment != nullptr))
            retVal = environment->setStringProperty(pName, pState);
        if ((retVal == sim_propertyret_unknownproperty) && (sceneObjects != nullptr))
            retVal = sceneObjects->setStringProperty_t(-1, pName, pState);
        if (retVal == sim_propertyret_unknownproperty)
        {
        }
    }
    else if (((target >= sim_object_sceneobjectstart) && (target <= sim_object_sceneobjectend)) || (target >= sim_object_variousstart))
    {
        const char* pName = ppName;
        retVal = sceneObjects->setStringProperty_t(target, pName, pState);
    }
    else if ((target >= sim_object_collectionstart) && (target <= sim_object_collectionend))
    {
    }
    else if ((target >= sim_object_drawingstart) && (target <= sim_object_drawingend))
    {
    }
    else if ((target >= sim_object_customscenestart) && (target < sim_object_customsceneend))
        retVal = customObjects->setStringProperty_t(target, ppName, pState);
    else
        retVal = sim_propertyret_unknowntarget;
    return retVal;
}

int CScene::getStringProperty_t(int64_t target, const char* ppName, std::string& pState) const
{
    int retVal = sim_propertyret_unknownproperty;

    if (target == sim_handle_scene)
    {
        retVal = Obj::getStringProperty(ppName, pState);
        if ((retVal == sim_propertyret_unknownproperty) && (dynamics != nullptr))
            retVal = dynamics->getStringProperty(ppName, pState);
        if ((retVal == sim_propertyret_unknownproperty) && (environment != nullptr))
            retVal = environment->getStringProperty(ppName, pState);
        if ((retVal == sim_propertyret_unknownproperty) && (simulation != nullptr))
            retVal = simulation->getStringProperty(ppName, pState);
        if ((retVal == sim_propertyret_unknownproperty) && (sceneObjects != nullptr))
            retVal = sceneObjects->getStringProperty_t(-1, ppName, pState);
        if ((retVal == sim_propertyret_unknownproperty) && (collections != nullptr))
            retVal = collections->getStringProperty_t(-1, ppName, pState);
        if ((retVal == sim_propertyret_unknownproperty) && (drawingCont_old != nullptr))
            retVal = drawingCont_old->getStringProperty_t(-1, ppName, pState);
        if (retVal == sim_propertyret_unknownproperty)
        {
        }
    }
    else if (((target >= sim_object_sceneobjectstart) && (target <= sim_object_sceneobjectend)) || (target >= sim_object_variousstart))
    {
        const char* pName = ppName;
        retVal = sceneObjects->getStringProperty_t(target, pName, pState);
    }
    else if ((target >= sim_object_collectionstart) && (target <= sim_object_collectionend))
    {
        const char* pName = ppName;
        retVal = collections->getStringProperty_t(target, pName, pState);
    }
    else if ((target >= sim_object_texturestart) && (target <= sim_object_textureend))
        retVal = textures->getStringProperty_t(target, ppName, pState);
    else if ((target >= sim_object_drawingstart) && (target <= sim_object_drawingend))
    {
        const char* pName = ppName;
        retVal = drawingCont_old->getStringProperty_t(target, pName, pState);
    }
    else if ((target >= sim_object_customscenestart) && (target < sim_object_customsceneend))
        retVal = customObjects->getStringProperty_t(target, ppName, pState);
    else
        retVal = sim_propertyret_unknowntarget;
    return retVal;
}

int CScene::setTableProperty_t(int64_t target, const char* ppName, const std::string& pState)
{
    int retVal = sim_propertyret_unknownproperty;

    if (target == sim_handle_scene)
    {
    }
    else if (((target >= sim_object_sceneobjectstart) && (target <= sim_object_sceneobjectend)) || (target >= sim_object_variousstart))
        retVal = sceneObjects->setTableProperty_t(target, ppName, pState);
    else if ((target >= sim_object_collectionstart) && (target <= sim_object_collectionend))
    {
    }
    else if ((target >= sim_object_drawingstart) && (target <= sim_object_drawingend))
    {
    }
    else if ((target >= sim_object_customscenestart) && (target < sim_object_customsceneend))
        retVal = customObjects->setTableProperty_t(target, ppName, pState);
    else
        retVal = sim_propertyret_unknowntarget;
    return retVal;
}

int CScene::getTableProperty_t(int64_t target, const char* ppName, std::string& pState) const
{
    int retVal = sim_propertyret_unknownproperty;

    if (target == sim_handle_scene)
    {
    }
    else if (((target >= sim_object_sceneobjectstart) && (target <= sim_object_sceneobjectend)) || (target >= sim_object_variousstart))
        retVal = sceneObjects->getTableProperty_t(target, ppName, pState);
    else if ((target >= sim_object_collectionstart) && (target <= sim_object_collectionend))
    {
    }
    else if ((target >= sim_object_drawingstart) && (target <= sim_object_drawingend))
    {
    }
    else if ((target >= sim_object_customscenestart) && (target < sim_object_customsceneend))
        retVal = customObjects->getTableProperty_t(target, ppName, pState);
    else
        retVal = sim_propertyret_unknowntarget;
    return retVal;
}

int CScene::setBufferProperty_t(int64_t target, const char* ppName, const std::string& pState)
{
    int retVal = sim_propertyret_unknownproperty;

    if (target == sim_handle_scene)
    {
        const char* pName = ppName;
        std::string pN(pName);
        CCustomData* customDataPtr = nullptr;
        if (utils::replaceSubstringStart(pN, CUSTOMDATAPREFIXDOT, ""))
            customDataPtr = &customSceneData;
        else if (utils::replaceSubstringStart(pN, SIGNALPREFIXDOT, ""))
            customDataPtr = &customSceneData_volatile;
        if (customDataPtr != nullptr)
        {
            if (pN.size() > 0)
            {
                bool diff = customDataPtr->setData(pN.c_str(), pState.data(), pState.size(), true);
                if (diff && App::scenes->getEventsEnabled())
                {
                    CCbor* ev = App::scenes->createObjectChangedEvent(sim_handle_scene, nullptr, false);
                    customDataPtr->appendEventData(pN.c_str(), ev);
                    App::scenes->pushEvent();
                }
                retVal = 1;
            }
        }
    }
    else if (((target >= sim_object_sceneobjectstart) && (target <= sim_object_sceneobjectend)) || (target >= sim_object_variousstart))
    {
        const char* pName = ppName;
        retVal = sceneObjects->setBufferProperty_t(target, pName, pState);
    }
    else if ((target >= sim_object_collectionstart) && (target <= sim_object_collectionend))
    {
    }
    else if ((target >= sim_object_texturestart) && (target <= sim_object_textureend))
    {
    }
    else if ((target >= sim_object_drawingstart) && (target <= sim_object_drawingend))
    {
    }
    else if ((target >= sim_object_customscenestart) && (target < sim_object_customsceneend))
        retVal = customObjects->setBufferProperty_t(target, ppName, pState);
    else
        retVal = sim_propertyret_unknowntarget;
    return retVal;
}

int CScene::getBufferProperty_t(int64_t target, const char* ppName, std::string& pState) const
{
    int retVal = sim_propertyret_unknownproperty;

    if (target == sim_handle_scene)
    {
        const char* pName = ppName;
        std::string pN(pName);
        const CCustomData* customDataPtr = nullptr;
        if (utils::replaceSubstringStart(pN, CUSTOMDATAPREFIXDOT, ""))
            customDataPtr = &customSceneData;
        else if (utils::replaceSubstringStart(pN, SIGNALPREFIXDOT, ""))
            customDataPtr = &customSceneData_volatile;
        if (customDataPtr != nullptr)
        {
            if (pN.size() > 0)
            {
                if (customDataPtr->hasData(pN.c_str(), false, nullptr, false) >= 0)
                {
                    pState = customDataPtr->getData(pN.c_str());
                    retVal = 1;
                }
            }
        }
    }
    else if (((target >= sim_object_sceneobjectstart) && (target <= sim_object_sceneobjectend)) || (target >= sim_object_variousstart))
    {
        const char* pName = ppName;
        retVal = sceneObjects->getBufferProperty_t(target, pName, pState);
    }
    else if ((target >= sim_object_collectionstart) && (target <= sim_object_collectionend))
    {
    }
    else if ((target >= sim_object_texturestart) && (target <= sim_object_textureend))
    {
        retVal = textures->getBufferProperty_t(target, ppName, pState);
    }
    else if ((target >= sim_object_drawingstart) && (target <= sim_object_drawingend))
    {
    }
    else if ((target >= sim_object_customscenestart) && (target < sim_object_customsceneend))
        retVal = customObjects->getBufferProperty_t(target, ppName, pState);
    else
        retVal = sim_propertyret_unknowntarget;
    return retVal;
}

int CScene::setVector3Property_t(int64_t target, const char* ppName, const C3Vector& pState)
{
    int retVal = sim_propertyret_unknownproperty;

    if (target == sim_handle_scene)
    {
        const char* pName = ppName;
        if (dynamics != nullptr)
            retVal = dynamics->setVector3Property(pName, &pState);
        if ((retVal == sim_propertyret_unknownproperty) && (sceneObjects != nullptr))
            retVal = sceneObjects->setVector3Property_t(-1, pName, pState);
        if (retVal == sim_propertyret_unknownproperty)
        {
        }
    }
    else if (((target >= sim_object_sceneobjectstart) && (target <= sim_object_sceneobjectend)) || (target >= sim_object_variousstart))
        retVal = sceneObjects->setVector3Property_t(target, ppName, pState);
    else if ((target >= sim_object_collectionstart) && (target <= sim_object_collectionend))
    {
    }
    else if ((target >= sim_object_drawingstart) && (target <= sim_object_drawingend))
    {
    }
    else if ((target >= sim_object_customscenestart) && (target < sim_object_customsceneend))
        retVal = customObjects->setVector3Property_t(target, ppName, pState);
    else
        retVal = sim_propertyret_unknowntarget;
    return retVal;
}

int CScene::getVector3Property_t(int64_t target, const char* ppName, C3Vector& pState) const
{
    int retVal = sim_propertyret_unknownproperty;

    if (target == sim_handle_scene)
    {
        const char* pName = ppName;
        if (dynamics != nullptr)
            retVal = dynamics->getVector3Property(pName, pState);
        if ((retVal == sim_propertyret_unknownproperty) && (sceneObjects != nullptr))
            retVal = sceneObjects->getVector3Property_t(-1, pName, pState);
        if (retVal == sim_propertyret_unknownproperty)
        {
        }
    }
    else if (((target >= sim_object_sceneobjectstart) && (target <= sim_object_sceneobjectend)) || (target >= sim_object_variousstart))
    {
        const char* pName = ppName;
        retVal = sceneObjects->getVector3Property_t(target, pName, pState);
    }
    else if ((target >= sim_object_collectionstart) && (target <= sim_object_collectionend))
    {
    }
    else if ((target >= sim_object_drawingstart) && (target <= sim_object_drawingend))
    {
    }
    else if ((target >= sim_object_customscenestart) && (target < sim_object_customsceneend))
        retVal = customObjects->getVector3Property_t(target, ppName, pState);
    else
        retVal = sim_propertyret_unknowntarget;
    return retVal;
}

int CScene::setMatrixProperty_t(int64_t target, const char* ppName, const CMatrix& pState)
{
    int retVal = sim_propertyret_unknownproperty;

    if (target == sim_handle_scene)
    {
        if (sceneObjects != nullptr)
            retVal = sceneObjects->setMatrixProperty_t(-1, ppName, pState);
    }
    else if (((target >= sim_object_sceneobjectstart) && (target <= sim_object_sceneobjectend)) || (target >= sim_object_variousstart))
        retVal = sceneObjects->setMatrixProperty_t(target, ppName, pState);
    else if ((target >= sim_object_collectionstart) && (target <= sim_object_collectionend))
    {
    }
    else if ((target >= sim_object_drawingstart) && (target <= sim_object_drawingend))
    {
    }
    else if ((target >= sim_object_customscenestart) && (target < sim_object_customsceneend))
        retVal = customObjects->setMatrixProperty_t(target, ppName, pState);
    else
        retVal = sim_propertyret_unknowntarget;
    return retVal;
}

int CScene::getMatrixProperty_t(int64_t target, const char* ppName, CMatrix& pState) const
{
    int retVal = sim_propertyret_unknownproperty;

    if (target == sim_handle_scene)
    {
        if (sceneObjects != nullptr)
            retVal = sceneObjects->getMatrixProperty_t(-1, ppName, pState);
    }
    else if (((target >= sim_object_sceneobjectstart) && (target <= sim_object_sceneobjectend)) || (target >= sim_object_variousstart))
        retVal = sceneObjects->getMatrixProperty_t(target, ppName, pState);
    else if ((target >= sim_object_collectionstart) && (target <= sim_object_collectionend))
    {
    }
    else if ((target >= sim_object_drawingstart) && (target <= sim_object_drawingend))
    {
    }
    else if ((target >= sim_object_customscenestart) && (target < sim_object_customsceneend))
        retVal = customObjects->getMatrixProperty_t(target, ppName, pState);
    else
        retVal = sim_propertyret_unknowntarget;
    return retVal;
}

int CScene::setQuaternionProperty_t(int64_t target, const char* ppName, const CQuaternion& pState)
{
    int retVal = sim_propertyret_unknownproperty;

    if (target == sim_handle_scene)
    {
        if (sceneObjects != nullptr)
            retVal = sceneObjects->setQuaternionProperty_t(-1, ppName, pState);
        if (retVal == sim_propertyret_unknownproperty)
        {
        }
    }
    else if (((target >= sim_object_sceneobjectstart) && (target <= sim_object_sceneobjectend)) || (target >= sim_object_variousstart))
        retVal = sceneObjects->setQuaternionProperty_t(target, ppName, pState);
    else if ((target >= sim_object_collectionstart) && (target <= sim_object_collectionend))
    {
    }
    else if ((target >= sim_object_drawingstart) && (target <= sim_object_drawingend))
    {
    }
    else if ((target >= sim_object_customscenestart) && (target < sim_object_customsceneend))
        retVal = customObjects->setQuaternionProperty_t(target, ppName, pState);
    else
        retVal = sim_propertyret_unknowntarget;
    return retVal;
}

int CScene::getQuaternionProperty_t(int64_t target, const char* ppName, CQuaternion& pState) const
{
    int retVal = sim_propertyret_unknownproperty;

    if (target == sim_handle_scene)
    {
        const char* pName = ppName;
        if (sceneObjects != nullptr)
            retVal = sceneObjects->getQuaternionProperty_t(-1, pName, pState);
        if (retVal == sim_propertyret_unknownproperty)
        {
        }
    }
    else if (((target >= sim_object_sceneobjectstart) && (target <= sim_object_sceneobjectend)) || (target >= sim_object_variousstart))
    {
        const char* pName = ppName;
        retVal = sceneObjects->getQuaternionProperty_t(target, pName, pState);
    }
    else if ((target >= sim_object_collectionstart) && (target <= sim_object_collectionend))
    {
    }
    else if ((target >= sim_object_drawingstart) && (target <= sim_object_drawingend))
    {
    }
    else if ((target >= sim_object_customscenestart) && (target < sim_object_customsceneend))
        retVal = customObjects->getQuaternionProperty_t(target, ppName, pState);
    else
        retVal = sim_propertyret_unknowntarget;
    return retVal;
}

int CScene::setPoseProperty_t(int64_t target, const char* ppName, const CPose& pState)
{
    int retVal = sim_propertyret_unknownproperty;

    if (target == sim_handle_scene)
    {
        const char* pName = ppName;
        if (sceneObjects != nullptr)
            retVal = sceneObjects->setPoseProperty_t(-1, pName, pState);
        if (retVal == sim_propertyret_unknownproperty)
        {
        }
    }
    else if (((target >= sim_object_sceneobjectstart) && (target <= sim_object_sceneobjectend)) || (target >= sim_object_variousstart))
    {
        const char* pName = ppName;
        retVal = sceneObjects->setPoseProperty_t(target, pName, pState);
    }
    else if ((target >= sim_object_collectionstart) && (target <= sim_object_collectionend))
    {
    }
    else if ((target >= sim_object_drawingstart) && (target <= sim_object_drawingend))
    {
    }
    else if ((target >= sim_object_customscenestart) && (target < sim_object_customsceneend))
        retVal = customObjects->setPoseProperty_t(target, ppName, pState);
    else
        retVal = sim_propertyret_unknowntarget;
    return retVal;
}

int CScene::getPoseProperty_t(int64_t target, const char* ppName, CPose& pState) const
{
    int retVal = sim_propertyret_unknownproperty;

    if (target == sim_handle_scene)
    {
        const char* pName = ppName;
        if (sceneObjects != nullptr)
            retVal = sceneObjects->getPoseProperty_t(-1, pName, pState);
        if (retVal == sim_propertyret_unknownproperty)
        {
        }
    }
    else if (((target >= sim_object_sceneobjectstart) && (target <= sim_object_sceneobjectend)) || (target >= sim_object_variousstart))
    {
        const char* pName = ppName;
        retVal = sceneObjects->getPoseProperty_t(target, pName, pState);
    }
    else if ((target >= sim_object_collectionstart) && (target <= sim_object_collectionend))
    {
    }
    else if ((target >= sim_object_drawingstart) && (target <= sim_object_drawingend))
    {
    }
    else if ((target >= sim_object_customscenestart) && (target < sim_object_customsceneend))
        retVal = customObjects->getPoseProperty_t(target, ppName, pState);
    else
        retVal = sim_propertyret_unknowntarget;
    return retVal;
}

int CScene::setColorProperty_t(int64_t target, const char* ppName, const float* pState)
{
    int retVal = sim_propertyret_unknownproperty;

    if (target == sim_handle_scene)
    {
        const char* pName = ppName;
        if (environment != nullptr)
            retVal = environment->setColorProperty(pName, pState);
        if ((retVal == sim_propertyret_unknownproperty) && (sceneObjects != nullptr))
            retVal = sceneObjects->setColorProperty_t(-1, pName, pState);
        if (retVal == sim_propertyret_unknownproperty)
        {
        }
    }
    else if (((target >= sim_object_sceneobjectstart) && (target <= sim_object_sceneobjectend)) || (target >= sim_object_variousstart))
    {
        const char* pName = ppName;
        retVal = sceneObjects->setColorProperty_t(target, pName, pState);
    }
    else if ((target >= sim_object_collectionstart) && (target <= sim_object_collectionend))
    {
    }
    else if ((target >= sim_object_drawingstart) && (target <= sim_object_drawingend))
    {
    }
    else if ((target >= sim_object_customscenestart) && (target < sim_object_customsceneend))
        retVal = customObjects->setColorProperty_t(target, ppName, pState);
    else
        retVal = sim_propertyret_unknowntarget;
    return retVal;
}

int CScene::getColorProperty_t(int64_t target, const char* ppName, float* pState) const
{
    int retVal = sim_propertyret_unknownproperty;

    if (target == sim_handle_scene)
    {
        const char* pName = ppName;
        if (environment != nullptr)
            retVal = environment->getColorProperty(pName, pState);
        if ((retVal == sim_propertyret_unknownproperty) && (sceneObjects != nullptr))
            retVal = sceneObjects->getColorProperty_t(-1, pName, pState);
        if (retVal == sim_propertyret_unknownproperty)
        {
        }
    }
    else if (((target >= sim_object_sceneobjectstart) && (target <= sim_object_sceneobjectend)) || (target >= sim_object_variousstart))
    {
        const char* pName = ppName;
        retVal = sceneObjects->getColorProperty_t(target, pName, pState);
    }
    else if ((target >= sim_object_collectionstart) && (target <= sim_object_collectionend))
    {
    }
    else if ((target >= sim_object_drawingstart) && (target <= sim_object_drawingend))
    {
    }
    else if ((target >= sim_object_customscenestart) && (target < sim_object_customsceneend))
        retVal = customObjects->getColorProperty_t(target, ppName, pState);
    else
        retVal = sim_propertyret_unknowntarget;
    return retVal;
}

int CScene::setVectorProperty_t(int64_t target, const char* ppName, const std::vector<double>& pState)
{
    int retVal = sim_propertyret_unknownproperty;

    if (target == sim_handle_scene)
    {
        const char* pName = ppName;
      //  if (dynamics != nullptr)
      //      retVal = dynamics->setVectorProperty(pName, pState);
        if ((retVal == sim_propertyret_unknownproperty) && (sceneObjects != nullptr))
            retVal = sceneObjects->setVectorProperty_t(-1, pName, pState);
        if (retVal == sim_propertyret_unknownproperty)
        {
        }
    }
    else if (((target >= sim_object_sceneobjectstart) && (target <= sim_object_sceneobjectend)) || (target >= sim_object_variousstart))
    {
        const char* pName = ppName;
        retVal = sceneObjects->setVectorProperty_t(target, pName, pState);
    }
    else if ((target >= sim_object_collectionstart) && (target <= sim_object_collectionend))
    {
    }
    else if ((target >= sim_object_drawingstart) && (target <= sim_object_drawingend))
    {
    }
    else if ((target >= sim_object_customscenestart) && (target < sim_object_customsceneend))
        retVal = customObjects->setVectorProperty_t(target, ppName, pState);
    else
        retVal = sim_propertyret_unknowntarget;
    return retVal;
}

int CScene::getVectorProperty_t(int64_t target, const char* ppName, std::vector<double>& pState) const
{
    int retVal = sim_propertyret_unknownproperty;

    pState.clear();
    if (target == sim_handle_scene)
    {
        const char* pName = ppName;
    //    if (dynamics != nullptr)
    //        retVal = dynamics->getVectorProperty(pName, pState);
        if ((retVal == sim_propertyret_unknownproperty) && (sceneObjects != nullptr))
            retVal = sceneObjects->getVectorProperty_t(-1, pName, pState);
        if (retVal == sim_propertyret_unknownproperty)
        {
        }
    }
    else if (((target >= sim_object_sceneobjectstart) && (target <= sim_object_sceneobjectend)) || (target >= sim_object_variousstart))
    {
        const char* pName = ppName;
        retVal = sceneObjects->getVectorProperty_t(target, pName, pState);
    }
    else if ((target >= sim_object_collectionstart) && (target <= sim_object_collectionend))
    {
    }
    else if ((target >= sim_object_drawingstart) && (target <= sim_object_drawingend))
    {
    }
    else if ((target >= sim_object_customscenestart) && (target < sim_object_customsceneend))
        retVal = customObjects->getVectorProperty_t(target, ppName, pState);
    else
        retVal = sim_propertyret_unknowntarget;
    return retVal;
}

int CScene::setFloatArrayProperty_t(int64_t target, const char* ppName, const std::vector<double>& pState)
{
    int retVal = sim_propertyret_unknownproperty;

    if (target == sim_handle_scene)
    {
        const char* pName = ppName;
        if (dynamics != nullptr)
            retVal = dynamics->setFloatArrayProperty(pName, pState);
        if ((retVal == sim_propertyret_unknownproperty) && (sceneObjects != nullptr))
            retVal = sceneObjects->setFloatArrayProperty_t(-1, pName, pState);
        if (retVal == sim_propertyret_unknownproperty)
        {
        }
    }
    else if (((target >= sim_object_sceneobjectstart) && (target <= sim_object_sceneobjectend)) || (target >= sim_object_variousstart))
    {
        const char* pName = ppName;
        retVal = sceneObjects->setFloatArrayProperty_t(target, pName, pState);
    }
    else if ((target >= sim_object_collectionstart) && (target <= sim_object_collectionend))
    {
    }
    else if ((target >= sim_object_drawingstart) && (target <= sim_object_drawingend))
    {
    }
    else if ((target >= sim_object_customscenestart) && (target < sim_object_customsceneend))
        retVal = customObjects->setFloatArrayProperty_t(target, ppName, pState);
    else
        retVal = sim_propertyret_unknowntarget;
    return retVal;
}

int CScene::getFloatArrayProperty_t(int64_t target, const char* ppName, std::vector<double>& pState) const
{
    int retVal = sim_propertyret_unknownproperty;

    pState.clear();
    if (target == sim_handle_scene)
    {
        const char* pName = ppName;
        if (dynamics != nullptr)
            retVal = dynamics->getFloatArrayProperty(pName, pState);
        if ((retVal == sim_propertyret_unknownproperty) && (sceneObjects != nullptr))
            retVal = sceneObjects->getFloatArrayProperty_t(-1, pName, pState);
        if (retVal == sim_propertyret_unknownproperty)
        {
        }
    }
    else if (((target >= sim_object_sceneobjectstart) && (target <= sim_object_sceneobjectend)) || (target >= sim_object_variousstart))
    {
        const char* pName = ppName;
        retVal = sceneObjects->getFloatArrayProperty_t(target, pName, pState);
    }
    else if ((target >= sim_object_collectionstart) && (target <= sim_object_collectionend))
    {
    }
    else if ((target >= sim_object_drawingstart) && (target <= sim_object_drawingend))
    {
    }
    else if ((target >= sim_object_customscenestart) && (target < sim_object_customsceneend))
        retVal = customObjects->getFloatArrayProperty_t(target, ppName, pState);
    else
        retVal = sim_propertyret_unknowntarget;
    return retVal;
}

int CScene::setIntArrayProperty_t(int64_t target, const char* ppName, const std::vector<int>& pState)
{
    int retVal = sim_propertyret_unknownproperty;

    if (target == sim_handle_scene)
    {
        const char* pName = ppName;
        if (dynamics != nullptr)
            retVal = dynamics->setIntArrayProperty(pName, pState);
        if ((retVal == sim_propertyret_unknownproperty) && (sceneObjects != nullptr))
            retVal = sceneObjects->setIntArrayProperty_t(-1, pName, pState);
        if (retVal == sim_propertyret_unknownproperty)
        {
        }
    }
    else if (((target >= sim_object_sceneobjectstart) && (target <= sim_object_sceneobjectend)) || (target >= sim_object_variousstart))
    {
        const char* pName = ppName;
        retVal = sceneObjects->setIntArrayProperty_t(target, pName, pState);
    }
    else if ((target >= sim_object_collectionstart) && (target <= sim_object_collectionend))
    {
    }
    else if ((target >= sim_object_drawingstart) && (target <= sim_object_drawingend))
    {
    }
    else if ((target >= sim_object_customscenestart) && (target < sim_object_customsceneend))
        retVal = customObjects->setIntArrayProperty_t(target, ppName, pState);
    else
        retVal = sim_propertyret_unknowntarget;
    return retVal;
}

int CScene::getIntArrayProperty_t(int64_t target, const char* ppName, std::vector<int>& pState) const
{
    int retVal = sim_propertyret_unknownproperty;

    pState.clear();
    if (target == sim_handle_scene)
    {
        const char* pName = ppName;
        if (dynamics != nullptr)
            retVal = dynamics->getIntArrayProperty(pName, pState);
        if ((retVal == sim_propertyret_unknownproperty) && (sceneObjects != nullptr))
            retVal = sceneObjects->getIntArrayProperty_t(-1, pName, pState);
        if (retVal == sim_propertyret_unknownproperty)
        {
        }
    }
    else if (((target >= sim_object_sceneobjectstart) && (target <= sim_object_sceneobjectend)) || (target >= sim_object_variousstart))
    {
        const char* pName = ppName;
        retVal = sceneObjects->getIntArrayProperty_t(target, pName, pState);
    }
    else if ((target >= sim_object_collectionstart) && (target <= sim_object_collectionend))
    {
    }
    else if ((target >= sim_object_drawingstart) && (target <= sim_object_drawingend))
    {
    }
    else if ((target >= sim_object_texturestart) && (target <= sim_object_textureend))
    {
        retVal = textures->getIntArrayProperty_t(target, ppName, pState);
    }
    else if ((target >= sim_object_customscenestart) && (target < sim_object_customsceneend))
        retVal = customObjects->getIntArrayProperty_t(target, ppName, pState);
    else
        retVal = sim_propertyret_unknowntarget;
    return retVal;
}

int CScene::setLongArrayProperty_t(int64_t target, const char* ppName, const std::vector<int64_t>& pState)
{
    int retVal = sim_propertyret_unknownproperty;

    if (target == sim_handle_scene)
    {
        const char* pName = ppName;
        //if (dynamics != nullptr)
        //    retVal = dynamics->setILongArrayProperty(pName, pState);
        if ((retVal == sim_propertyret_unknownproperty) && (sceneObjects != nullptr))
            retVal = sceneObjects->setLongArrayProperty_t(-1, pName, pState);
        if (retVal == sim_propertyret_unknownproperty)
        {
        }
    }
    else if (((target >= sim_object_sceneobjectstart) && (target <= sim_object_sceneobjectend)) || (target >= sim_object_variousstart))
    {
        const char* pName = ppName;
        retVal = sceneObjects->setLongArrayProperty_t(target, pName, pState);
    }
    else if ((target >= sim_object_collectionstart) && (target <= sim_object_collectionend))
    {
    }
    else if ((target >= sim_object_drawingstart) && (target <= sim_object_drawingend))
    {
    }
    else if ((target >= sim_object_customscenestart) && (target < sim_object_customsceneend))
        retVal = customObjects->setLongArrayProperty_t(target, ppName, pState);
    else
        retVal = sim_propertyret_unknowntarget;
    return retVal;
}

int CScene::getLongArrayProperty_t(int64_t target, const char* ppName, std::vector<int64_t>& pState) const
{
    int retVal = sim_propertyret_unknownproperty;

    pState.clear();
    if (target == sim_handle_scene)
    {
        const char* pName = ppName;
        //if (dynamics != nullptr)
        //    retVal = dynamics->getLongArrayProperty(pName, pState);
        if ((retVal == sim_propertyret_unknownproperty) && (sceneObjects != nullptr))
            retVal = sceneObjects->getLongArrayProperty_t(-1, pName, pState);
        if (retVal == sim_propertyret_unknownproperty)
        {
        }
    }
    else if (((target >= sim_object_sceneobjectstart) && (target <= sim_object_sceneobjectend)) || (target >= sim_object_variousstart))
    {
        const char* pName = ppName;
        retVal = sceneObjects->getLongArrayProperty_t(target, pName, pState);
    }
    else if ((target >= sim_object_collectionstart) && (target <= sim_object_collectionend))
    {
    }
    else if ((target >= sim_object_drawingstart) && (target <= sim_object_drawingend))
    {
    }
    else if ((target >= sim_object_customscenestart) && (target < sim_object_customsceneend))
        retVal = customObjects->getLongArrayProperty_t(target, ppName, pState);
    else
        retVal = sim_propertyret_unknowntarget;
    return retVal;
}

int CScene::setHandleArrayProperty_t(int64_t target, const char* ppName, const std::vector<int64_t>& pState)
{
    int retVal = sim_propertyret_unknownproperty;

    if (target == sim_handle_scene)
    {
        const char* pName = ppName;
        if ((retVal == sim_propertyret_unknownproperty) && (sceneObjects != nullptr))
            retVal = sceneObjects->setHandleArrayProperty_t(-1, pName, pState);
        if (retVal == sim_propertyret_unknownproperty)
        {
        }
    }
    else if (((target >= sim_object_sceneobjectstart) && (target <= sim_object_sceneobjectend)) || (target >= sim_object_variousstart))
    {
        const char* pName = ppName;
        retVal = sceneObjects->setHandleArrayProperty_t(target, pName, pState);
    }
    else if ((target >= sim_object_collectionstart) && (target <= sim_object_collectionend))
    {
    }
    else if ((target >= sim_object_texturestart) && (target <= sim_object_textureend))
    {
    }
    else if ((target >= sim_object_drawingstart) && (target <= sim_object_drawingend))
    {
    }
    else if ((target >= sim_object_customscenestart) && (target < sim_object_customsceneend))
        retVal = customObjects->setHandleArrayProperty_t(target, ppName, pState);
    else
        retVal = sim_propertyret_unknowntarget;
    return retVal;
}

int CScene::getHandleArrayProperty_t(int64_t target, const char* ppName, std::vector<int64_t>& pState) const
{
    int retVal = sim_propertyret_unknownproperty;

    pState.clear();
    if (target == sim_handle_scene)
    {
        const char* pName = ppName;
        if ((retVal == sim_propertyret_unknownproperty) && (sceneObjects != nullptr))
            retVal = sceneObjects->getHandleArrayProperty_t(-1, pName, pState);
        if ((retVal == sim_propertyret_unknownproperty) && (collections != nullptr))
            retVal = collections->getHandleArrayProperty_t(-1, pName, pState);
        if ((retVal == sim_propertyret_unknownproperty) && (textures != nullptr))
            retVal = textures->getHandleArrayProperty_t(-1, pName, pState);
        if ((retVal == sim_propertyret_unknownproperty) && (drawingCont_old != nullptr))
            retVal = drawingCont_old->getHandleArrayProperty_t(-1, pName, pState);
        if (retVal == sim_propertyret_unknownproperty)
        {
            if (strcmp(ppName, prop(PropScene::customObjects).name) == 0)
            {
                customObjects->getAllObjectHandles(pState);
                retVal = sim_propertyret_ok;
            }
        }
    }
    else if (((target >= sim_object_sceneobjectstart) && (target <= sim_object_sceneobjectend)) || (target >= sim_object_variousstart))
    {
        const char* pName = ppName;
        retVal = sceneObjects->getHandleArrayProperty_t(target, pName, pState);
    }
    else if ((target >= sim_object_collectionstart) && (target <= sim_object_collectionend))
    {
        const char* pName = ppName;
        retVal = collections->getHandleArrayProperty_t(target, pName, pState);
    }
    else if ((target >= sim_object_texturestart) && (target <= sim_object_textureend))
    {
    }
    else if ((target >= sim_object_drawingstart) && (target <= sim_object_drawingend))
    {
        const char* pName = ppName;
        retVal = drawingCont_old->getHandleArrayProperty_t(target, pName, pState);
    }
    else if ((target >= sim_object_customscenestart) && (target < sim_object_customsceneend))
        retVal = customObjects->getHandleArrayProperty_t(target, ppName, pState);
    else
        retVal = sim_propertyret_unknowntarget;
    return retVal;
}

int CScene::setStringArrayProperty_t(int64_t target, const char* ppName, const std::vector<std::string>& pState)
{
    int retVal = sim_propertyret_unknownproperty;

    if (target == sim_handle_scene)
    {
        const char* pName = ppName;
        if ((retVal == sim_propertyret_unknownproperty) && (sceneObjects != nullptr))
            retVal = sceneObjects->setStringArrayProperty_t(-1, pName, pState);
        if (retVal == sim_propertyret_unknownproperty)
        {
        }
    }
    else if (((target >= sim_object_sceneobjectstart) && (target <= sim_object_sceneobjectend)) || (target >= sim_object_variousstart))
    {
        const char* pName = ppName;
        retVal = sceneObjects->setStringArrayProperty_t(target, pName, pState);
    }
    else if ((target >= sim_object_collectionstart) && (target <= sim_object_collectionend))
    {
    }
    else if ((target >= sim_object_drawingstart) && (target <= sim_object_drawingend))
    {
    }
    else if ((target >= sim_object_customscenestart) && (target < sim_object_customsceneend))
        retVal = customObjects->setStringArrayProperty_t(target, ppName, pState);
    else
        retVal = sim_propertyret_unknowntarget;
    return retVal;
}

int CScene::getStringArrayProperty_t(int64_t target, const char* ppName, std::vector<std::string>& pState) const
{
    int retVal = sim_propertyret_unknownproperty;

    pState.clear();
    if (target == sim_handle_scene)
    {
        const char* pName = ppName;
        retVal = Obj::getStringArrayProperty(ppName, pState);
        if ((retVal == sim_propertyret_unknownproperty) && (sceneObjects != nullptr))
            retVal = sceneObjects->getStringArrayProperty_t(-1, pName, pState);
        if (retVal == sim_propertyret_unknownproperty)
        {
        }

    }
    else if (((target >= sim_object_sceneobjectstart) && (target <= sim_object_sceneobjectend)) || (target >= sim_object_variousstart))
        retVal = sceneObjects->getStringArrayProperty_t(target, ppName, pState);
    else if ((target >= sim_object_collectionstart) && (target <= sim_object_collectionend))
    {
        retVal = collections->getStringArrayProperty_t(target, ppName, pState);
    }
    else if ((target >= sim_object_texturestart) && (target <= sim_object_textureend))
    {
        retVal = textures->getStringArrayProperty_t(target, ppName, pState);
    }
    else if ((target >= sim_object_drawingstart) && (target <= sim_object_drawingend))
    {
        retVal = drawingCont_old->getStringArrayProperty_t(target, ppName, pState);
    }
    else if ((target >= sim_object_customscenestart) && (target < sim_object_customsceneend))
        retVal = customObjects->getStringArrayProperty_t(target, ppName, pState);
    else
        retVal = sim_propertyret_unknowntarget;
    return retVal;
}

int CScene::setMethodProperty_t(int64_t target, const char* ppName, const void* pState)
{
    int retVal = sim_propertyret_unknownproperty;

    if (target == sim_handle_scene)
    {
    }
    else if (((target >= sim_object_sceneobjectstart) && (target <= sim_object_sceneobjectend)) || (target >= sim_object_variousstart))
        retVal = sceneObjects->setMethodProperty_t(target, ppName, pState);
    else if ((target >= sim_object_collectionstart) && (target <= sim_object_collectionend))
    {
    }
    else if ((target >= sim_object_drawingstart) && (target <= sim_object_drawingend))
    {
    }
    else if ((target >= sim_object_customscenestart) && (target < sim_object_customsceneend))
        retVal = customObjects->setMethodProperty_t(target, ppName, pState);
    else
        retVal = sim_propertyret_unknowntarget;
    return retVal;
}

int CScene::getMethodProperty_t(int64_t target, const char* ppName, void*& pState) const
{
    int retVal = sim_propertyret_unknownproperty;

    if (target == sim_handle_scene)
    {
    }
    else if (((target >= sim_object_sceneobjectstart) && (target <= sim_object_sceneobjectend)) || (target >= sim_object_variousstart))
        retVal = sceneObjects->getMethodProperty_t(target, ppName, pState);
    else if ((target >= sim_object_collectionstart) && (target <= sim_object_collectionend))
    {
    }
    else if ((target >= sim_object_drawingstart) && (target <= sim_object_drawingend))
    {
    }
    else if ((target >= sim_object_customscenestart) && (target < sim_object_customsceneend))
        retVal = customObjects->getMethodProperty_t(target, ppName, pState);
    else
        retVal = sim_propertyret_unknowntarget;
    return retVal;
}

int CScene::setMethodProperty_t(int64_t target, const char* ppName, const std::string& pState)
{
    int retVal = sim_propertyret_unknownproperty;

    if (target == sim_handle_scene)
    {
    }
    else if (((target >= sim_object_sceneobjectstart) && (target <= sim_object_sceneobjectend)) || (target >= sim_object_variousstart))
        retVal = sceneObjects->setMethodProperty_t(target, ppName, pState);
    else if ((target >= sim_object_collectionstart) && (target <= sim_object_collectionend))
    {
    }
    else if ((target >= sim_object_drawingstart) && (target <= sim_object_drawingend))
    {
    }
    else if ((target >= sim_object_customscenestart) && (target < sim_object_customsceneend))
        retVal = customObjects->setMethodProperty_t(target, ppName, pState);
    else
        retVal = sim_propertyret_unknowntarget;
    return retVal;
}

int CScene::getMethodProperty_t(int64_t target, const char* ppName, std::string& pState) const
{
    int retVal = sim_propertyret_unknownproperty;

    if (target == sim_handle_scene)
    {
    }
    else if (((target >= sim_object_sceneobjectstart) && (target <= sim_object_sceneobjectend)) || (target >= sim_object_variousstart))
        retVal = sceneObjects->getMethodProperty_t(target, ppName, pState);
    else if ((target >= sim_object_collectionstart) && (target <= sim_object_collectionend))
    {
    }
    else if ((target >= sim_object_drawingstart) && (target <= sim_object_drawingend))
    {
    }
    else if ((target >= sim_object_customscenestart) && (target < sim_object_customsceneend))
        retVal = customObjects->getMethodProperty_t(target, ppName, pState);
    else
        retVal = sim_propertyret_unknowntarget;
    return retVal;
}

int CScene::removeProperty_t(int64_t target, const char* ppName)
{
    int retVal = sim_propertyret_unknownproperty;

    if (target == sim_handle_scene)
    {
        const char* pName = ppName;
        std::string pN(pName);
        if (utils::replaceSubstringStart(pN, CUSTOMDATAPREFIXDOT, ""))
        {
            if (pN.size() > 0)
            {
                int tp = customSceneData.hasData(pN.c_str(), false, nullptr, true);
                if (tp >= 0)
                {
                    bool diff = customSceneData.clearData((propertyStrings[tp] + pN).c_str());
                    if (diff && App::scenes->getEventsEnabled())
                    {
                        CCbor* ev = App::scenes->createObjectChangedEvent(sim_handle_scene, nullptr, false);
                        customSceneData.appendEventData(pN.c_str(), ev, true);
                        App::scenes->pushEvent();
                    }
                    retVal = 1;
                }
            }
        }
        else if (utils::replaceSubstringStart(pN, SIGNALPREFIXDOT, ""))
        {
            if (pN.size() > 0)
            {
                int tp = customSceneData_volatile.hasData(pN.c_str(), false, nullptr, true);
                if (tp >= 0)
                {
                    bool diff = customSceneData_volatile.clearData((propertyStrings[tp] + pN).c_str());
                    if (diff && App::scenes->getEventsEnabled())
                    {
                        CCbor* ev = App::scenes->createObjectChangedEvent(sim_handle_scene, nullptr, false);
                        customSceneData_volatile.appendEventData(pN.c_str(), ev, true);
                        App::scenes->pushEvent();
                    }
                    retVal = 1;
                }
            }
        }
    }
    else if (((target >= sim_object_sceneobjectstart) && (target <= sim_object_sceneobjectend)) || (target >= sim_object_variousstart))
    {
        const char* pName = ppName;
        retVal = sceneObjects->removeProperty_t(target, pName);
    }
    else if ((target >= sim_object_collectionstart) && (target <= sim_object_collectionend))
    {
    }
    else if ((target >= sim_object_drawingstart) && (target <= sim_object_drawingend))
    {
    }
    else if ((target >= sim_object_customscenestart) && (target < sim_object_customsceneend))
        retVal = customObjects->removeProperty_t(target, ppName);
    else
        retVal = sim_propertyret_unknowntarget;
    return retVal;
}

int CScene::getPropertyName_t(int64_t target, int& index, std::string& pName, std::string& appartenance, int excludeFlags) const
{
    int retVal = sim_propertyret_unknownproperty;

    if (target == sim_handle_scene)
    {
        retVal = Obj::getPropertyName(index, pName, appartenance, excludeFlags);
        if (retVal == sim_propertyret_unknownproperty)
        {
            appartenance = _objectTypeStr;
            if ((retVal == sim_propertyret_unknownproperty) && (App::scene->dynamics != nullptr))
                retVal = App::scene->dynamics->getPropertyName(index, pName, excludeFlags);
            if ((retVal == sim_propertyret_unknownproperty) && (App::scene->simulation != nullptr))
                retVal = App::scene->simulation->getPropertyName(index, pName, excludeFlags);
            if ((retVal == sim_propertyret_unknownproperty) && (App::scene->environment != nullptr))
                retVal = App::scene->environment->getPropertyName(index, pName, excludeFlags);
            if (retVal == sim_propertyret_unknownproperty)
                retVal = sceneObjects->getPropertyName_t(-1, index, pName, appartenance, excludeFlags);
            if (retVal == sim_propertyret_unknownproperty)
            {
                if (customSceneData.getPropertyName(index, pName, excludeFlags))
                {
                    pName = CUSTOMDATAPREFIXDOT + pName;
                    retVal = 1;
                }
                else if (customSceneData_volatile.getPropertyName(index, pName, excludeFlags))
                {
                    pName = SIGNALPREFIXDOT + pName;
                    retVal = 1;
                }
            }
            if (retVal == sim_propertyret_unknownproperty)
                retVal = collections->getPropertyName_t(-1, index, pName, appartenance, excludeFlags);
            if (retVal == sim_propertyret_unknownproperty)
                retVal = drawingCont_old->getPropertyName_t(-1, index, pName, appartenance, excludeFlags);
        }
    }
    else if (((target >= sim_object_sceneobjectstart) && (target <= sim_object_sceneobjectend)) || (target >= sim_object_variousstart))
    {
        retVal = sceneObjects->getPropertyName_t(target, index, pName, appartenance, excludeFlags);
    }
    else if ((target >= sim_object_collectionstart) && (target <= sim_object_collectionend))
    {
        retVal = collections->getPropertyName_t(target, index, pName, appartenance, excludeFlags);
    }
    else if ((target >= sim_object_texturestart) && (target <= sim_object_textureend))
    {
        retVal = textures->getPropertyName_t(target, index, pName, appartenance, excludeFlags);
    }
    else if ((target >= sim_object_drawingstart) && (target <= sim_object_drawingend))
    {
        retVal = drawingCont_old->getPropertyName_t(target, index, pName, appartenance, excludeFlags);
    }
    else if ((target >= sim_object_customscenestart) && (target < sim_object_customsceneend))
        retVal = customObjects->getPropertyName_t(target, index, pName, appartenance, excludeFlags);
    else
        retVal = sim_propertyret_unknowntarget;
    return retVal;
}

int CScene::getPropertyInfo_t(int64_t target, const char* ppName, int& info, std::string& infoTxt) const
{
    int retVal = sim_propertyret_unknownproperty;

    if (target == sim_handle_scene)
    {
        const char* pName = ppName;
        retVal = Obj::getPropertyInfo(ppName, info, infoTxt);
        if ((retVal == sim_propertyret_unknownproperty) && (App::scene->dynamics != nullptr))
            retVal = App::scene->dynamics->getPropertyInfo(pName, info, infoTxt);
        if ((retVal == sim_propertyret_unknownproperty) && (App::scene->simulation != nullptr))
            retVal = App::scene->simulation->getPropertyInfo(pName, info, infoTxt);
        if ((retVal == sim_propertyret_unknownproperty) && (App::scene->environment != nullptr))
            retVal = App::scene->environment->getPropertyInfo(pName, info, infoTxt);
        if (retVal == sim_propertyret_unknownproperty)
            retVal = sceneObjects->getPropertyInfo_t(-1, pName, info, infoTxt);
        if (retVal == sim_propertyret_unknownproperty)
        {
            std::string pN(pName);
            if (utils::replaceSubstringStart(pN, CUSTOMDATAPREFIXDOT, ""))
            {
                if (pN.size() > 0)
                {
                    int s;
                    retVal = customSceneData.hasData(pN.c_str(), true, &s, true);
                    if (retVal >= sim_propertytype_start)
                    {
                        if (retVal != sim_propertytype_group)
                        {
                            info = CUSTOMDATAFLAGS;
                            if (s > LARGE_PROPERTY_SIZE)
                                info = info | sim_propertyinfo_largedata;
                        }
                        else
                            info = SIM_PROPERTYINFO_GROUP;
                        infoTxt = "";
                    }
                }
            }
            else if (utils::replaceSubstringStart(pN, SIGNALPREFIXDOT, ""))
            {
                if (pN.size() > 0)
                {
                    int s;
                    retVal = customSceneData_volatile.hasData(pN.c_str(), true, &s, true);
                    if (retVal >= sim_propertytype_start)
                    {
                        if (retVal != sim_propertytype_group)
                        {
                            info = SIGNALFLAGS;
                            if (s > LARGE_PROPERTY_SIZE)
                                info = info | sim_propertyinfo_largedata;
                        }
                        else
                            info = SIM_PROPERTYINFO_GROUP;
                        infoTxt = "";
                    }
                }
            }
        }
        if (retVal == sim_propertyret_unknownproperty)
            retVal = collections->getPropertyInfo_t(-1, pName, info, infoTxt);
        if (retVal == sim_propertyret_unknownproperty)
            retVal = drawingCont_old->getPropertyInfo_t(-1, pName, info, infoTxt);
    }
    else if (((target >= sim_object_sceneobjectstart) && (target <= sim_object_sceneobjectend)) || (target >= sim_object_variousstart))
        retVal = sceneObjects->getPropertyInfo_t(target, ppName, info, infoTxt);
    else if ((target >= sim_object_collectionstart) && (target <= sim_object_collectionend))
        retVal = collections->getPropertyInfo_t(target, ppName, info, infoTxt);
    else if ((target >= sim_object_texturestart) && (target <= sim_object_textureend))
        retVal = textures->getPropertyInfo_t(target, ppName, info, infoTxt);
    else if ((target >= sim_object_drawingstart) && (target <= sim_object_drawingend))
        retVal = drawingCont_old->getPropertyInfo_t(target, ppName, info, infoTxt);
    else if ((target >= sim_object_customscenestart) && (target < sim_object_customsceneend))
        retVal = customObjects->getPropertyInfo_t(target, ppName, info, infoTxt);
    else
        retVal = sim_propertyret_unknowntarget;
    return retVal;
}

int CScene::setPropertyInfo_t(int64_t target, const char* pName, int info, const char* infoTxt)
{
    int retVal = sim_propertyret_unknownproperty;

    if (target == sim_handle_scene)
        retVal = sim_propertyret_unavailable;
    else if (((target >= sim_object_sceneobjectstart) && (target <= sim_object_sceneobjectend)) || (target >= sim_object_variousstart))
        retVal = sceneObjects->setPropertyInfo_t(target, pName, info, infoTxt);
    else if ((target >= sim_object_collectionstart) && (target <= sim_object_collectionend))
        retVal = sim_propertyret_unavailable;
    else if ((target >= sim_object_texturestart) && (target <= sim_object_textureend))
        retVal = sim_propertyret_unavailable;
    else if ((target >= sim_object_drawingstart) && (target <= sim_object_drawingend))
        retVal = sim_propertyret_unavailable;
    else if ((target >= sim_object_customscenestart) && (target < sim_object_customsceneend))
        retVal = customObjects->setPropertyInfo_t(target, pName, info, infoTxt);
    else
        retVal = sim_propertyret_unknowntarget;
    return retVal;
}


#ifdef SIM_WITH_GUI
void CScene::renderYourGeneralObject3DStuff_beforeRegularObjects(CViewableBase* renderingObject, int displayAttrib,
                                                                 int windowSize[2], double verticalViewSizeOrAngle,
                                                                 bool perspective)
{
    distances_old->renderYour3DStuff(renderingObject, displayAttrib);
    drawingCont_old->renderYour3DStuff_nonTransparent(renderingObject, displayAttrib);
    pointCloudCont_old->renderYour3DStuff_nonTransparent(renderingObject, displayAttrib);
    ghostObjectCont_old->renderYour3DStuff_nonTransparent(renderingObject, displayAttrib);
    bannerCont_old->renderYour3DStuff_nonTransparent(renderingObject, displayAttrib, windowSize, verticalViewSizeOrAngle,
                                                     perspective);
    dynamics->renderYour3DStuff(renderingObject, displayAttrib);
}

void CScene::renderYourGeneralObject3DStuff_afterRegularObjects(CViewableBase* renderingObject, int displayAttrib,
                                                                int windowSize[2], double verticalViewSizeOrAngle,
                                                                bool perspective)
{
    drawingCont_old->renderYour3DStuff_transparent(renderingObject, displayAttrib);
    pointCloudCont_old->renderYour3DStuff_transparent(renderingObject, displayAttrib);
    ghostObjectCont_old->renderYour3DStuff_transparent(renderingObject, displayAttrib);
    bannerCont_old->renderYour3DStuff_transparent(renderingObject, displayAttrib, windowSize, verticalViewSizeOrAngle,
                                                  perspective);
}

void CScene::renderYourGeneralObject3DStuff_onTopOfRegularObjects(CViewableBase* renderingObject, int displayAttrib,
                                                                  int windowSize[2], double verticalViewSizeOrAngle,
                                                                  bool perspective)
{
    for (size_t i = 0; i < sceneObjects->getObjectCount(sim_sceneobject_marker); i++)
    {
        CMarker* it = sceneObjects->getMarkerFromIndex(i);
        it->displayOverlay(renderingObject, displayAttrib);
    }
    drawingCont_old->renderYour3DStuff_overlay(renderingObject, displayAttrib);
    pointCloudCont_old->renderYour3DStuff_overlay(renderingObject, displayAttrib);
    ghostObjectCont_old->renderYour3DStuff_overlay(renderingObject, displayAttrib);
    bannerCont_old->renderYour3DStuff_overlay(renderingObject, displayAttrib, windowSize, verticalViewSizeOrAngle,
                                              perspective);
    collisions_old->renderYour3DStuff(renderingObject, displayAttrib);
    dynamics->renderYour3DStuff_overlay(renderingObject, displayAttrib);
}
#endif
