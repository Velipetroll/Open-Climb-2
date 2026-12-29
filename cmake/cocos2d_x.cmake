# Native Cocos2d-x 3.7 Static Engine Target (hcr2_cocos2d) for MSYS2 Clang64 & Linux

set(COCOS2DX_ROOT "${CMAKE_SOURCE_DIR}/third_party/cocos2d-x")

pkg_check_modules(CC_GLFW3      REQUIRED glfw3)
pkg_check_modules(CC_GLEW       REQUIRED glew)
pkg_check_modules(CC_FREETYPE   REQUIRED freetype2)
pkg_check_modules(CC_PNG        REQUIRED libpng16)
pkg_check_modules(CC_JPEG       REQUIRED libjpeg)
pkg_check_modules(CC_WEBP       REQUIRED libwebp)
pkg_check_modules(CC_TIFF       REQUIRED libtiff-4)
pkg_check_modules(CC_CURL       REQUIRED libcurl)
pkg_check_modules(CC_ZLIB       REQUIRED zlib)
pkg_check_modules(CC_OPENAL     REQUIRED openal)
pkg_check_modules(CC_VORBISFILE REQUIRED vorbisfile)
pkg_check_modules(CC_OGG        REQUIRED ogg)
pkg_check_modules(CC_MPG123     REQUIRED libmpg123)
pkg_check_modules(CC_JSONCPP    REQUIRED jsoncpp)

if(UNIX AND NOT APPLE)
    pkg_check_modules(CC_GL         REQUIRED gl)
    pkg_check_modules(CC_FONTCONFIG REQUIRED fontconfig)
    pkg_check_modules(CC_X11        REQUIRED x11)
    find_path(CC_GLFW_INCLUDE_DIR NAMES glfw3.h PATH_SUFFIXES GLFW REQUIRED)
endif()

set(HCR2_COCOS2D_SOURCES
    "${COCOS2DX_ROOT}/cocos/cocos2d.cpp"

    # base
    "${COCOS2DX_ROOT}/cocos/base/CCAsyncTaskPool.cpp"
    "${COCOS2DX_ROOT}/cocos/base/CCAutoreleasePool.cpp"
    "${COCOS2DX_ROOT}/cocos/base/CCConfiguration.cpp"
    "${COCOS2DX_ROOT}/cocos/base/CCConsole.cpp"
    "${COCOS2DX_ROOT}/cocos/base/CCController.cpp"
    "${COCOS2DX_ROOT}/cocos/base/CCData.cpp"
    "${COCOS2DX_ROOT}/cocos/base/CCDataVisitor.cpp"
    "${COCOS2DX_ROOT}/cocos/base/CCNinePatchImageParser.cpp"
    "${COCOS2DX_ROOT}/cocos/base/CCDirector.cpp"
    "${COCOS2DX_ROOT}/cocos/base/CCEvent.cpp"
    "${COCOS2DX_ROOT}/cocos/base/CCEventAcceleration.cpp"
    "${COCOS2DX_ROOT}/cocos/base/CCEventController.cpp"
    "${COCOS2DX_ROOT}/cocos/base/CCEventCustom.cpp"
    "${COCOS2DX_ROOT}/cocos/base/CCEventDispatcher.cpp"
    "${COCOS2DX_ROOT}/cocos/base/CCEventFocus.cpp"
    "${COCOS2DX_ROOT}/cocos/base/CCEventKeyboard.cpp"
    "${COCOS2DX_ROOT}/cocos/base/CCEventListener.cpp"
    "${COCOS2DX_ROOT}/cocos/base/CCEventListenerAcceleration.cpp"
    "${COCOS2DX_ROOT}/cocos/base/CCEventListenerController.cpp"
    "${COCOS2DX_ROOT}/cocos/base/CCEventListenerCustom.cpp"
    "${COCOS2DX_ROOT}/cocos/base/CCEventListenerFocus.cpp"
    "${COCOS2DX_ROOT}/cocos/base/CCEventListenerKeyboard.cpp"
    "${COCOS2DX_ROOT}/cocos/base/CCEventListenerMouse.cpp"
    "${COCOS2DX_ROOT}/cocos/base/CCEventListenerTouch.cpp"
    "${COCOS2DX_ROOT}/cocos/base/CCEventMouse.cpp"
    "${COCOS2DX_ROOT}/cocos/base/CCEventTouch.cpp"
    "${COCOS2DX_ROOT}/cocos/base/CCIMEDispatcher.cpp"
    "${COCOS2DX_ROOT}/cocos/base/CCNS.cpp"
    "${COCOS2DX_ROOT}/cocos/base/CCProfiling.cpp"
    "${COCOS2DX_ROOT}/cocos/base/CCProperties.cpp"
    "${COCOS2DX_ROOT}/cocos/base/CCRef.cpp"
    "${COCOS2DX_ROOT}/cocos/base/CCScheduler.cpp"
    "${COCOS2DX_ROOT}/cocos/base/CCScriptSupport.cpp"
    "${COCOS2DX_ROOT}/cocos/base/CCTouch.cpp"
    "${COCOS2DX_ROOT}/cocos/base/CCUserDefault.cpp"
    "${COCOS2DX_ROOT}/cocos/base/CCValue.cpp"
    "${COCOS2DX_ROOT}/cocos/base/ObjectFactory.cpp"
    "${COCOS2DX_ROOT}/cocos/base/TGAlib.cpp"
    "${COCOS2DX_ROOT}/cocos/base/ZipUtils.cpp"
    "${COCOS2DX_ROOT}/cocos/base/allocator/CCAllocatorDiagnostics.cpp"
    "${COCOS2DX_ROOT}/cocos/base/allocator/CCAllocatorGlobal.cpp"
    "${COCOS2DX_ROOT}/cocos/base/allocator/CCAllocatorGlobalNewDelete.cpp"
    "${COCOS2DX_ROOT}/cocos/base/atitc.cpp"
    "${COCOS2DX_ROOT}/cocos/base/base64.cpp"
    "${COCOS2DX_ROOT}/cocos/base/ccCArray.cpp"
    "${COCOS2DX_ROOT}/cocos/base/ccFPSImages.c"
    "${COCOS2DX_ROOT}/cocos/base/ccRandom.cpp"
    "${COCOS2DX_ROOT}/cocos/base/ccTypes.cpp"
    "${COCOS2DX_ROOT}/cocos/base/ccUTF8.cpp"
    "${COCOS2DX_ROOT}/cocos/base/ccUtils.cpp"
    "${COCOS2DX_ROOT}/cocos/base/etc1.cpp"
    "${COCOS2DX_ROOT}/cocos/base/pvr.cpp"
    "${COCOS2DX_ROOT}/cocos/base/s3tc.cpp"

    # math
    "${COCOS2DX_ROOT}/cocos/math/CCAffineTransform.cpp"
    "${COCOS2DX_ROOT}/cocos/math/CCGeometry.cpp"
    "${COCOS2DX_ROOT}/cocos/math/CCVertex.cpp"
    "${COCOS2DX_ROOT}/cocos/math/Mat4.cpp"
    "${COCOS2DX_ROOT}/cocos/math/MathUtil.cpp"
    "${COCOS2DX_ROOT}/cocos/math/Quaternion.cpp"
    "${COCOS2DX_ROOT}/cocos/math/TransformUtils.cpp"
    "${COCOS2DX_ROOT}/cocos/math/Vec2.cpp"
    "${COCOS2DX_ROOT}/cocos/math/Vec3.cpp"
    "${COCOS2DX_ROOT}/cocos/math/Vec4.cpp"

    # 2d
    "${COCOS2DX_ROOT}/cocos/2d/CCActionCamera.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCActionCatmullRom.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCAction.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCActionEase.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCActionGrid3D.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCActionGrid.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCActionInstant.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCActionInterval.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCActionManager.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCActionPageTurn3D.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCActionProgressTimer.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCActionTiledGrid.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCActionTween.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCAnimationCache.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCAnimation.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCAtlasNode.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCCamera.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCClippingNode.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCClippingRectangleNode.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCComponentContainer.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCComponent.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCDrawingPrimitives.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCDrawNode.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCFastTMXLayer.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCFastTMXTiledMap.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCFontAtlasCache.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCFontAtlas.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCFontCharMap.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCFont.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCFontFNT.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCFontFreeType.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCGLBufferedNode.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCGrabber.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCGrid.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCLabelAtlas.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCLabelBMFont.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCLabel.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCLabelTextFormatter.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCLabelTTF.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCLayer.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCLight.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCMenu.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCMenuItem.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCMotionStreak.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCNode.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCNodeGrid.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCParallaxNode.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCParticleBatchNode.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCParticleExamples.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCParticleSystem.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCParticleSystemQuad.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCProgressTimer.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCProtectedNode.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCRenderTexture.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCScene.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCSpriteBatchNode.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCSprite.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCSpriteFrameCache.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCSpriteFrame.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCAutoPolygon.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCTextFieldTTF.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCTileMapAtlas.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCTMXLayer.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCTMXObjectGroup.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCTMXTiledMap.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCTMXXMLParser.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCTransition.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCTransitionPageTurn.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCTransitionProgress.cpp"
    "${COCOS2DX_ROOT}/cocos/2d/CCTweenFunction.cpp"

    # 3d
    "${COCOS2DX_ROOT}/cocos/3d/CCAABB.cpp"
    "${COCOS2DX_ROOT}/cocos/3d/CCAnimate3D.cpp"
    "${COCOS2DX_ROOT}/cocos/3d/CCAnimation3D.cpp"
    "${COCOS2DX_ROOT}/cocos/3d/CCAttachNode.cpp"
    "${COCOS2DX_ROOT}/cocos/3d/CCBillBoard.cpp"
    "${COCOS2DX_ROOT}/cocos/3d/CCBundle3D.cpp"
    "${COCOS2DX_ROOT}/cocos/3d/CCBundleReader.cpp"
    "${COCOS2DX_ROOT}/cocos/3d/CCFrustum.cpp"
    "${COCOS2DX_ROOT}/cocos/3d/CCMesh.cpp"
    "${COCOS2DX_ROOT}/cocos/3d/CCMeshSkin.cpp"
    "${COCOS2DX_ROOT}/cocos/3d/CCMeshVertexIndexData.cpp"
    "${COCOS2DX_ROOT}/cocos/3d/CCOBB.cpp"
    "${COCOS2DX_ROOT}/cocos/3d/CCObjLoader.cpp"
    "${COCOS2DX_ROOT}/cocos/3d/CCPlane.cpp"
    "${COCOS2DX_ROOT}/cocos/3d/CCRay.cpp"
    "${COCOS2DX_ROOT}/cocos/3d/CCSkeleton3D.cpp"
    "${COCOS2DX_ROOT}/cocos/3d/CCSkybox.cpp"
    "${COCOS2DX_ROOT}/cocos/3d/CCSprite3D.cpp"
    "${COCOS2DX_ROOT}/cocos/3d/CCSprite3DMaterial.cpp"
    "${COCOS2DX_ROOT}/cocos/3d/CCTerrain.cpp"
    "${COCOS2DX_ROOT}/cocos/3d/CCTextureCube.cpp"

    # renderer
    "${COCOS2DX_ROOT}/cocos/renderer/CCBatchCommand.cpp"
    "${COCOS2DX_ROOT}/cocos/renderer/CCCustomCommand.cpp"
    "${COCOS2DX_ROOT}/cocos/renderer/CCGLProgram.cpp"
    "${COCOS2DX_ROOT}/cocos/renderer/CCGLProgramCache.cpp"
    "${COCOS2DX_ROOT}/cocos/renderer/CCGLProgramState.cpp"
    "${COCOS2DX_ROOT}/cocos/renderer/CCGLProgramStateCache.cpp"
    "${COCOS2DX_ROOT}/cocos/renderer/CCGroupCommand.cpp"
    "${COCOS2DX_ROOT}/cocos/renderer/CCMaterial.cpp"
    "${COCOS2DX_ROOT}/cocos/renderer/CCMeshCommand.cpp"
    "${COCOS2DX_ROOT}/cocos/renderer/CCPass.cpp"
    "${COCOS2DX_ROOT}/cocos/renderer/CCPrimitive.cpp"
    "${COCOS2DX_ROOT}/cocos/renderer/CCPrimitiveCommand.cpp"
    "${COCOS2DX_ROOT}/cocos/renderer/CCQuadCommand.cpp"
    "${COCOS2DX_ROOT}/cocos/renderer/CCRenderCommand.cpp"
    "${COCOS2DX_ROOT}/cocos/renderer/CCRenderState.cpp"
    "${COCOS2DX_ROOT}/cocos/renderer/CCRenderer.cpp"
    "${COCOS2DX_ROOT}/cocos/renderer/CCTechnique.cpp"
    "${COCOS2DX_ROOT}/cocos/renderer/CCTexture2D.cpp"
    "${COCOS2DX_ROOT}/cocos/renderer/CCTextureAtlas.cpp"
    "${COCOS2DX_ROOT}/cocos/renderer/CCTextureCache.cpp"
    "${COCOS2DX_ROOT}/cocos/renderer/CCTrianglesCommand.cpp"
    "${COCOS2DX_ROOT}/cocos/renderer/CCVertexAttribBinding.cpp"
    "${COCOS2DX_ROOT}/cocos/renderer/CCVertexIndexBuffer.cpp"
    "${COCOS2DX_ROOT}/cocos/renderer/CCVertexIndexData.cpp"
    "${COCOS2DX_ROOT}/cocos/renderer/ccGLStateCache.cpp"
    "${COCOS2DX_ROOT}/cocos/renderer/ccShaders.cpp"
    "${COCOS2DX_ROOT}/cocos/renderer/CCFrameBuffer.cpp"

    # platform + desktop
    "${COCOS2DX_ROOT}/cocos/platform/CCSAXParser.cpp"
    "${COCOS2DX_ROOT}/cocos/platform/CCThread.cpp"
    "${COCOS2DX_ROOT}/cocos/platform/CCGLView.cpp"
    "${COCOS2DX_ROOT}/cocos/platform/CCFileUtils.cpp"
    "${COCOS2DX_ROOT}/cocos/platform/CCImage.cpp"
    "${COCOS2DX_ROOT}/cocos/platform/desktop/CCGLViewImpl-desktop.cpp"

    # ui
    "${COCOS2DX_ROOT}/cocos/ui/CocosGUI.cpp"
    "${COCOS2DX_ROOT}/cocos/ui/UIButton.cpp"
    "${COCOS2DX_ROOT}/cocos/ui/UICheckBox.cpp"
    "${COCOS2DX_ROOT}/cocos/ui/UIDeprecated.cpp"
    "${COCOS2DX_ROOT}/cocos/ui/UIHBox.cpp"
    "${COCOS2DX_ROOT}/cocos/ui/UIHelper.cpp"
    "${COCOS2DX_ROOT}/cocos/ui/UIImageView.cpp"
    "${COCOS2DX_ROOT}/cocos/ui/UILayout.cpp"
    "${COCOS2DX_ROOT}/cocos/ui/UILayoutManager.cpp"
    "${COCOS2DX_ROOT}/cocos/ui/UILayoutParameter.cpp"
    "${COCOS2DX_ROOT}/cocos/ui/UIListView.cpp"
    "${COCOS2DX_ROOT}/cocos/ui/UILoadingBar.cpp"
    "${COCOS2DX_ROOT}/cocos/ui/UIPageView.cpp"
    "${COCOS2DX_ROOT}/cocos/ui/UIRelativeBox.cpp"
    "${COCOS2DX_ROOT}/cocos/ui/UIRichText.cpp"
    "${COCOS2DX_ROOT}/cocos/ui/UIScale9Sprite.cpp"
    "${COCOS2DX_ROOT}/cocos/ui/UIScrollView.cpp"
    "${COCOS2DX_ROOT}/cocos/ui/UISlider.cpp"
    "${COCOS2DX_ROOT}/cocos/ui/UIText.cpp"
    "${COCOS2DX_ROOT}/cocos/ui/UITextAtlas.cpp"
    "${COCOS2DX_ROOT}/cocos/ui/UITextBMFont.cpp"
    "${COCOS2DX_ROOT}/cocos/ui/UITextField.cpp"
    "${COCOS2DX_ROOT}/cocos/ui/UIVBox.cpp"
    "${COCOS2DX_ROOT}/cocos/ui/UIWebView.cpp"
    "${COCOS2DX_ROOT}/cocos/ui/UIWidget.cpp"
    "${COCOS2DX_ROOT}/cocos/ui/UIEditBox/UIEditBox.cpp"
    "${COCOS2DX_ROOT}/cocos/ui/UILayoutComponent.cpp"

    # editor-support/cocostudio
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/CCActionFrame.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/CCActionFrameEasing.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/CCActionManagerEx.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/CCActionNode.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/CCActionObject.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/CCArmature.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/CCArmatureAnimation.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/CCArmatureDataManager.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/CCArmatureDefine.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/CCBatchNode.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/CCBone.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/CCColliderDetector.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/CCComAttribute.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/CCComAudio.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/CCComController.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/CCComRender.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/CCDataReaderHelper.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/CCDatas.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/CCDecorativeDisplay.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/CCDisplayFactory.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/CCDisplayManager.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/CCInputDelegate.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/CCProcessBase.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/CCSGUIReader.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/CCSSceneReader.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/CCSkin.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/CCSpriteFrameCacheHelper.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/CCTransformHelp.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/CCTween.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/CCUtilMath.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/CocoLoader.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/DictionaryHelper.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/TriggerBase.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/TriggerMng.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/TriggerObj.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/FlatBuffersSerialize.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/CCObjectExtensionData.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/CocoStudio.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/WidgetReader/NodeReader/NodeReader.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/WidgetReader/SingleNodeReader/SingleNodeReader.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/WidgetReader/SpriteReader/SpriteReader.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/WidgetReader/ParticleReader/ParticleReader.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/WidgetReader/GameMapReader/GameMapReader.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/WidgetReader/ProjectNodeReader/ProjectNodeReader.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/WidgetReader/ComAudioReader/ComAudioReader.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/WidgetReader/WidgetReader.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/WidgetReader/LoadingBarReader/LoadingBarReader.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/WidgetReader/ListViewReader/ListViewReader.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/WidgetReader/TextFieldReader/TextFieldReader.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/WidgetReader/CheckBoxReader/CheckBoxReader.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/WidgetReader/SliderReader/SliderReader.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/WidgetReader/PageViewReader/PageViewReader.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/WidgetReader/TextReader/TextReader.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/WidgetReader/Node3DReader/Node3DReader.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/WidgetReader/UserCameraReader/UserCameraReader.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/WidgetReader/Particle3DReader/Particle3DReader.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/WidgetReader/Sprite3DReader/Sprite3DReader.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/WidgetReader/TextAtlasReader/TextAtlasReader.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/WidgetReader/LayoutReader/LayoutReader.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/WidgetReader/TextBMFontReader/TextBMFontReader.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/WidgetReader/ImageViewReader/ImageViewReader.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/WidgetReader/ButtonReader/ButtonReader.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/WidgetReader/ScrollViewReader/ScrollViewReader.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/ActionTimeline/CCActionTimelineCache.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/ActionTimeline/CCActionTimeline.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/ActionTimeline/CCActionTimelineNode.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/ActionTimeline/CCFrame.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/ActionTimeline/CCTimeLine.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/ActionTimeline/CSLoader.cpp"
    "${COCOS2DX_ROOT}/cocos/editor-support/cocostudio/WidgetReader/ArmatureNodeReader/ArmatureNodeReader.cpp"

    # network (HttpClient via libcurl; WebSocket/SocketIO omitted)
    "${COCOS2DX_ROOT}/cocos/network/HttpClient.cpp"

    # audio (common)
    "${COCOS2DX_ROOT}/cocos/audio/AudioEngine.cpp"

    # deprecated
    "${COCOS2DX_ROOT}/cocos/deprecated/CCArray.cpp"
    "${COCOS2DX_ROOT}/cocos/deprecated/CCDeprecated.cpp"
    "${COCOS2DX_ROOT}/cocos/deprecated/CCDictionary.cpp"
    "${COCOS2DX_ROOT}/cocos/deprecated/CCNotificationCenter.cpp"
    "${COCOS2DX_ROOT}/cocos/deprecated/CCSet.cpp"
    "${COCOS2DX_ROOT}/cocos/deprecated/CCString.cpp"

    # external pure-source modules (from v3-deps-69)
    "${COCOS2DX_ROOT}/external/ConvertUTF/ConvertUTF.c"
    "${COCOS2DX_ROOT}/external/ConvertUTF/ConvertUTFWrapper.cpp"
    "${COCOS2DX_ROOT}/external/edtaa3func/edtaa3func.cpp"
    "${COCOS2DX_ROOT}/external/tinyxml2/tinyxml2.cpp"
    "${COCOS2DX_ROOT}/external/unzip/ioapi.cpp"
    "${COCOS2DX_ROOT}/external/unzip/ioapi_mem.cpp"
    "${COCOS2DX_ROOT}/external/unzip/unzip.cpp"
    "${COCOS2DX_ROOT}/external/xxhash/xxhash.c"
    "${COCOS2DX_ROOT}/external/xxtea/xxtea.cpp"
    "${COCOS2DX_ROOT}/external/poly2tri/common/shapes.cc"
    "${COCOS2DX_ROOT}/external/poly2tri/sweep/advancing_front.cc"
    "${COCOS2DX_ROOT}/external/poly2tri/sweep/cdt.cc"
    "${COCOS2DX_ROOT}/external/poly2tri/sweep/sweep.cc"
    "${COCOS2DX_ROOT}/external/poly2tri/sweep/sweep_context.cc"
    "${COCOS2DX_ROOT}/external/clipper/clipper.cpp"
)

file(GLOB_RECURSE HCR2_COCOS_PARTICLE3D_SOURCES CONFIGURE_DEPENDS
    "${COCOS2DX_ROOT}/extensions/Particle3D/*.cpp"
)

if(WIN32)
    list(APPEND HCR2_COCOS2D_SOURCES
        "${COCOS2DX_ROOT}/cocos/platform/win32/CCStdC-win32.cpp"
        "${COCOS2DX_ROOT}/cocos/platform/win32/CCFileUtils-win32.cpp"
        "${COCOS2DX_ROOT}/cocos/platform/win32/CCCommon-win32.cpp"
        "${COCOS2DX_ROOT}/cocos/platform/win32/CCApplication-win32.cpp"
        "${COCOS2DX_ROOT}/cocos/platform/win32/CCDevice-win32.cpp"
        "${COCOS2DX_ROOT}/cocos/platform/win32/inet_pton_mingw.cpp"
        "${COCOS2DX_ROOT}/cocos/ui/UIEditBox/UIEditBoxImpl-win32.cpp"
        "${COCOS2DX_ROOT}/cocos/audio/win32/SimpleAudioEngine.cpp"
        "${COCOS2DX_ROOT}/cocos/audio/win32/MciPlayer.cpp"
        "${COCOS2DX_ROOT}/cocos/audio/win32/AudioEngine-win32.cpp"
        "${COCOS2DX_ROOT}/cocos/audio/win32/AudioCache.cpp"
        "${COCOS2DX_ROOT}/cocos/audio/win32/AudioPlayer.cpp"
    )
elseif(UNIX AND NOT APPLE)
    list(APPEND HCR2_COCOS2D_SOURCES
        "${COCOS2DX_ROOT}/cocos/platform/linux/CCStdC-linux.cpp"
        "${COCOS2DX_ROOT}/cocos/platform/linux/CCFileUtils-linux.cpp"
        "${COCOS2DX_ROOT}/cocos/platform/linux/CCCommon-linux.cpp"
        "${COCOS2DX_ROOT}/cocos/platform/linux/CCApplication-linux.cpp"
        "${COCOS2DX_ROOT}/cocos/platform/linux/CCDevice-linux.cpp"
        "${COCOS2DX_ROOT}/cocos/ui/UIEditBox/UIEditBoxImpl-stub.cpp"
        "${CMAKE_SOURCE_DIR}/src/native/SimpleAudioEngineLinuxStub.cpp"
    )
endif()

add_library(hcr2_cocos2d STATIC
    ${HCR2_COCOS2D_SOURCES}
    ${HCR2_COCOS_PARTICLE3D_SOURCES}
)
if(UNIX AND NOT APPLE)
    target_compile_definitions(hcr2_cocos2d PRIVATE HCR2_SIMPLE_AUDIO_LINUX_STUB=1)
endif()

target_compile_definitions(hcr2_cocos2d PUBLIC
    CC_STATIC
    USE_FILE32API
    CC_USE_PHYSICS=0
    CC_USE_NAVMESH=0
    CC_ENABLE_CHIPMUNK_INTEGRATION=0
    CC_ENABLE_BULLET_INTEGRATION=0
    CC_USE_WEBP=1
    CC_USE_TIFF=1
    CC_USE_JPEG=1
    CC_USE_PNG=1
)

if(WIN32)
    target_compile_definitions(hcr2_cocos2d PUBLIC
        WIN32
        _WINDOWS
        UNICODE
        _UNICODE
        NOMINMAX
    )
elseif(UNIX AND NOT APPLE)
    target_compile_definitions(hcr2_cocos2d PUBLIC
        LINUX
        _LINUX
    )
endif()

target_compile_options(hcr2_cocos2d PRIVATE
    $<$<COMPILE_LANGUAGE:CXX>:-std=gnu++14>
    $<$<COMPILE_LANGUAGE:CXX>:SHELL:-include new -include cstdint>
    -O2
    -fexceptions
    -Wno-deprecated-declarations
    -Wno-register
    -Wno-inconsistent-missing-override
    -Wno-nontrivial-memcall
    -Wno-expansion-to-defined
    -Wno-inconsistent-dllimport
    -Wno-parentheses
    -Wno-unused-variable
    -Wno-unused-function
    -Wno-switch
    -Wno-reorder
    -Wno-sign-compare
    -Wno-format
    -Wno-unknown-pragmas
    -Wno-writable-strings
    -Wno-delete-non-virtual-dtor
)

target_include_directories(hcr2_cocos2d PUBLIC
    "${COCOS2DX_ROOT}"
    "${COCOS2DX_ROOT}/cocos"
    "${COCOS2DX_ROOT}/cocos/platform"
    "${COCOS2DX_ROOT}/cocos/platform/desktop"
    "${COCOS2DX_ROOT}/cocos/editor-support"
    "${COCOS2DX_ROOT}/extensions"
    "${COCOS2DX_ROOT}/cocos/audio/include"
    "${COCOS2DX_ROOT}/external"
    "${COCOS2DX_ROOT}/external/ConvertUTF"
    "${COCOS2DX_ROOT}/external/edtaa3func"
    "${COCOS2DX_ROOT}/external/tinyxml2"
    "${COCOS2DX_ROOT}/external/unzip"
    "${COCOS2DX_ROOT}/external/xxhash"
    "${COCOS2DX_ROOT}/external/xxtea"
    "${COCOS2DX_ROOT}/external/poly2tri"
    "${COCOS2DX_ROOT}/external/poly2tri/common"
    "${COCOS2DX_ROOT}/external/poly2tri/sweep"
    "${COCOS2DX_ROOT}/external/clipper"
    "${COCOS2DX_ROOT}/external/flatbuffers"
    "${COCOS2DX_ROOT}/external/json"
    ${CC_GLFW3_INCLUDE_DIRS}
    ${CC_GLEW_INCLUDE_DIRS}
    ${CC_FREETYPE_INCLUDE_DIRS}
    ${CC_PNG_INCLUDE_DIRS}
    ${CC_JPEG_INCLUDE_DIRS}
    ${CC_WEBP_INCLUDE_DIRS}
    ${CC_TIFF_INCLUDE_DIRS}
    ${CC_CURL_INCLUDE_DIRS}
    ${CC_ZLIB_INCLUDE_DIRS}
    ${CC_OPENAL_INCLUDE_DIRS}
    ${CC_VORBISFILE_INCLUDE_DIRS}
    ${CC_OGG_INCLUDE_DIRS}
    ${CC_MPG123_INCLUDE_DIRS}
)

target_link_directories(hcr2_cocos2d PUBLIC
    ${CC_GLFW3_LIBRARY_DIRS}
    ${CC_GLEW_LIBRARY_DIRS}
    ${CC_FREETYPE_LIBRARY_DIRS}
    ${CC_PNG_LIBRARY_DIRS}
    ${CC_JPEG_LIBRARY_DIRS}
    ${CC_WEBP_LIBRARY_DIRS}
    ${CC_TIFF_LIBRARY_DIRS}
    ${CC_CURL_LIBRARY_DIRS}
    ${CC_ZLIB_LIBRARY_DIRS}
    ${CC_OPENAL_LIBRARY_DIRS}
    ${CC_VORBISFILE_LIBRARY_DIRS}
    ${CC_OGG_LIBRARY_DIRS}
    ${CC_MPG123_LIBRARY_DIRS}
)

target_link_libraries(hcr2_cocos2d PUBLIC
    ${CC_GLFW3_LIBRARIES}
    ${CC_GLEW_LIBRARIES}
    ${CC_FREETYPE_LIBRARIES}
    ${CC_PNG_LIBRARIES}
    ${CC_JPEG_LIBRARIES}
    ${CC_WEBP_LIBRARIES}
    ${CC_TIFF_LIBRARIES}
    ${CC_CURL_LIBRARIES}
    ${CC_ZLIB_LIBRARIES}
    ${CC_OPENAL_LIBRARIES}
    ${CC_VORBISFILE_LIBRARIES}
    ${CC_OGG_LIBRARIES}
    ${CC_MPG123_LIBRARIES}
)

if(WIN32)
    target_include_directories(hcr2_cocos2d PUBLIC
        "${COCOS2DX_ROOT}/cocos/platform/win32"
        "C:/msys64/clang64/include/GLFW"
    )
    target_link_libraries(hcr2_cocos2d PUBLIC
        opengl32
        ws2_32
        winmm
        gdi32
        user32
        shell32
        ole32
        comdlg32
        advapi32
    )
elseif(UNIX AND NOT APPLE)
    target_include_directories(hcr2_cocos2d PUBLIC
        "${COCOS2DX_ROOT}/cocos/platform/linux"
        ${CC_GLFW_INCLUDE_DIR}
        ${CC_GL_INCLUDE_DIRS}
        ${CC_FONTCONFIG_INCLUDE_DIRS}
        ${CC_X11_INCLUDE_DIRS}
    )
    target_link_directories(hcr2_cocos2d PUBLIC
        ${CC_GL_LIBRARY_DIRS}
        ${CC_FONTCONFIG_LIBRARY_DIRS}
        ${CC_X11_LIBRARY_DIRS}
    )
    target_link_libraries(hcr2_cocos2d PUBLIC
        ${CC_GL_LIBRARIES}
        ${CC_FONTCONFIG_LIBRARIES}
        ${CC_X11_LIBRARIES}
        pthread
        dl
        m
    )
endif()


# Phase 3 Ola A: Strict 1:1 mechanical PC port of src/game/**/*.cpp
set(HCR2_CLEAN_PC_OLA_A_SOURCES
    # Slice A1a: Primitives
    "${CMAKE_SOURCE_DIR}/src/game/core/math/FSVec2.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/core/math/VarFloat.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/core/FSTimer.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/core/FSComponent.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/core/FSCompositeDisposable.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/core/FSEvent.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/core/math/ValueSequence.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/core/math/Expression.cpp"

    # Slice A1b: Enums, DataManager & LocalizationManager
    "${CMAKE_SOURCE_DIR}/src/game/core/EnumParsers.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/data/managers/DataManager.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/data/managers/LocalizationManager.cpp"

    # Slice A2: Economy & GameData
    "${CMAKE_SOURCE_DIR}/src/game/economy/Economy.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/data/managers/GameData.cpp"

    # Slice A3: VehicleDefs & UpgradeEffects
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/parts/AttachmentDefinition.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/upgrades/UpgradeEffectDefinition.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/upgrades/VehicleUpgradeDefinition.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/cars/VehicleDefinition.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/upgrades/VehicleUpgrade.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/upgrades/UpgradeEffect.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/upgrades/UpgradeEffectAirBrake.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/upgrades/UpgradeEffectAirControl.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/upgrades/UpgradeEffectCenterOfMass.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/upgrades/UpgradeEffectDownforce.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/upgrades/UpgradeEffectEngineParams.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/upgrades/UpgradeEffectFriction.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/upgrades/UpgradeEffectFuelTank.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/upgrades/UpgradeEffectPowerDistribution.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/upgrades/UpgradeEffectRollcage.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/upgrades/UpgradeEffectSpringDamping.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/upgrades/UpgradeEffectStability.cpp"

    # Slice A4: WorldLevelDefs
    "${CMAKE_SOURCE_DIR}/src/game/progression/leagues/LeagueDefinition.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/world/levels/LevelTheme.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/world/levels/LevelGfxDefinition.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/world/levels/LayerDefinition.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/world/levels/BlockDefinition.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/world/collectibles/CollectibleDefinition.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/world/levels/LevelDefinition.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/world/levels/WorldDefinition.cpp"

    # Slice A5: Managers
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/cars/VehicleManager.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/world/levels/WorldManager.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/world/levels/LevelManager.cpp"

    # Slice A6: PlayerInfo
    "${CMAKE_SOURCE_DIR}/src/game/data/player/PlayerInfo.cpp"
)

# Phase 3 Ola B1: Strict 1:1 mechanical PC port of Box2D/RUBE Physics, Nodes, Sensors & World Props
set(HCR2_CLEAN_PC_OLA_B1_SOURCES
    # Slice B1a: Core Box2D & RUBE Physics
    "${CMAKE_SOURCE_DIR}/src/game/world/physics/PhysicsSimulation.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/world/physics/PhysicsObject.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/world/physics/Raycaster.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/world/physics/RubeManager.cpp"

    # Slice B1b: Physics Nodes, JointNode & Sensor Areas
    "${CMAKE_SOURCE_DIR}/src/game/world/physics/FSPhysicsNode.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/world/physics/FSPhysicsSprite.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/world/physics/JointNode.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/world/physics/AreaFixture.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/world/physics/SensorArea.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/world/physics/SensorAreaLiquid.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/world/physics/SensorAreaWall.cpp"

    # Slice B1c: Interactive World Physics Props
    "${CMAKE_SOURCE_DIR}/src/game/world/props/Bridge.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/world/props/Fence.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/world/levels/Island.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/world/props/Floater.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/world/props/Spinner.cpp"
)

# Phase 3 Ola B2 Part 1: Render Buffers, Shaders, Algorithm, Sky, Rain & TerrainBlock*
set(HCR2_CLEAN_PC_OLA_B2A_SOURCES
    # Slice B2a: Render Buffers, Shaders, Algorithm, Sky & Rain
    "${CMAKE_SOURCE_DIR}/src/game/rendering/buffers/FSVertexBuffer.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/rendering/buffers/FSVertexBufferManager.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/rendering/buffers/FSIndexBuffer.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/rendering/shaders/ShaderManager.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/world/terrain/Algorithm.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/world/terrain/Sky.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/world/terrain/Rain.cpp"

    # Slice B2b: TerrainBlockBody, Fixture, Provider & Cave
    "${CMAKE_SOURCE_DIR}/src/game/world/terrain/TerrainBlockBody.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/world/terrain/TerrainBlockFixture.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/world/terrain/TerrainBlockProvider.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/world/terrain/TerrainCave.cpp"

    # Slice B2c: TerrainBlock Core
    "${CMAKE_SOURCE_DIR}/src/game/world/terrain/TerrainBlock.cpp"
)

# Phase 3 Ola B2 Part 2: Collectibles, FinishLine, Signpost, LevelBlock*, Props, Parallax & Level
set(HCR2_CLEAN_PC_OLA_B2B_SOURCES
    # Slice B2d: Collectibles, FinishLine & Signpost
    "${CMAKE_SOURCE_DIR}/src/game/world/collectibles/Collectible.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/world/collectibles/CoinCollectible.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/world/collectibles/CoinSackCollectible.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/world/collectibles/FuelCollectible.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/world/collectibles/ChestCollectible.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/world/collectibles/MissionTokenCollectible.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/world/collectibles/CollectibleManager.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/world/props/FinishLine.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/world/props/Signpost.cpp"

    # Slice B2e: LevelBlock*, LevelPropManager, ParallaxManager & PropGroup
    "${CMAKE_SOURCE_DIR}/src/game/world/levels/LevelBlock.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/world/levels/LevelBlockManager.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/world/levels/LevelPropManager.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/world/terrain/ParallaxManager.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/world/props/PropGroup.cpp"

    # Slice B2f: Level Core
    "${CMAKE_SOURCE_DIR}/src/game/world/levels/Level.cpp"
)

# Phase 3 Ola B3 Part 1: CarParts, Driver Parts & TrickManager
set(HCR2_CLEAN_PC_OLA_B3A_SOURCES
    # Slice B3a: CarParts
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/cars/CarTransform.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/cars/CarSprite.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/cars/CarShadow.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/parts/CarAttachment.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/parts/AttachmentSlot.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/parts/DetachablePart.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/parts/BendDetachablePart.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/parts/ChainTrack.cpp"

    # Slice B3b: Driver Parts & Tricks
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/parts/DriverBody.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/parts/DriverHead.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/parts/DriverLegs.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/parts/DriverHat.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/gameplay/tricks/TrickManager.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/gameplay/tricks/TimedTrick.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/gameplay/tricks/AirtimeTrick.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/gameplay/tricks/FlipTrick.cpp"
)

# Phase 3 Ola B3 Part 2: PlayerCar Core & 15 Vehicle Subclasses
set(HCR2_CLEAN_PC_OLA_B3B_SOURCES
    # Slice B3c: PlayerCar Core (64 functions)
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/cars/PlayerCar.cpp"

    # Slice B3d: First 8 PlayerCar* Subclasses
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/cars/PlayerCarJeep.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/cars/PlayerCarScooter.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/cars/PlayerCarSuperJeep.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/cars/PlayerCarMotocross.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/cars/PlayerCarAtv.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/cars/PlayerCarMonster.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/cars/PlayerCarMinitank.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/cars/PlayerCarSportsCar.cpp"

    # Slice B3e: Remaining 7 PlayerCar* Subclasses
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/cars/PlayerCarFormula.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/cars/PlayerCarFwdBuggy.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/cars/PlayerCarMonowheel.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/cars/PlayerCarPickup.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/cars/PlayerCarSkateboard.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/cars/PlayerCarTractor.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/cars/PlayerCarTruck.cpp"
)

# Phase 3 Ola C1a: Utils, GUID, Sequences, Enums & Misc Defs
set(HCR2_CLEAN_PC_OLA_C1A_SOURCES
    "${CMAKE_SOURCE_DIR}/src/game/core/ids/Guid.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/core/ids/GuidGenerator.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/core/math/VectorSequence.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/core/collections/WeightedList.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/core/enumToString.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/core/Utils.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/world/levels/ObjectDefinition.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/world/levels/IslandDefinition.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/world/levels/LiquidDefinition.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/world/levels/WallDefinition.cpp"
)

# Phase 3 Ola C1b: Audio & Triggers/Events
set(HCR2_CLEAN_PC_OLA_C1B_SOURCES
    "${CMAKE_SOURCE_DIR}/src/game/audio/AudioEventDefinition.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/audio/AudioEvent.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/audio/AudioManager.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/data/protocol/ScriptReference.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/world/physics/SensorAreaTrigger.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/gameplay/events/TriggerEventHandler.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/gameplay/events/TriggerEventManager.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/gameplay/events/CheckpointEventHandler.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/gameplay/events/KillPlayerEventHandler.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/gameplay/events/ToggleMotorEventHandler.cpp"
)

# Phase 3 Ola C1c: ResourceCache, LoadTasks & ShaderTasks
set(HCR2_CLEAN_PC_OLA_C1C_SOURCES
    "${CMAKE_SOURCE_DIR}/src/game/rendering/resources/ResourceCache.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/rendering/resources/LoadTask.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/audio/LoadAudioTask.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/rendering/resources/LoadTextureTask.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/rendering/resources/LoadTextureAtlasTask.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/rendering/resources/BlockingTask.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/core/tasks/CustomTask.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/core/tasks/InitializeSingletonTask.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/rendering/resources/ShaderCompileTask.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/rendering/resources/ShaderLinkTask.cpp"
)

# Phase 3 Ola C1d: AssetLoader, AppDelegate & Scene Transitions
set(HCR2_CLEAN_PC_OLA_C1D_SOURCES
    "${CMAKE_SOURCE_DIR}/src/game/rendering/resources/AssetLoader.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/core/app/AppDelegate.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/navigation/SceneTransition.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/navigation/FlagTransition.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/navigation/InterstitialTransition.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/navigation/TransitionManager.cpp"
)

# Phase 3 Ola C2a: Meta, Customization, Unlockables, Divisions, Profanity & Helpers
set(HCR2_CLEAN_PC_OLA_C2A_SOURCES
    "${CMAKE_SOURCE_DIR}/src/game/progression/achievements/AchievementDefinition.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/progression/achievements/AchievementManager.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/customization/Customization.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/customization/CustomizationDelegate.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/customization/CustomizationManager.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/progression/rewards/UnlockablesManager.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/progression/leagues/DivisionManager.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/online/services/ProfanityFilter.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/core/collections/SortPredicates.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/core/Wave2BHelpers.cpp"
)

# Phase 3 Ola C2b: Missions & MissionCriteria
set(HCR2_CLEAN_PC_OLA_C2B_SOURCES
    "${CMAKE_SOURCE_DIR}/src/game/progression/missions/MissionDefinition.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/progression/missions/MissionCriteriaDefinition.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/progression/missions/MissionCriteria.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/progression/missions/MissionCriteriaDistance.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/progression/missions/MissionCriteriaPlayerInfo.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/progression/missions/MissionCriteriaTime.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/progression/missions/Mission.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/progression/missions/MissionManager.cpp"
)

# Phase 3 Ola C2c: Rewards, Toolboxes & UI Delegates
set(HCR2_CLEAN_PC_OLA_C2C_SOURCES
    "${CMAKE_SOURCE_DIR}/src/game/progression/rewards/RewardManager.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/progression/rewards/DailyToolbox.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/progression/rewards/FreeToolbox.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/gameplay/races/FixedRaceDelegate.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/world/levels/WorldDelegate.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/upgrades/VehicleUpgradeDelegate.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/widgets/GridPageDelegate.cpp"
)

# Phase 3 Ola C2d: Replays, GhostCar & HighscoreCar
set(HCR2_CLEAN_PC_OLA_C2D_SOURCES
    "${CMAKE_SOURCE_DIR}/src/game/gameplay/replay/ReplayCacheItem.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/gameplay/replay/ReplayManager.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/gameplay/replay/GhostCar.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/gameplay/replay/HighscoreCar.cpp"
)

# Phase 3 Ola C2e: RaceInfo & RaceStatusTracker
set(HCR2_CLEAN_PC_OLA_C2E_SOURCES
    "${CMAKE_SOURCE_DIR}/src/game/gameplay/races/RaceInfo.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/gameplay/races/RaceStatusTracker.cpp"
)

# Phase 3 Ola C3a: Render/VFX Nodes, Components & Action Animations
set(HCR2_CLEAN_PC_OLA_C3A_SOURCES
    "${CMAKE_SOURCE_DIR}/src/game/rendering/vfx/Node3D.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/gameplay/scenes/GameContentNode.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/rendering/vfx/DepthSprite.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/rendering/vfx/DepthParticleSystem.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/rendering/vfx/AttachedParticleSystem.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/rendering/vfx/SpriteObject.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/rendering/vfx/ScreenshotNode.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/vehicles/parts/PlayerSeeThroughComponent.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/widgets/HoverComponent.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/animations/BounceScaleTo.cpp"
)

# Phase 3 Ola C3b: Core UI Widgets, Components & Helpers
set(HCR2_CLEAN_PC_OLA_C3B_SOURCES
    "${CMAKE_SOURCE_DIR}/src/game/ui/animations/AnimateNumericTextTo.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/animations/AnimateNumericTextBMFontTo.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/widgets/PriceTextComponent.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/widgets/CustomButton.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/widgets/CustomListView.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/widgets/ScrollViewCarousel.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/overlays/MenuOverlay.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/widgets/NotificationBadge.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/gameplay/races/RaceResultItem.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/widgets/createUnlockRequirementUI.cpp"
)

# Phase 3 Ola C3c: Selectors & Cards
set(HCR2_CLEAN_PC_OLA_C3C_SOURCES
    "${CMAKE_SOURCE_DIR}/src/game/ui/menus/FlagSelection.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/menus/LanguageSelection.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/widgets/ChallengeGridItem.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/widgets/TrackCard.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/widgets/ResultCard.cpp"
)

# Phase 3 Ola C3d: Popups Part 1
set(HCR2_CLEAN_PC_OLA_C3D_SOURCES
    "${CMAKE_SOURCE_DIR}/src/game/ui/popups/GenericPopup.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/popups/AchievementsPopup.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/popups/CreditsPopup.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/popups/CupUnlockedPopup.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/popups/ItemLockedPopup.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/popups/LeagueUnlockedPopup.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/popups/NotEnoughMoneyPopup.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/popups/QuitGamePopup.cpp"
)

# Phase 3 Ola C3e: Popups Part 2
set(HCR2_CLEAN_PC_OLA_C3E_SOURCES
    "${CMAKE_SOURCE_DIR}/src/game/ui/popups/DailyMissionsPopup.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/popups/DailyRewardPopup.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/popups/LeagueOverviewPopup.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/popups/LeaguePopup.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/popups/PausePopup.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/popups/SettingsPopup.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/popups/UpgradePopup.cpp"
)

# Phase 3 Ola C4a: Menu Tabs & Profile
set(HCR2_CLEAN_PC_OLA_C4A_SOURCES
    "${CMAKE_SOURCE_DIR}/src/game/ui/menus/CupsTab.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/menus/DistanceTab.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/menus/CustomizeDriverTab.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/menus/CustomizeVehicleTab.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/menus/PlayerProfileScreen.cpp"
)

# Phase 3 Ola C4b: Menu Scenes
set(HCR2_CLEAN_PC_OLA_C4B_SOURCES
    "${CMAKE_SOURCE_DIR}/src/game/ui/menus/MainMenu.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/menus/MainMenuSelectLevel.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/menus/CustomizeScene.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/menus/GarageScene.cpp"
)

# Phase 3 Ola C4c1: Gameplay HUD & Replay UI
set(HCR2_CLEAN_PC_OLA_C4C1_SOURCES
    "${CMAKE_SOURCE_DIR}/src/game/gameplay/replay/WatchReplayUi.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/gameplay/scenes/GameUiLayer.cpp"
)

# Phase 3 Ola C4c2: Race Intro & Results
set(HCR2_CLEAN_PC_OLA_C4C2_SOURCES
    "${CMAKE_SOURCE_DIR}/src/game/gameplay/races/RaceIntroLayer.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/gameplay/races/RaceResultsScreen.cpp"
)

# Phase 3 Ola C4d: Core Gameplay Scenes & Layer
set(HCR2_CLEAN_PC_OLA_C4D_SOURCES
    "${CMAKE_SOURCE_DIR}/src/game/gameplay/scenes/GameScene.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/gameplay/scenes/GameContentLayer.cpp"
)

# Phase 3 Ola C5: Online Core, Services, Events, Tournaments, Social, Shop & Popups (46 classes)
set(HCR2_CLEAN_PC_OLA_C5_SOURCES
    # Online Core (10)
    "${CMAKE_SOURCE_DIR}/src/game/online/services/GameServerDefinition.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/online/accounts/AccountObserver.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/online/services/AdObserver.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/online/analytics/BusinessIntelligence.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/online/analytics/WidgetAnalytics.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/online/services/SyncManager.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/online/accounts/FSAccountManager.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/online/services/AdManager.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/online/analytics/GreatIntelligence.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/online/services/GameServer.cpp"
    # Online Services (11)
    "${CMAKE_SOURCE_DIR}/src/game/online/leaderboards/LeaderboardCacheItem.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/online/leaderboards/LeaderboardScene.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/online/leaderboards/LeaderboardStandingsSummary.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/widgets/ShareScreenshotNode.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/online/services/PlatformTools.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/data/protocol/ProtobufUtils.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/online/leaderboards/LeaderboardManager.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/online/services/IapManager.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/online/services/IapStoreInfo.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/widgets/NotificationManager.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/online/services/ShareManager.cpp"
    # Online Events & Tournaments (13)
    "${CMAKE_SOURCE_DIR}/src/game/online/events/RaceEventDefinition.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/online/events/RaceEventResultItem.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/online/events/RaceEventManager.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/online/events/RaceEventDelegate.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/popups/RaceEventResultsPopup.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/popups/SkipCupTimerPopup.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/online/tournaments/TournamentDefinition.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/online/tournaments/TournamentDelegate.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/online/tournaments/TournamentInfoView.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/online/tournaments/TournamentJoinView.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/online/tournaments/TournamentManager.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/online/tournaments/TournamentListScene.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/online/tournaments/TournamentScene.cpp"
    # Online UI & Popups (12)
    "${CMAKE_SOURCE_DIR}/src/game/ui/popups/ConnectingPopup.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/popups/CloudStatusConflictPopup.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/popups/NoVideosPopup.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/popups/NotEnoughGemsPopup.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/online/accounts/ConnectAccountWidget.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/popups/ConnectToFingerAccountPopup.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/popups/FeedbackPopup.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/overlays/CommercialBreakLayer.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/overlays/BetaOverlay.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/menus/SocialTab.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/online/leaderboards/TrackLeaderboard.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/ui/menus/ShopTab.cpp"
)

# Phase 3 Ola D3: PC-Native Runtime Services, Managers & Callbacks (zero stubs)
set(HCR2_CLEAN_PC_NATIVE_RUNTIME_SOURCES
    "${CMAKE_SOURCE_DIR}/src/native/B2dJsonNative.cpp"
    "${CMAKE_SOURCE_DIR}/src/native/OfflineServices.cpp"
    "${CMAKE_SOURCE_DIR}/src/native/NativeManagersAndAssets.cpp"
    "${CMAKE_SOURCE_DIR}/src/native/ResponsiveLayout.cpp"
    "${CMAKE_SOURCE_DIR}/src/native/UiMenuCallbacks.cpp"
    "${CMAKE_SOURCE_DIR}/src/native/GameplayCallbacks.cpp"
)

add_library(hcr2_clean_pc STATIC
    ${HCR2_CLEAN_PC_OLA_A_SOURCES}
    ${HCR2_CLEAN_PC_OLA_B1_SOURCES}
    ${HCR2_CLEAN_PC_OLA_B2A_SOURCES}
    ${HCR2_CLEAN_PC_OLA_B2B_SOURCES}
    ${HCR2_CLEAN_PC_OLA_B3A_SOURCES}
    ${HCR2_CLEAN_PC_OLA_B3B_SOURCES}
    ${HCR2_CLEAN_PC_OLA_C1A_SOURCES}
    ${HCR2_CLEAN_PC_OLA_C1B_SOURCES}
    ${HCR2_CLEAN_PC_OLA_C1C_SOURCES}
    ${HCR2_CLEAN_PC_OLA_C1D_SOURCES}
    ${HCR2_CLEAN_PC_OLA_C2A_SOURCES}
    ${HCR2_CLEAN_PC_OLA_C2B_SOURCES}
    ${HCR2_CLEAN_PC_OLA_C2C_SOURCES}
    ${HCR2_CLEAN_PC_OLA_C2D_SOURCES}
    ${HCR2_CLEAN_PC_OLA_C2E_SOURCES}
    ${HCR2_CLEAN_PC_OLA_C3A_SOURCES}
    ${HCR2_CLEAN_PC_OLA_C3B_SOURCES}
    ${HCR2_CLEAN_PC_OLA_C3C_SOURCES}
    ${HCR2_CLEAN_PC_OLA_C3D_SOURCES}
    ${HCR2_CLEAN_PC_OLA_C3E_SOURCES}
    ${HCR2_CLEAN_PC_OLA_C4A_SOURCES}
    ${HCR2_CLEAN_PC_OLA_C4B_SOURCES}
    ${HCR2_CLEAN_PC_OLA_C4C1_SOURCES}
    ${HCR2_CLEAN_PC_OLA_C4C2_SOURCES}
    ${HCR2_CLEAN_PC_OLA_C4D_SOURCES}
    ${HCR2_CLEAN_PC_OLA_C5_SOURCES}
    ${HCR2_CLEAN_PC_NATIVE_RUNTIME_SOURCES}
)
target_compile_definitions(hcr2_clean_pc PUBLIC HCR2_PC_NATIVE)
target_compile_options(hcr2_clean_pc PRIVATE
    -O2
    -Wno-deprecated-declarations
    -Wno-nontrivial-memcall
)
target_include_directories(hcr2_clean_pc PUBLIC
    "${CMAKE_SOURCE_DIR}/src/include"
    "${CMAKE_SOURCE_DIR}/src/native"
    "${CMAKE_SOURCE_DIR}/third_party/exprtk"
    "${CMAKE_BINARY_DIR}/generated_protos"
    $<$<BOOL:${WIN32}>:C:/msys64/clang64/include>
    ${CC_JSONCPP_INCLUDE_DIRS}
)
target_link_directories(hcr2_clean_pc PUBLIC
    ${CC_JSONCPP_LIBRARY_DIRS}
)
target_link_libraries(hcr2_clean_pc PUBLIC
    hcr2_protos
    hcr2_box2d
    hcr2_cocos2d
    ${CC_JSONCPP_LIBRARIES}
)







add_executable(hcr2_pc_clean
    src/main.cpp
)
target_compile_options(hcr2_pc_clean PRIVATE
    -O2
    -Wno-deprecated-declarations
    -Wno-nontrivial-memcall
)
target_link_libraries(hcr2_pc_clean PRIVATE
    hcr2_clean_pc
)
