#include "overlaycontroller.h"
#include <QOpenGLFramebufferObjectFormat>
#include <QOpenGLPaintDevice>
#include <QPainter>
#include <QQuickView>
#include <QApplication>
#include <QQmlEngine>
#include <QQmlContext>
#include <QtWidgets/QWidget>
#include <QMouseEvent>
#include <map>
#include <QtWidgets/QGraphicsSceneMouseEvent>
#include <QtWidgets/QApplication>
#include <QtWidgets/QGraphicsEllipseItem>
#include <QQuickGraphicsConfiguration>
#include <QQuickGraphicsDevice>
#include <QOpenGLExtraFunctions>
#include <QCursor>
#include <QProcess>
#include <QMessageBox>
#include <QtLogging>
#include <QtDebug>
#include <qpa/qwindowsysteminterface.h>
#include <iostream>
#include <cmath>
#include <openvr.h>
#include "openvr/ovr_overlay_wrapper.h"
#include "utils/Matrix.h"
#include "keyboard_input/input_sender.h"
#include "settings/settings.h"
#include "utils/translations.h"
#include <qapplication.h>
#include <qlogging.h>
#include <qnamespace.h>
#include <rhi/qrhi.h>
#include <stdexcept>
#if QT_CONFIG( vulkan )
#include <QVulkanInstance>
#include <QVulkanFunctions>
#endif

// application namespace
namespace advsettings
{
#if QT_CONFIG( vulkan )
namespace
{
    // OpenVR returns Vulkan extensions as a single space separated string.
    QByteArrayList splitVulkanExtensions( const QByteArray& buffer )
    {
        QByteArrayList extensions = QByteArray( buffer.constData() ).split( ' ' );
        extensions.removeIf( []( const QByteArray& ext ) { return ext.isEmpty(); } );
        return extensions;
    }

    QByteArrayList getOpenVRVulkanInstanceExtensions()
    {
        if ( !vr::VRCompositor() )
            return {};
        const uint32_t size
            = vr::VRCompositor()->GetVulkanInstanceExtensionsRequired( nullptr,
                                                                       0 );
        if ( size == 0 )
            return {};
        QByteArray buffer( static_cast<qsizetype>( size ), '\0' );
        vr::VRCompositor()->GetVulkanInstanceExtensionsRequired( buffer.data(),
                                                                 size );
        return splitVulkanExtensions( buffer );
    }

    QByteArrayList
        getOpenVRVulkanDeviceExtensions( VkPhysicalDevice physicalDevice )
    {
        if ( !vr::VRCompositor() )
            return {};
        const uint32_t size
            = vr::VRCompositor()->GetVulkanDeviceExtensionsRequired(
                physicalDevice, nullptr, 0 );
        if ( size == 0 )
            return {};
        QByteArray buffer( static_cast<qsizetype>( size ), '\0' );
        vr::VRCompositor()->GetVulkanDeviceExtensionsRequired(
            physicalDevice, buffer.data(), size );
        return splitVulkanExtensions( buffer );
    }
} // namespace
#endif

int verifyCustomTickRate( const int tickRate )
{
    if ( tickRate < 1 )
    {
        return 1;
    }
    else if ( tickRate > k_maxCustomTickRate )
    {
        return k_maxCustomTickRate;
    }

    return tickRate;
}

OverlayController::OverlayController( bool desktopMode,
                                      bool noSound,
                                      QQmlEngine& qmlEngine )
    : QObject(), m_desktopMode( desktopMode ), m_noSound( noSound ),
      m_qmlEngine( qmlEngine ),
      m_verifiedCustomTickRateMs( verifyCustomTickRate( settings::getSetting(
          settings::IntSetting::APPLICATION_customTickRateMs ) ) ),
      m_actions(), m_alarm()
{
    // Arbitrarily chosen Max Length of Directory path, should be sufficient for
    // Any set-up
    const uint32_t maxLength = 16192;
    uint32_t requiredLength;

    char tempRuntimePath[maxLength];
    bool pathIsGood
        = vr::VR_GetRuntimePath( tempRuntimePath, maxLength, &requiredLength );

    // Throw Error If over 16k characters in path string
    if ( !pathIsGood )
    {
        qCritical() << "Error Finding VR Runtime Path, Attempting Recovery: ";
        uint32_t maxLengthRe = requiredLength;
        qInfo() << "Open VR reporting Required path length of: " << maxLengthRe;
    }

    m_runtimePathUrl = QUrl::fromLocalFile( tempRuntimePath );
    qInfo() << "VR Runtime Path: " << m_runtimePathUrl.toLocalFile();

    //Makes a Thread for Sound, to prevent stalls
    m_soundPlayer = std::make_unique<SoundPlayer>( soundVolume() );

    // If we have desktop mode flag ignore waht toggle says otherwise we use
    // toggle
    if ( !m_desktopMode )
    {
        m_desktopMode = desktopModeToggle();
    }

    if ( !vr::VROverlay() )
    {
        QMessageBox::critical( nullptr,
                               tr( "OpenVR Advanced Settings Overlay" ),
                               tr( "Is OpenVR running?" ) );
        throw std::runtime_error( std::string( "No Overlay interface" ) );
    }

    // Init controllers
    m_steamVRTabController.initStage1();
    m_chaperoneTabController.initStage1();
    m_moveCenterTabController.initStage1();
    m_audioTabController.initStage1();
    m_settingsTabController.initStage1();
    m_videoTabController.initStage1();
    m_rotationTabController.initStage1();

    // init action handles

    m_chaperoneTabController.setLeftHapticActionHandle(
        m_actions.leftHapticActionHandle() );
    m_chaperoneTabController.setRightHapticActionHandle(
        m_actions.rightHapticActionHandle() );
    m_chaperoneTabController.setLeftInputHandle( m_actions.leftInputHandle() );
    m_chaperoneTabController.setRightInputHandle(
        m_actions.rightInputHandle() );

    // Set qml context
    qmlEngine.rootContext()->setContextProperty( "applicationVersion",
                                                 getVersionString() );
    qmlEngine.rootContext()->setContextProperty( "vrRuntimePath",
                                                 getVRRuntimePathUrl() );

    // Pretty disgusting trick to allow qmlRegisterSingletonType to continue
    // working with the lambdas that were already there. The callback function
    // in qmlRegisterSingletonType won't work with any lambdas that capture the
    // environment. The alternative to making a static pointer to this was
    // rewriting all QML to not be singletons, which should probably be done
    // whenever possible.
    static OverlayController* const objectAddress = this;
    constexpr auto qmlSingletonImportName = "ovras.advsettings";
    qmlRegisterSingletonType<OverlayController>(
        qmlSingletonImportName,
        1,
        0,
        "OverlayController",
        []( QQmlEngine*, QJSEngine* )
        {
            QObject* obj = objectAddress;
            QQmlEngine::setObjectOwnership( obj, QQmlEngine::CppOwnership );
            return obj;
        } );
    // It is unknown if it it intended for the generic in
    // qmlRegisterSingletonType to be <SteamVRTabController> in all the
    // remaining function calls, or if it's just a copy paste accident that
    // happens to work.
    qmlRegisterSingletonType<SteamVRTabController>(
        qmlSingletonImportName,
        1,
        0,
        "SteamVRTabController",
        []( QQmlEngine*, QJSEngine* )
        {
            QObject* obj = &( objectAddress->m_steamVRTabController );
            QQmlEngine::setObjectOwnership( obj, QQmlEngine::CppOwnership );
            return obj;
        } );
    qmlRegisterSingletonType<SteamVRTabController>(
        qmlSingletonImportName,
        1,
        0,
        "ChaperoneTabController",
        []( QQmlEngine*, QJSEngine* )
        {
            QObject* obj = &( objectAddress->m_chaperoneTabController );
            QQmlEngine::setObjectOwnership( obj, QQmlEngine::CppOwnership );
            return obj;
        } );
    qmlRegisterSingletonType<SteamVRTabController>(
        qmlSingletonImportName,
        1,
        0,
        "MoveCenterTabController",
        []( QQmlEngine*, QJSEngine* )
        {
            QObject* obj = &( objectAddress->m_moveCenterTabController );
            QQmlEngine::setObjectOwnership( obj, QQmlEngine::CppOwnership );
            return obj;
        } );
    qmlRegisterSingletonType<SteamVRTabController>(
        qmlSingletonImportName,
        1,
        0,
        "FixFloorTabController",
        []( QQmlEngine*, QJSEngine* )
        {
            QObject* obj = &( objectAddress->m_fixFloorTabController );
            QQmlEngine::setObjectOwnership( obj, QQmlEngine::CppOwnership );
            return obj;
        } );
    qmlRegisterSingletonType<SteamVRTabController>(
        qmlSingletonImportName,
        1,
        0,
        "AudioTabController",
        []( QQmlEngine*, QJSEngine* )
        {
            QObject* obj = &( objectAddress->m_audioTabController );
            QQmlEngine::setObjectOwnership( obj, QQmlEngine::CppOwnership );
            return obj;
        } );
    qmlRegisterSingletonType<SteamVRTabController>(
        qmlSingletonImportName,
        1,
        0,
        "StatisticsTabController",
        []( QQmlEngine*, QJSEngine* )
        {
            QObject* obj = &( objectAddress->m_statisticsTabController );
            QQmlEngine::setObjectOwnership( obj, QQmlEngine::CppOwnership );
            return obj;
        } );
    qmlRegisterSingletonType<SteamVRTabController>(
        qmlSingletonImportName,
        1,
        0,
        "SettingsTabController",
        []( QQmlEngine*, QJSEngine* )
        {
            QObject* obj = &( objectAddress->m_settingsTabController );
            QQmlEngine::setObjectOwnership( obj, QQmlEngine::CppOwnership );
            return obj;
        } );
    qmlRegisterSingletonType<SteamVRTabController>(
        qmlSingletonImportName,
        1,
        0,
        "UtilitiesTabController",
        []( QQmlEngine*, QJSEngine* )
        {
            QObject* obj = &( objectAddress->m_utilitiesTabController );
            QQmlEngine::setObjectOwnership( obj, QQmlEngine::CppOwnership );
            return obj;
        } );
    qmlRegisterSingletonType<SteamVRTabController>(
        qmlSingletonImportName,
        1,
        0,
        "VideoTabController",
        []( QQmlEngine*, QJSEngine* )
        {
            QObject* obj = &( objectAddress->m_videoTabController );
            QQmlEngine::setObjectOwnership( obj, QQmlEngine::CppOwnership );
            return obj;
        } );
    qmlRegisterSingletonType<SteamVRTabController>(
        qmlSingletonImportName,
        1,
        0,
        "RotationTabController",
        []( QQmlEngine*, QJSEngine* )
        {
            QObject* obj = &( objectAddress->m_rotationTabController );
            QQmlEngine::setObjectOwnership( obj, QQmlEngine::CppOwnership );
            return obj;
        } );
    qmlRegisterSingletonType<alarm_clock::VrAlarm>(
        qmlSingletonImportName,
        1,
        0,
        "VrAlarm",
        []( QQmlEngine*, QJSEngine* )
        {
            QObject* obj = &( objectAddress->m_alarm );
            QQmlEngine::setObjectOwnership( obj, QQmlEngine::CppOwnership );
            return obj;
        } );

    // Grab local version number
    QStringList verNumericalString
        = QString( application_strings::applicationVersionString ).split( "-" );
    QStringList verMajorMinorPatchString = verNumericalString[0].split( "." );
    m_localVersionMajor = verMajorMinorPatchString[0].toInt();
    m_localVersionMinor = verMajorMinorPatchString[1].toInt();
    m_localVersionPatch = verMajorMinorPatchString[2].toInt();

    // Init network manager
    connect( netManager,
             SIGNAL( finished( QNetworkReply* ) ),
             this,
             SLOT( OnNetworkReply( QNetworkReply* ) ) );

    if ( !disableVersionCheck() )
    {
        QNetworkRequest netRequest;
        netRequest.setUrl( QUrl( application_strings::versionCheckUrl ) );
        netManager->get( netRequest );
    }
    else
    {
        qInfo() << "Version Check: Feature disabled. Not checking version.";
    }

    qInfo() << "TLS BACKEND: " << QSslSocket::activeBackend();
}

OverlayController::~OverlayController()
{
    Shutdown();
}

void OverlayController::exitApp()
{
    // save to settings that shutdown was safe
    setPreviousShutdownSafe( true );

    settings::saveAllSettings();

    m_moveCenterTabController.shutdown();
    // Un-mute mic before Exiting VR, as it is set at system level Not
    // Vr level.
    // m_audioTabController.setMicMuted( false, false );
    m_audioTabController.shutdown();
    m_chaperoneTabController.shutdown();

    Shutdown();
    QApplication::exit();

    qInfo() << "All systems exited.";
    exit( EXIT_SUCCESS );
    // Does not fallthrough
}

void OverlayController::Shutdown()
{
    disconnect( &m_pumpEventsTimer,
                SIGNAL( timeout() ),
                this,
                SLOT( OnTimeoutPumpEvents() ) );
    m_pumpEventsTimer.stop();

    m_soundPlayer->shutdown();

    if ( m_pRenderTimer )
    {
        disconnect( &m_renderControl,
                    SIGNAL( renderRequested() ),
                    this,
                    SLOT( OnRenderRequest() ) );
        disconnect( &m_renderControl,
                    SIGNAL( sceneChanged() ),
                    this,
                    SLOT( OnRenderRequest() ) );
        disconnect( m_pRenderTimer.get(),
                    SIGNAL( timeout() ),
                    this,
                    SLOT( renderOverlay() ) );
        m_pRenderTimer->stop();
        m_pRenderTimer.reset();
    }
    m_render_pass_descriptor.reset();
    m_render_target.reset();
    m_pDepthStencil.reset();
    m_pFBTexture.reset();
}

void OverlayController::SetWidget( QQuickItem* quickItem,
                                   const std::string& name,
                                   const std::string& key )
{
    if ( !m_desktopMode )
    {
        qDebug() << "not desktop mode";
        vr::VROverlayError overlayError
            = vr::VROverlay()->CreateDashboardOverlay(
                key.c_str(),
                name.c_str(),
                &m_ulOverlayHandle,
                &m_ulOverlayThumbnailHandle );
        if ( overlayError != vr::VROverlayError_None )
        {
            if ( overlayError == vr::VROverlayError_KeyInUse )
            {
                QMessageBox::critical(
                    nullptr,
                    tr( "OpenVR Advanced Settings Overlay" ),
                    tr( "Another instance is already running." ) );
            }
            throw std::runtime_error( std::string(
                "Failed to create Overlay: "
                + std::string( vr::VROverlay()->GetOverlayErrorNameFromEnum(
                    overlayError ) ) ) );
        }
        //TODO fine-tuning size 1450 is a tad too large
        // current is 1450 width
        vr::VROverlay()->SetOverlayWidthInMeters( m_ulOverlayHandle, 2.8f );
        vr::VROverlay()->SetOverlayInputMethod(
            m_ulOverlayHandle, vr::VROverlayInputMethod_Mouse );
        vr::VROverlay()->SetOverlayFlag(
            m_ulOverlayHandle,
            vr::VROverlayFlags_SendVRSmoothScrollEvents,
            true );

        {
            QImage thumbiconImg( ":/qt/qml/AdvancedSettings/img/icons/thumbicon.png");
            ovr_overlay_wrapper::setOverlayFromQImage(
                m_ulOverlayThumbnailHandle, thumbiconImg );
        }

        // Too many render calls in too short time overwhelm Qt and an
        // assertion gets thrown. Therefore we use an timer to delay render
        // calls
        m_pRenderTimer.reset( new QTimer() );
        m_pRenderTimer->moveToThread( qApp->thread() );
        m_pRenderTimer->setSingleShot( true );
        m_pRenderTimer->setInterval( 5 );
        connect( m_pRenderTimer.get(),
                 SIGNAL( timeout() ),
                 this,
                 SLOT( renderOverlay() ) );

        // Make Qt render on the same GPU SteamVR uses, with any extensions
        // OpenVR needs to share textures with it.
        QQuickGraphicsConfiguration graphicsConfig;
        switch ( QQuickWindow::graphicsApi() )
        {
#if QT_CONFIG( vulkan )
        case QSGRendererInterface::Vulkan:
        {
            m_vulkanInstance.reset( new QVulkanInstance );
            m_vulkanInstance->setExtensions(
                QQuickGraphicsConfiguration::preferredInstanceExtensions()
                + getOpenVRVulkanInstanceExtensions() );
            if ( !m_vulkanInstance->create() )
                throw std::runtime_error( "Cannot create vulkan instance" );

            m_window.setVulkanInstance( m_vulkanInstance.get() );

            uint64_t hmdPhysicalDevice = 0;
            vr::VRSystem()->GetOutputDevice( &hmdPhysicalDevice,
                                             vr::TextureType_Vulkan,
                                             m_vulkanInstance->vkInstance() );
            auto physicalDevice
                = reinterpret_cast<VkPhysicalDevice>( hmdPhysicalDevice );
            if ( physicalDevice != VK_NULL_HANDLE )
            {
                m_window.setGraphicsDevice(
                    QQuickGraphicsDevice::fromPhysicalDevice( physicalDevice ) );
                graphicsConfig.setDeviceExtensions(
                    getOpenVRVulkanDeviceExtensions( physicalDevice ) );
            }
            else
            {
                qWarning() << "OpenVR did not report a Vulkan output device, "
                              "using Qt's default";
            }
        }
        break;
#endif
#ifdef _WIN32
        case QSGRendererInterface::Direct3D11:
        {
            // For D3D, OpenVR returns the adapter LUID.
            uint64_t adapterLuid = 0;
            vr::VRSystem()->GetOutputDevice( &adapterLuid,
                                             vr::TextureType_DirectX );
            if ( adapterLuid != 0 )
            {
                m_window.setGraphicsDevice( QQuickGraphicsDevice::fromAdapter(
                    static_cast<quint32>( adapterLuid & 0xFFFFFFFF ),
                    static_cast<qint32>( adapterLuid >> 32 ) ) );
            }
        }
        break;
#endif
        default:
            break;
        }
        m_window.setGraphicsConfiguration( graphicsConfig );

        if ( !m_renderControl.initialize() )
            throw std::runtime_error( "could not initialize m_renderControl" );
        QRhi* rhi = this->rhi();

        qInfo() << "Started with" << rhi->backendName();

        m_pFBTexture.reset( rhi->newTexture(
            QRhiTexture::RGBA8,
            quickItem->size().toSize(),
            1,
            QRhiTexture::RenderTarget | QRhiTexture::UsedAsTransferSource ) );
        if ( !m_pFBTexture->create() )
            throw std::runtime_error( "RhiTexture not created" );

        m_pDepthStencil.reset(
            rhi->newRenderBuffer( QRhiRenderBuffer::DepthStencil,
                                  quickItem->size().toSize(),
                                  1 ) );
        if ( !m_pDepthStencil->create() )
            throw std::runtime_error( "failed to create depth-stencil buffer" );

        QRhiTextureRenderTargetDescription rtDesc{ QRhiColorAttachment(
            m_pFBTexture.get() ) };
        rtDesc.setDepthStencilBuffer( m_pDepthStencil.get() );
        m_render_target.reset( rhi->newTextureRenderTarget( rtDesc ) );
        m_render_pass_descriptor.reset(
            m_render_target->newCompatibleRenderPassDescriptor() );
        m_render_target->setRenderPassDescriptor(
            m_render_pass_descriptor.get() );
        if ( !m_render_target->create() )
            throw std::runtime_error( "failed to create render target" );

        auto qqrt
            = QQuickRenderTarget::fromRhiRenderTarget( m_render_target.get() );

        m_window.setRenderTarget( qqrt );
        quickItem->setParentItem( m_window.contentItem() );
        m_window.setGeometry( 0,
                              0,
                              static_cast<int>( quickItem->width() ),
                              static_cast<int>( quickItem->height() ) );

        vr::HmdVector2_t vecWindowSize
            = { static_cast<float>( quickItem->width() ),
                static_cast<float>( quickItem->height() ) };
        vr::VROverlay()->SetOverlayMouseScale( m_ulOverlayHandle,
                                               &vecWindowSize );

        connect( &m_renderControl,
                 SIGNAL( renderRequested() ),
                 this,
                 SLOT( OnRenderRequest() ) );
        connect( &m_renderControl,
                 SIGNAL( sceneChanged() ),
                 this,
                 SLOT( OnRenderRequest() ) );
    }

    connect( &m_pumpEventsTimer,
             SIGNAL( timeout() ),
             this,
             SLOT( OnTimeoutPumpEvents() ) );

    // Every 1ms we check if the current frame has advanced (for vsync)
    m_pumpEventsTimer.setInterval( 1 );

    m_pumpEventsTimer.start();

    m_steamVRTabController.initStage2( this );
    m_chaperoneTabController.initStage2( this );
    m_fixFloorTabController.initStage2( this );
    m_audioTabController.initStage2( this );
    m_statisticsTabController.initStage2( this );
    m_settingsTabController.initStage2( this );
    m_utilitiesTabController.initStage2( this );
    m_moveCenterTabController.initStage2( this );
    m_rotationTabController.initStage2( this );
    m_videoTabController.initStage2();

    if ( autoApplyChaperoneEnabled() )
    {
        m_chaperoneTabController.reloadChaperoneProfiles();
        auto chapindex
            = m_chaperoneTabController.getChaperoneProfileIndexFromName(
                autoApplyChaperoneName() );
        if ( chapindex.first )
        {
            qInfo() << "Auto Applying Chaperone";
            m_chaperoneTabController.applyChaperoneProfile( chapindex.second );
            // This should be the way to stop room-setup from starting... as it
            // sends steamvr a signal that it is completed
            vr::VRChaperoneSetup()->CommitWorkingCopy(
                vr::EChaperoneConfigFile_Live );
            //return;
        }
        qWarning() << "Profile Not Found for Auto Apply Chaperone!";
    }
    auto indexList = ovr_system_wrapper::getAllConnectedDevices();

    //Logging for troubleshooting
    for (auto device : indexList)
    {
        if ( vr::TrackedDeviceClass_HMD
             == ovr_system_wrapper::getDeviceClass( device ) )
        {
            qInfo() << "HMD is: "
                    << ovr_system_wrapper::getDeviceName( device );
            continue;
        }
        auto info = ovr_system_wrapper::getInt32TrackedProperty(device, vr::Prop_ControllerRoleHint_Int32);
        //auto error = info.first;
        auto ctrlRole = info.second;
        if ( vr::TrackedControllerRole_LeftHand == ctrlRole )
        {
           qInfo() << "Controller (L) is: " << ovr_system_wrapper::getDeviceName(device);
            continue;
        }
        if ( vr::TrackedControllerRole_RightHand == ctrlRole )
        {
            qInfo() << "Controller (R) is: " << ovr_system_wrapper::getDeviceName(device);
            continue;
        }
    }
    m_steamVRTabController.logCurrentBinding();
    qInfo() << "Initilizaion is complete--------------------------------------------------";
}

void OverlayController::OnRenderRequest()
{
    if ( m_pRenderTimer && !m_pRenderTimer->isActive() )
    {
        m_pRenderTimer->start();
    }
}

void OverlayController::SetOverlayFromQRhiTexture( QRhiTexture& tex )
{
    vr::Texture_t vrTex = {};
    QRhi* rhi = this->rhi();
#if QT_CONFIG( vulkan )
    // Must outlive the switch, vrTex.handle points at it.
    vr::VRVulkanTextureData_t vulkanData = {};
#endif

    switch ( rhi->backend() )
    {
    case QRhi::OpenGLES2:
    {
        // OpenVR needs a current GL context and the rendering flushed.
        if ( rhi->makeThreadLocalNativeContextCurrent() )
        {
            auto* f = QOpenGLContext::currentContext()->functions();
            //Workaround for some odd OpenGL/SteamVR issues
            f->glDisable( GL_SCISSOR_TEST );
            f->glDisable( GL_DEPTH_TEST );
            f->glDisable( GL_STENCIL_TEST );
            f->glDisable( GL_BLEND );
            f->glDisable( GL_CULL_FACE );
            f->glColorMask( GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE );
            f->glFlush();
        }
        vrTex.handle = reinterpret_cast<void*>( tex.nativeTexture().object );
        vrTex.eType = vr::TextureType_OpenGL;
        vrTex.eColorSpace = vr::ColorSpace_Auto;
    }
    break;
    case QRhi::D3D11:
    {
        vrTex.handle = reinterpret_cast<void*>( tex.nativeTexture().object );
        vrTex.eType = vr::TextureType_DirectX;
        vrTex.eColorSpace = vr::ColorSpace_Auto;
    }
    break;
#if QT_CONFIG( vulkan )
    case QRhi::Vulkan:
    {
        const QRhiVulkanNativeHandles* vulkan_handles
            = static_cast<const QRhiVulkanNativeHandles*>(
                rhi->nativeHandles() );
        vulkanData = {
            .m_nImage = tex.nativeTexture().object,
            .m_pDevice = vulkan_handles->dev,
            .m_pPhysicalDevice = vulkan_handles->physDev,
            .m_pInstance = vulkan_handles->inst->vkInstance(),
            .m_pQueue = vulkan_handles->gfxQueue,
            .m_nQueueFamilyIndex = vulkan_handles->gfxQueueIdx,
            .m_nWidth = static_cast<uint32_t>( tex.pixelSize().width() ),
            .m_nHeight = static_cast<uint32_t>( tex.pixelSize().height() ),
            // m_pFBTexture is QRhiTexture::RGBA8
            .m_nFormat = VK_FORMAT_R8G8B8A8_UNORM,
            .m_nSampleCount = static_cast<uint32_t>( tex.sampleCount() ),
        };
        vrTex.handle = &vulkanData;
        vrTex.eType = vr::TextureType_Vulkan;
        vrTex.eColorSpace = vr::ColorSpace_Auto;
    }
    break;
#endif
    default:
        qFatal() << "unimplemented backend:" << rhi->backend();
        throw std::runtime_error( "unimplemented backend" );
    }
    vr::VROverlay()->SetOverlayTexture( m_ulOverlayHandle, &vrTex );
}

#if QT_CONFIG( vulkan )
// OpenVR expects Vulkan images in VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL.
// Must be called between render() and endFrame() so the barrier is part of
// the frame's command buffer.
void OverlayController::TransitionVulkanTextureForOpenVR( QRhiTexture& tex )
{
    const QRhiTexture::NativeTexture native = tex.nativeTexture();
    const auto currentLayout = static_cast<VkImageLayout>( native.layout );
    if ( currentLayout == VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL )
        return;

    const auto* rhiHandles = static_cast<const QRhiVulkanNativeHandles*>(
        rhi()->nativeHandles() );
    QRhiCommandBuffer* cb = m_renderControl.commandBuffer();

    cb->beginExternal();
    const auto* cbHandles
        = static_cast<const QRhiVulkanCommandBufferNativeHandles*>(
            cb->nativeHandles() );

    VkImageMemoryBarrier barrier = {};
    barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    barrier.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    barrier.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
    barrier.oldLayout = currentLayout;
    barrier.newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image = reinterpret_cast<VkImage>( native.object );
    barrier.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };

    rhiHandles->inst->deviceFunctions( rhiHandles->dev )
        ->vkCmdPipelineBarrier( cbHandles->commandBuffer,
                                VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
                                VK_PIPELINE_STAGE_TRANSFER_BIT,
                                0,
                                0,
                                nullptr,
                                0,
                                nullptr,
                                1,
                                &barrier );
    cb->endExternal();

    // Tell QRhi about the new layout so it transitions back on the next frame.
    tex.setNativeLayout( VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL );
}
#endif

void OverlayController::renderOverlay()
{
    if ( !m_desktopMode )
    {
        // skip rendering if the overlay isn't visible
        if ( !vr::VROverlay()
             || ( !vr::VROverlay()->IsOverlayVisible( m_ulOverlayHandle )
                  && !vr::VROverlay()->IsOverlayVisible(
                      m_ulOverlayThumbnailHandle ) ) )
            return;
        m_renderControl.polishItems();
        m_renderControl.beginFrame();
        m_renderControl.sync();
        m_renderControl.render();
#if QT_CONFIG( vulkan )
        if ( rhi()->backend() == QRhi::Vulkan )
        {
            TransitionVulkanTextureForOpenVR( *m_pFBTexture );
        }
#endif
        m_renderControl.endFrame();

        SetOverlayFromQRhiTexture( *m_pFBTexture );
    }
}

bool OverlayController::pollNextEvent( vr::VROverlayHandle_t ulOverlayHandle,
                                       vr::VREvent_t* pEvent )
{
    if ( isDesktopMode() )
    {
        return vr::VRSystem()->PollNextEvent( pEvent, sizeof( vr::VREvent_t ) );
    }
    else
    {
        return vr::VROverlay()->PollNextOverlayEvent(
            ulOverlayHandle, pEvent, sizeof( vr::VREvent_t ) );
    }
}

QPointF OverlayController::getMousePositionForEvent( vr::VREvent_Mouse_t mouse )
{
    float y = m_window.height() - mouse.y;
//10/15/26 I think that this isn't required my testing shows inverting of mouse when not necessary
//#ifdef __linux__
//    float h = static_cast<float>( m_window.height() );
//    y = h - y;
//#endif
    return { mouse.x, y };
}

// Mouse events must go through QGuiApplication's input pipeline rather than
// being sent to the window directly. QT6 change

//This along with QRhi is technically part of QGUI Private.
//Minor Version changes could break it, but is required.
void OverlayController::sendMouseEvent( QEvent::Type type,
                                        const QPointF& pos,
                                        Qt::MouseButton button )
{
    QWindowSystemInterface::handleMouseEvent<
        QWindowSystemInterface::SynchronousDelivery>(
        &m_window,
        pos,
        m_window.mapToGlobal( pos ),
        m_lastMouseButtons,
        button,
        type );
}

void OverlayController::processMediaKeyBindings()
{
    if ( m_actions.nextSong() )
    {
        m_utilitiesTabController.sendMediaNextSong();
    }
    if ( m_actions.previousSong() )
    {
        m_utilitiesTabController.sendMediaPreviousSong();
    }
    if ( m_actions.pausePlaySong() )
    {
        m_utilitiesTabController.sendMediaPausePlay();
    }
    if ( m_actions.stopSong() )
    {
        m_utilitiesTabController.sendMediaStopSong();
    }
}

void OverlayController::processMotionBindings()
{
    // Execution order for moveCenterTabController actions is important.
    // Don't reorder these. Override actions must always come after normal
    // because active priority is set based on which action is "newest"
    // normal actions:
    m_moveCenterTabController.leftHandSpaceDrag(
        m_actions.leftHandSpaceDrag() );
    m_moveCenterTabController.rightHandSpaceDrag(
        m_actions.rightHandSpaceDrag() );
    m_moveCenterTabController.leftHandSpaceTurn(
        m_actions.leftHandSpaceTurn() );
    m_moveCenterTabController.rightHandSpaceTurn(
        m_actions.rightHandSpaceTurn() );
    m_moveCenterTabController.gravityToggleAction( m_actions.gravityToggle() );
    m_moveCenterTabController.gravityReverseAction(
        m_actions.gravityReverse() );
    m_moveCenterTabController.heightToggleAction( m_actions.heightToggle() );
    m_moveCenterTabController.resetOffsets( m_actions.resetOffsets() );
    m_moveCenterTabController.applyOffsets( m_actions.applyOffsets() );
    m_moveCenterTabController.snapTurnLeft( m_actions.snapTurnLeft() );
    m_moveCenterTabController.snapTurnRight( m_actions.snapTurnRight() );
    m_moveCenterTabController.smoothTurnLeft( m_actions.smoothTurnLeft() );
    m_moveCenterTabController.smoothTurnRight( m_actions.smoothTurnRight() );
    m_moveCenterTabController.xAxisLockToggle( m_actions.xAxisLockToggle() );
    m_moveCenterTabController.yAxisLockToggle( m_actions.yAxisLockToggle() );
    m_moveCenterTabController.zAxisLockToggle( m_actions.zAxisLockToggle() );

    // override actions:
    m_moveCenterTabController.optionalOverrideLeftHandSpaceDrag(
        m_actions.optionalOverrideLeftHandSpaceDrag() );
    m_moveCenterTabController.optionalOverrideRightHandSpaceDrag(
        m_actions.optionalOverrideRightHandSpaceDrag() );
    m_moveCenterTabController.optionalOverrideLeftHandSpaceTurn(
        m_actions.optionalOverrideLeftHandSpaceTurn() );
    m_moveCenterTabController.optionalOverrideRightHandSpaceTurn(
        m_actions.optionalOverrideRightHandSpaceTurn() );
    m_moveCenterTabController.swapSpaceDragToLeftHandOverride(
        m_actions.swapSpaceDragToLeftHandOverride() );
    m_moveCenterTabController.swapSpaceDragToRightHandOverride(
        m_actions.swapSpaceDragToRightHandOverride() );
    m_moveCenterTabController.customSpaceDrag( m_actions.customSpaceDrag() );
    m_moveCenterTabController.leftHandSpaceOrient(
        m_actions.leftHandSpaceOrient() );
    m_moveCenterTabController.rightHandSpaceOrient(
        m_actions.rightHandSpaceOrient() );
    m_moveCenterTabController.customSpaceOrient(
        m_actions.customSpaceOrient() );
}

void OverlayController::processChaperoneBindings()
{
    if ( m_actions.chaperoneToggle() )
    {
        m_chaperoneTabController.setDisableChaperone(
            !( m_chaperoneTabController.disableChaperone() ), true );
    }
    m_chaperoneTabController.setProxState( m_actions.proxState() );
    m_chaperoneTabController.addLeftHapticClick(
        m_actions.addLeftHapticClick() );
    m_chaperoneTabController.addRightHapticClick(
        m_actions.addRightHapticClick() );
}

void OverlayController::processPushToTalkBindings()
{
    const auto pushToTalkCannotChange = !m_audioTabController.pttChangeValid();
    const auto pushToTalkEnabled = m_audioTabController.pttEnabled();

    const auto proxSensorActivated = m_actions.proxState();
    const auto useProxSensor = m_audioTabController.micProximitySensorCanMute();

    if ( useProxSensor )
    {
        if ( !proxSensorActivated )
        {
            m_audioTabController.setMicMuted( true );
            return;
        }
        // strictly speaking this is not the most elegant solution, but
        // should work well enough.
        else if ( !pushToTalkEnabled )
        {
            m_audioTabController.setMicMuted( false );
        }
    }

    if ( pushToTalkCannotChange || !pushToTalkEnabled )
    {
        return;
    }

    const auto pushToTalkButtonActivated = m_actions.pushToTalk();
    const auto pushToTalkCurrentlyActive = m_audioTabController.pttActive();

    if ( pushToTalkButtonActivated && !pushToTalkCurrentlyActive )
    {
        m_audioTabController.startPtt();
    }
    else if ( !pushToTalkButtonActivated && pushToTalkCurrentlyActive )
    {
        m_audioTabController.stopPtt();
    }
}

void OverlayController::processKeyboardBindings()
{
    if ( m_actions.keyboardOne() )
    {
        const auto commands = settings::getSetting(
            settings::StringSetting::KEYBOARDSHORTCUT_keyboardOne );

        sendStringAsInput( commands );
    }

    if ( m_actions.keyboardTwo() )
    {
        const auto commands = settings::getSetting(
            settings::StringSetting::KEYBOARDSHORTCUT_keyboardTwo );

        sendStringAsInput( commands );
    }

    if ( m_actions.keyboardThree() )
    {
        const auto commands = settings::getSetting(
            settings::StringSetting::KEYBOARDSHORTCUT_keyboardThree );

        sendStringAsInput( commands );
    }
    // Press Key One
    if ( m_actions.keyPressMisc() && !m_keyPressOneState )
    {
        const auto commands = settings::getSetting(
            settings::StringSetting::KEYBOARDSHORTCUT_keyPressMisc );
        sendFirstCharAsInput( commands, KeyStatus::Down );
        m_keyPressOneState = true;
    }
    if ( m_keyPressOneState && !m_actions.keyPressMisc() )
    {
        const auto commands = settings::getSetting(
            settings::StringSetting::KEYBOARDSHORTCUT_keyPressMisc );
        sendFirstCharAsInput( commands, KeyStatus::Up );
        m_keyPressOneState = false;
    }

    // Press Key Two
    if ( m_actions.keyPressSystem() && !m_keyPressTwoState )
    {
        const auto commands = settings::getSetting(
            settings::StringSetting::KEYBOARDSHORTCUT_keyPressSystem );
        sendFirstCharAsInput( commands, KeyStatus::Down );
        m_keyPressTwoState = true;
    }
    if ( m_keyPressTwoState && !m_actions.keyPressSystem() )
    {
        const auto commands = settings::getSetting(
            settings::StringSetting::KEYBOARDSHORTCUT_keyPressSystem );
        sendFirstCharAsInput( commands, KeyStatus::Up );
        m_keyPressTwoState = false;
    }
}

void OverlayController::processExclusiveInputBinding()
{
    if ( m_actions.exclusiveInputToggle() && exclusiveInputEnabled() )
    {
        m_exclusiveState = !m_exclusiveState;
        m_actions.systemActionSetOnlyEnabled( !m_exclusiveState );
        m_actions.actionSetPriorityToggle( m_exclusiveState );
    }
}

void OverlayController::processRotationBindings()
{
    if ( m_actions.autoTurnToggle() )
    {
        m_rotationTabController.setAutoTurnEnabled(
            !( m_rotationTabController.autoTurnEnabled() ) );
    }
}
/*!
Checks if an action has been activated and dispatches the related action if
it has been.
*/
void OverlayController::processInputBindings()
{
    processExclusiveInputBinding();

    processMediaKeyBindings();

    processMotionBindings();

    processPushToTalkBindings();

    processChaperoneBindings();

    processKeyboardBindings();

    processRotationBindings();
}

bool OverlayController::exclusiveInputEnabled() const
{
    return settings::getSetting(
        settings::BoolSetting::APPLICATION_enableExclusiveInput );
}

void OverlayController::setExclusiveInputEnabled( bool value, bool notify )
{
    settings::setSetting(
        settings::BoolSetting::APPLICATION_enableExclusiveInput, value );
    // Note: These Calls technically modify data that could be accessed
    // elsewhere and cause threading issues. Since this should only be
    // accessible in dashboard, and input is disabled while dashboard is up,
    // there should be no reason to lock it. If it becomes an issue this needs
    // to be locked with a mutex or similiar against the
    // processexclusivebindings
    if ( value )
    {
        // Re-Enable Required SteamVR key every toggle just in case.
        ovr_settings_wrapper::setBool(
            vr::k_pch_SteamVR_Section,
            vr::k_pch_SteamVR_AllowGlobalActionSetPriority,
            value );

        // To setup Exclusive Input OVRAS actions should be off besides System
        // (+haptics) which are always on.
        m_actions.systemActionSetOnlyEnabled( true );
    }
    else
    {
        // Enable All Action Sets
        m_actions.systemActionSetOnlyEnabled( false );
        // Remove All priority
        m_actions.actionSetPriorityToggle( false );
    }
    if ( notify )
    {
        emit exclusiveInputEnabledChanged( value );
    }
}
void OverlayController::setAutoApplyChaperoneEnabled( bool value, bool notify )
{
    settings::setSetting( settings::BoolSetting::APPLICATION_autoApplyChaperone,
                          value );
    if ( notify )
    {
        emit autoApplyChaperoneEnabledChanged( value );
    }
}

std::string OverlayController::autoApplyChaperoneName()
{
    return settings::getSetting(
        settings::StringSetting::APPLICATION_autoApplyChaperoneName );
}

Q_INVOKABLE void OverlayController::setAutoChapProfileName( int index )
{
    std::string value
        = m_chaperoneTabController.getChaperoneProfileName( index )
              .toStdString();
    settings::setSetting(
        settings::StringSetting::APPLICATION_autoApplyChaperoneName, value );
}

bool OverlayController::autoApplyChaperoneEnabled() const
{
    return settings::getSetting(
        settings::BoolSetting::APPLICATION_autoApplyChaperone );
}

bool OverlayController::crashRecoveryDisabled() const
{
    return settings::getSetting(
        settings::BoolSetting::APPLICATION_crashRecoveryDisabled2 );
}

void OverlayController::setCrashRecoveryDisabled( bool value, bool notify )
{
    settings::setSetting(
        settings::BoolSetting::APPLICATION_crashRecoveryDisabled2, value );
    if ( notify )
    {
        emit crashRecoveryDisabledChanged( value );
    }
}

bool OverlayController::vsyncDisabled() const
{
    return settings::getSetting(
        settings::BoolSetting::APPLICATION_vsyncDisabled );
}

void OverlayController::setVsyncDisabled( bool value, bool notify )
{
    settings::setSetting( settings::BoolSetting::APPLICATION_vsyncDisabled,
                          value );
    if ( notify )
    {
        emit vsyncDisabledChanged( value );
    }
}

bool OverlayController::enableDebug() const
{
    return settings::getSetting(
        settings::BoolSetting::APPLICATION_enableDebug );
}

void OverlayController::setEnableDebug( bool value, bool notify )
{
    settings::setSetting( settings::BoolSetting::APPLICATION_enableDebug,
                          value );
    if ( notify )
    {
        emit enableDebugChanged( value );
    }
}

bool OverlayController::disableVersionCheck() const
{
    return settings::getSetting(
        settings::BoolSetting::APPLICATION_disableVersionCheck );
}

void OverlayController::setDisableVersionCheck( bool value, bool notify )
{
    if ( !value )
    {
        QNetworkRequest netRequest;
        netRequest.setUrl( QUrl( application_strings::versionCheckUrl ) );
        netManager->get( netRequest );
    }
    settings::setSetting(
        settings::BoolSetting::APPLICATION_disableVersionCheck, value );
    if ( notify )
    {
        emit disableVersionCheckChanged( value );
    }
}

bool OverlayController::newVersionDetected() const
{
    return m_newVersionDetected;
}

void OverlayController::setNewVersionDetected( bool value, bool notify )
{
    if ( m_newVersionDetected == value )
    {
        return;
    }
    m_newVersionDetected = value;
    if ( notify )
    {
        emit newVersionDetectedChanged( m_newVersionDetected );
    }
}

QString OverlayController::versionCheckText() const
{
    return m_versionCheckText;
}

void OverlayController::setVersionCheckText( QString value, bool notify )
{
    m_versionCheckText = value;
    qInfo() << "m_versionCheckText = " << m_versionCheckText;
    if ( notify )
    {
        emit versionCheckTextChanged( m_versionCheckText );
    }
}

void OverlayController::setPreviousShutdownSafe( bool value )
{
    settings::setSetting(
        settings::BoolSetting::APPLICATION_previousShutdownSafe, value );
}

int OverlayController::customTickRateMs() const
{
    return m_verifiedCustomTickRateMs;
}

void OverlayController::setCustomTickRateMs( int value, bool notify )
{
    const auto verifiedTickRate = verifyCustomTickRate( value );

    settings::setSetting( settings::IntSetting::APPLICATION_customTickRateMs,
                          verifiedTickRate );
    m_verifiedCustomTickRateMs = verifiedTickRate;

    if ( notify )
    {
        emit customTickRateMsChanged( verifiedTickRate );
    }
}

// vsync implementation:
// this function triggers every 1ms
// this function should remain lightweight and only check if it's time to
// run mainEventLoop() or not.
void OverlayController::OnTimeoutPumpEvents()
{
    if ( vsyncDisabled() )
    {
        // check if it's time for a custom tick rate tick
        if ( m_customTickRateCounter > customTickRateMs() )
        {
            mainEventLoop();
            m_customTickRateCounter = 0;
            updateRate.incrementCounter();
        }
        else
        {
            m_customTickRateCounter++;
        }
    }

    // vsync is enabled
    else
    {
        // get the current frame number from the VRSystem frame counter
        vr::VRSystem()->GetTimeSinceLastVsync( nullptr, &m_currentFrame );

        // Check if we are in the next frame yet
        if ( m_currentFrame > m_lastFrame )
        {
            // If the frame has advanced since last check, it's time for our
            // main event loop. (this function should trigger about every
            // 11ms assuming 90fps compositor)
            mainEventLoop();
            updateRate.incrementCounter();

            // wait for the next frame after executing our main event loop
            // once.
            m_lastFrame = m_currentFrame;
            m_vsyncTooLateCounter = 0;
        }
        else if ( m_vsyncTooLateCounter >= k_nonVsyncTickRate )
        {
            mainEventLoop();
            // m_lastFrame = m_currentFrame + 1 skips the next vsync frame
            // in case it was just about to trigger, to prevent double
            // updates faster than 11ms.
            m_lastFrame = m_currentFrame + 1;
            m_vsyncTooLateCounter = 0;
        }
        else
        {
            m_vsyncTooLateCounter++;
        }
    }
}

void OverlayController::mainEventLoop()
{
    if ( !vr::VRSystem() )
        return;

    m_actions.UpdateStates();

    processInputBindings();

    vr::VREvent_t vrEvent;
    //bool chaperoneDataAlreadyUpdated = false;
    while ( pollNextEvent( m_ulOverlayHandle, &vrEvent ) )
    {
        switch ( vrEvent.eventType )
        {
        case vr::VREvent_MouseMove:
        {
            QPointF ptNewMouse = getMousePositionForEvent( vrEvent.data.mouse );
            if ( ptNewMouse != m_ptLastMouse )
            {
                m_ptLastMouse = ptNewMouse;
                sendMouseEvent( QEvent::MouseMove, ptNewMouse, Qt::NoButton );
                OnRenderRequest();
            }
        }
        break;

        case vr::VREvent_MouseButtonDown:
        {
            QPointF ptNewMouse = getMousePositionForEvent( vrEvent.data.mouse );
            Qt::MouseButton button
                = vrEvent.data.mouse.button == vr::VRMouseButton_Right
                      ? Qt::RightButton
                      : Qt::LeftButton;
            m_lastMouseButtons |= button;
            sendMouseEvent( QEvent::MouseButtonPress, ptNewMouse, button );
        }
        break;

        case vr::VREvent_MouseButtonUp:
        {
            QPointF ptNewMouse = getMousePositionForEvent( vrEvent.data.mouse );
            Qt::MouseButton button
                = vrEvent.data.mouse.button == vr::VRMouseButton_Right
                      ? Qt::RightButton
                      : Qt::LeftButton;
            m_lastMouseButtons &= ~button;
            sendMouseEvent( QEvent::MouseButtonRelease, ptNewMouse, button );
        }
        break;

        case vr::VREvent_ScrollSmooth:
        {
            // Wheel speed is defined as 1/8 of a degree
            QWheelEvent wheelEvent(
                m_ptLastMouse,
                m_window.mapToGlobal( m_ptLastMouse ),
                QPoint(),
                QPoint( static_cast<int>( vrEvent.data.scroll.xdelta
                                          * ( 360.0f * 8.0f ) ),
                        static_cast<int>( vrEvent.data.scroll.ydelta
                                          * ( 360.0f * 8.0f ) ) ),
                m_lastMouseButtons,
                Qt::KeyboardModifiers::fromInt( 0 ),
                Qt::ScrollPhase::NoScrollPhase,
                false );
            QCoreApplication::sendEvent( &m_window, &wheelEvent );
        }
        break;

        case vr::VREvent_OverlayShown:
        {
            m_window.update();
        }
        break;

        case vr::VREvent_Quit:
        {
            qInfo() << "Received quit request.";
            vr::VRSystem()->AcknowledgeQuit_Exiting(); // Let us buy some
                                                       // time just in case

            exitApp();
            // Won't fallthrough, but also exitApp() wont, but QT won't
            // acknowledge
            exit( EXIT_SUCCESS );
        }

        case vr::VREvent_DashboardActivated:
        {
            qDebug() << "Dashboard activated";
            m_dashboardVisible = true;
        }
        break;

        case vr::VREvent_DashboardDeactivated:
        {
            qDebug() << "Dashboard deactivated";
            m_dashboardVisible = false;
            settings::saveChangedSettings();
            if(0UL != m_lastTextUID){
                submitLastTextField(m_lastTextUID);
                m_lastTextUID = 0;
            }
        }
        break;

        case vr::VREvent_HideKeyboard:
        {
            m_keyboardUID = 0;
            if(0UL != m_lastTextUID){
                submitLastTextField(m_lastTextUID);
                m_lastTextUID = 0;
            }
        }
        break;

        case vr::VREvent_KeyboardCharInput:
        {
            char keyboardBuffer[64];
            vr::VROverlay()->GetKeyboardText( keyboardBuffer, 64 );
            emit keyBoardInputSignal( QString( keyboardBuffer ),
                                      static_cast<unsigned long>(
                                          vrEvent.data.keyboard.uUserValue ) );
            m_lastTextUID = static_cast<unsigned long>(vrEvent.data.keyboard.uUserValue);
        }
        // case vr::VREvent_KeyboardDone:
        // {
        //     char keyboardBuffer[1024];
        //     vr::VROverlay()->GetKeyboardText( keyboardBuffer, 1024 );
        //     emit keyBoardInputSignal( QString( keyboardBuffer ),
        //                               static_cast<unsigned long>(
        //                                   vrEvent.data.keyboard.uUserValue ) );
        // }
        break;

        case vr::VREvent_SeatedZeroPoseReset:
        case vr::VREvent_StandingZeroPoseReset:
        {
            m_incomingReset = true;
        }
        break;

        //TODO 8/6/2025, I don't this is necessary anymore, but marking until further testing
        // Multiple ChaperoneUniverseHasChanged are often
        // emitted at the same time (some with a little bit of
        // delay) There is no sure way to recognize redundant
        // events, we can only exclude redundant events during
        // the same call of OnTimeoutPumpEvents() INFO Removed
        // logging on play space mover for possible crashing
        // issues.
        // case vr::VREvent_ChaperoneUniverseHasChanged:
        // {
        //     uint64_t previousUniverseId
        //         = vrEvent.data.chaperone.m_nPreviousUniverse;
        //     uint64_t currentUniverseId
        //         = vrEvent.data.chaperone.m_nCurrentUniverse;
        //     LOG( INFO )
        //         << "(VREvent) ChaperoneUniverseHasChanged... Previous : "
        //         << previousUniverseId << " Current:" << currentUniverseId;
        //     if ( !chaperoneDataAlreadyUpdated )
        //     {
        //         m_chaperoneUtils.loadChaperoneData();
        //         chaperoneDataAlreadyUpdated = true;
        //     }
        //     //TODO 8/3/2026 With newer steamvr Updates, this is not same reliable behavior.
        //     //Valve thought they saw issue, but Moving away from a potentially un-reliable metric is preffered
        //     //Additionally, some of the related effects are marked as deprected via openvr
        //     //It appears, as vavle would prefer to deprecate the whole stack or already has.
        //     // if ( previousUniverseId == 0
        //     //      && !m_moveCenterTabController.isInitComplete() )
        //     // {
        //     //     m_moveCenterTabController.zeroOffsets();
        //     // }
        // }
        break;
        case vr::VREvent_Input_ActionManifestReloaded:
        {
            if ( m_steamVRTabController.perAppBindEnabled() )
            {
                m_steamVRTabController.applyAllCustomBindings();
            }
        }
        break;
        default:
            break;
        }
    }
    if ( m_incomingReset )
    {
        m_incomingReset = false;
        m_moveCenterTabController.incomingZeroReset();
    }

    vr::TrackedDevicePose_t devicePoses[vr::k_unMaxTrackedDeviceCount];
    vr::VRSystem()->GetDeviceToAbsoluteTrackingPose(
        vr::TrackingUniverseStanding,
        0.0f,
        devicePoses,
        vr::k_unMaxTrackedDeviceCount );

    // HMD/Controller Velocities
    auto leftId = vr::VRSystem()->GetTrackedDeviceIndexForControllerRole(
        vr::TrackedControllerRole_LeftHand );
    float leftSpeed = 0.0f;
    if ( leftId != vr::k_unTrackedDeviceIndexInvalid
         && devicePoses[leftId].bPoseIsValid
         && devicePoses[leftId].eTrackingResult
                == vr::TrackingResult_Running_OK )
    {
        auto& vel = devicePoses[leftId].vVelocity.v;
        leftSpeed
            = std::sqrt( vel[0] * vel[0] + vel[1] * vel[1] + vel[2] * vel[2] );
    }
    auto rightId = vr::VRSystem()->GetTrackedDeviceIndexForControllerRole(
        vr::TrackedControllerRole_RightHand );
    auto rightSpeed = 0.0f;
    if ( rightId != vr::k_unTrackedDeviceIndexInvalid
         && devicePoses[rightId].bPoseIsValid
         && devicePoses[rightId].eTrackingResult
                == vr::TrackingResult_Running_OK )
    {
        auto& vel = devicePoses[rightId].vVelocity.v;
        rightSpeed
            = std::sqrt( vel[0] * vel[0] + vel[1] * vel[1] + vel[2] * vel[2] );
    }
    auto universe = vr::VRCompositor()->GetTrackingSpace();
    m_moveCenterTabController.eventLoopTick( universe, devicePoses );
    m_utilitiesTabController.eventLoopTick();
    m_statisticsTabController.eventLoopTick(
        devicePoses, leftSpeed, rightSpeed );
    m_chaperoneTabController.eventLoopTick( universe, devicePoses );
    m_audioTabController.eventLoopTick();
    m_rotationTabController.eventLoopTick( devicePoses );

    m_alarm.eventLoopTick();

    if ( vr::VROverlay()->IsDashboardVisible() || m_desktopMode )
    {
        m_settingsTabController.dashboardLoopTick();
        m_steamVRTabController.dashboardLoopTick();
        m_fixFloorTabController.dashboardLoopTick( devicePoses );
        m_videoTabController.dashboardLoopTick();
        m_chaperoneTabController.dashboardLoopTick();
    }

    if ( m_ulOverlayThumbnailHandle != vr::k_ulOverlayHandleInvalid )
    {
        while ( vr::VROverlay()->PollNextOverlayEvent(
            m_ulOverlayThumbnailHandle, &vrEvent, sizeof( vrEvent ) ) )
        {
            switch ( vrEvent.eventType )
            {
            case vr::VREvent_OverlayShown:
            {
                m_window.update();
            }
            break;
            }
        }
    }
}

void OverlayController::RotateUniverseCenter(
    vr::ETrackingUniverseOrigin universe,
    float yAngle,
    bool adjustBounds,
    bool commit )
{
    if ( yAngle != 0.0f )
    {
        // if ( commit )
        // {
        //     vr::VRChaperoneSetup()->HideWorkingSetPreview();
        //     vr::VRChaperoneSetup()->RevertWorkingCopy();
        // }
        vr::HmdMatrix34_t curPos;
        auto calState = vr::VRChaperone()->GetCalibrationState();
        qInfo() << "Calibration State on Rotate is: " << calState;
        if ( universe == vr::TrackingUniverseStanding )
        {
            vr::VRChaperoneSetup()->GetWorkingStandingZeroPoseToRawTrackingPose(
                &curPos );
        }
        else if(universe == vr::TrackingUniverseSeated)
        {
            vr::VRChaperoneSetup()->GetWorkingSeatedZeroPoseToRawTrackingPose(
                &curPos );
        }
        else
        {
            //TODO 8/3/26, will see if this causes issues
            //should exclusively happen with openxr
            qInfo() << "rotating on undefined tracking universe probably openxr";
            vr::VRChaperoneSetup()->GetLiveSeatedZeroPoseToRawTrackingPose(&curPos);
        }

        vr::HmdMatrix34_t rotMat;
        vr::HmdMatrix34_t newPos;
        utils::initRotationMatrix( rotMat, 1, yAngle );
        utils::matMul33( newPos, rotMat, curPos );
        newPos.m[0][3] = curPos.m[0][3];
        newPos.m[1][3] = curPos.m[1][3];
        newPos.m[2][3] = curPos.m[2][3];
        if ( universe == vr::TrackingUniverseStanding )
        {
            vr::VRChaperoneSetup()->SetWorkingStandingZeroPoseToRawTrackingPose(
                &newPos );
        }
        else
        {
            vr::VRChaperoneSetup()->SetWorkingSeatedZeroPoseToRawTrackingPose(
                &newPos );
        }
        if ( adjustBounds && universe == vr::TrackingUniverseStanding )
        {
            RotateCollisionBounds( -yAngle, false );
        }
        if ( commit )
        {
            vr::VRChaperoneSetup()->CommitWorkingCopy(
                vr::EChaperoneConfigFile_Live );
        }
    }
}

void OverlayController::AddOffsetToCollisionBounds( unsigned axisId,
                                                    float offset,
                                                    bool commit )
{
    float offsetArray[3] = { 0, 0, 0 };
    offsetArray[axisId] = offset;
    AddOffsetToCollisionBounds( offsetArray, commit );
}

void OverlayController::AddOffsetToCollisionBounds( float offset[3],
                                                    bool commit )
{
    // Apparently Valve sanity-checks the y-coordinates of the collision
    // bounds (and only the y-coordinates) I can move the bounds on the
    // xz-plane, I can make the "ceiling" of the chaperone cage
    // lower/higher, but when I dare to set one single lower corner to
    // something non-zero, every corner gets its y-coordinates reset to the
    // defaults.
    if ( commit )
    {
        vr::VRChaperoneSetup()->HideWorkingSetPreview();
        vr::VRChaperoneSetup()->RevertWorkingCopy();
    }
    unsigned collisionBoundsCount = 0;
    vr::VRChaperoneSetup()->GetWorkingCollisionBoundsInfo(
        nullptr, &collisionBoundsCount );
    if ( collisionBoundsCount > 0 )
    {
        vr::HmdQuad_t* collisionBounds
            = new vr::HmdQuad_t[collisionBoundsCount];
        vr::VRChaperoneSetup()->GetWorkingCollisionBoundsInfo(
            collisionBounds, &collisionBoundsCount );
        for ( unsigned b = 0; b < collisionBoundsCount; b++ )
        {
            for ( unsigned c = 0; c < 4; c++ )
            {
                collisionBounds[b].vCorners[c].v[0] += offset[0];

                // keep the lower corners on the ground so it doesn't reset
                // all y cooridinates. this causes the caperone to "grow" up
                // instead of not moving up at all. note that Valve still
                // forces a minimum height so we can't go into the ground
                if ( collisionBounds[b].vCorners[c].v[1] != 0 )
                {
                    collisionBounds[b].vCorners[c].v[1] += offset[1];
                }
                collisionBounds[b].vCorners[c].v[2] += offset[2];
            }
        }
        vr::VRChaperoneSetup()->SetWorkingCollisionBoundsInfo(
            collisionBounds, collisionBoundsCount );
        delete[] collisionBounds;
    }
    if ( commit && collisionBoundsCount > 0 )
    {
        vr::VRChaperoneSetup()->CommitWorkingCopy(
            vr::EChaperoneConfigFile_Live );
    }
}

void OverlayController::RotateCollisionBounds( float angle, bool commit )
{
    if ( commit )
    {
        vr::VRChaperoneSetup()->HideWorkingSetPreview();
        vr::VRChaperoneSetup()->RevertWorkingCopy();
    }
    unsigned collisionBoundsCount = 0;
    vr::VRChaperoneSetup()->GetWorkingCollisionBoundsInfo(
        nullptr, &collisionBoundsCount );
    if ( collisionBoundsCount > 0 )
    {
        vr::HmdQuad_t* collisionBounds
            = new vr::HmdQuad_t[collisionBoundsCount];
        vr::VRChaperoneSetup()->GetWorkingCollisionBoundsInfo(
            collisionBounds, &collisionBoundsCount );

        vr::HmdMatrix34_t rotMat;
        utils::initRotationMatrix( rotMat, 1, angle );
        for ( unsigned b = 0; b < collisionBoundsCount; b++ )
        {
            for ( unsigned c = 0; c < 4; c++ )
            {
                auto& corner = collisionBounds[b].vCorners[c];
                vr::HmdVector3_t newVal;
                utils::matMul33( newVal, rotMat, corner );
                corner = newVal;
            }
        }
        vr::VRChaperoneSetup()->SetWorkingCollisionBoundsInfo(
            collisionBounds, collisionBoundsCount );
        delete[] collisionBounds;
    }
    if ( commit && collisionBoundsCount > 0 )
    {
        vr::VRChaperoneSetup()->CommitWorkingCopy(
            vr::EChaperoneConfigFile_Live );
    }
}

bool OverlayController::isPreviousShutdownSafe()
{
    return settings::getSetting(
        settings::BoolSetting::APPLICATION_previousShutdownSafe );
}

QString OverlayController::getVersionString()
{
    return QString( application_strings::applicationVersionString );
}

QUrl OverlayController::getVRRuntimePathUrl()
{
    return m_runtimePathUrl;
}

bool OverlayController::soundDisabled()
{
    return m_noSound;
}

const vr::VROverlayHandle_t& OverlayController::overlayHandle()
{
    return m_ulOverlayHandle;
}

const vr::VROverlayHandle_t& OverlayController::overlayThumbnailHandle()
{
    return m_ulOverlayThumbnailHandle;
}

void OverlayController::showKeyboard( QString existingText,
                                      unsigned long userValue )
{
    // vr::VROverlay()->ShowKeyboardForOverlay(
    //     m_ulOverlayHandle,
    //     vr::k_EGamepadTextInputModeNormal,
    //     vr::k_EGamepadTextInputLineModeSingleLine,
    //     0,
    //     "Advanced Settings Overlay",
    //     1024,
    //     existingText.toStdString().c_str(),
    //     userValue );
    vr::VROverlay()->ShowKeyboardForOverlay(
        m_ulOverlayHandle,
        vr::k_EGamepadTextInputModeNormal,
        vr::k_EGamepadTextInputLineModeSingleLine,
        vr::KeyboardFlag_Minimal + vr::KeyboardFlag_HideDoneKey,
        "Advanced Settings Overlay",
        1024,
        existingText.toStdString().c_str(),
        userValue );
    m_keyboardUID = userValue;
    setKeyboardPos();
}

void OverlayController::hideKeyboard( unsigned long userValue )
{
    if ( userValue != m_keyboardUID )
    {
        return;
    }
    m_keyboardUID = 0;
    vr::VROverlay()->HideKeyboard();
}

void OverlayController::setKeyboardPos()
{
    vr::HmdVector2_t emptyvec;
    emptyvec.v[0] = 0;
    emptyvec.v[1] = 0;
    vr::HmdRect2_t empty;
    empty.vTopLeft = emptyvec;
    empty.vBottomRight = emptyvec;
    vr::VROverlay()->SetKeyboardPositionForOverlay( m_ulOverlayHandle, empty );
}

void OverlayController::setSoundVolume( double value, bool notify )
{
    m_soundPlayer->setVolume( value );
    settings::setSetting( settings::DoubleSetting::APPLICATION_appVolume,
                          value );
    if ( notify )
    {
        emit soundVolumeChanged( value );
    }
}

double OverlayController::soundVolume() const
{
    return settings::getSetting(
        settings::DoubleSetting::APPLICATION_appVolume );
}

void OverlayController::setDesktopModeToggle( bool value, bool notify )
{
    settings::setSetting( settings::BoolSetting::APPLICATION_desktopModeToggle,
                          value );
    if ( notify )
    {
        emit desktopModeToggleChanged( value );
    }
    settings::saveChangedSettings();
}
bool OverlayController::desktopModeToggle() const
{
    return settings::getSetting(
        settings::BoolSetting::APPLICATION_desktopModeToggle );
}

void OverlayController::setHideSocials( bool value, bool notify )
{
    settings::setSetting( settings::BoolSetting::APPLICATION_hideSocials,
                          value );
    if ( notify )
    {
        emit hideSocialsChanged( value );
    }
    settings::saveChangedSettings();
}
bool OverlayController::hideSocials() const
{
    return settings::getSetting(
        settings::BoolSetting::APPLICATION_hideSocials );
}

QString OverlayController::language() const
{
    return translations::currentLanguage();
}

void OverlayController::setLanguage( QString value, bool notify )
{
    if ( value == translations::currentLanguage() )
    {
        return;
    }
    translations::setLanguage( value );
    // Re-evaluates every qsTr() binding in the loaded QML.
    m_qmlEngine.retranslate();
    if ( notify )
    {
        emit languageChanged( translations::currentLanguage() );
    }
    settings::saveChangedSettings();
}

namespace
{
struct LanguageSettings
{
    settings::BoolSetting aiTranslated;
    settings::BoolSetting promptSeen;
};

//list of languages, whether they are ai translated or not (true is, false is not)
//and if you have seen the prompt for the language
const std::map<QString, LanguageSettings>& languageSettings()
{
    using settings::BoolSetting;
    static const std::map<QString, LanguageSettings> map{
        { "en",
          { BoolSetting::APPLICATION_aiTranslatedEn,
            BoolSetting::APPLICATION_aiTranslationPromptSeenEn } },
        { "de",
          { BoolSetting::APPLICATION_aiTranslatedDe,
            BoolSetting::APPLICATION_aiTranslationPromptSeenDe } },
        { "es",
          { BoolSetting::APPLICATION_aiTranslatedEs,
            BoolSetting::APPLICATION_aiTranslationPromptSeenEs } },
        { "pt",
          { BoolSetting::APPLICATION_aiTranslatedPt,
            BoolSetting::APPLICATION_aiTranslationPromptSeenPt } },
        { "ja",
          { BoolSetting::APPLICATION_aiTranslatedJa,
            BoolSetting::APPLICATION_aiTranslationPromptSeenJa } },
        { "zh_TW",
          { BoolSetting::APPLICATION_aiTranslatedZhTw,
            BoolSetting::APPLICATION_aiTranslationPromptSeenZhTw } },
        { "zh_CN",
          { BoolSetting::APPLICATION_aiTranslatedZhCn,
            BoolSetting::APPLICATION_aiTranslationPromptSeenZhCn } },
    };
    return map;
}
} // namespace

bool OverlayController::isAiTranslated( QString locale ) const
{
    const auto language = languageSettings().find( locale );
    if ( language == languageSettings().end() )
    {
        return false;
    }
    return settings::getSetting( language->second.aiTranslated );
}

bool OverlayController::aiTranslationPromptSeen( QString locale ) const
{
    const auto language = languageSettings().find( locale );
    if ( language == languageSettings().end() )
    {
        return true;
    }
    return settings::getSetting( language->second.promptSeen );
}

void OverlayController::setAiTranslationPromptSeen( QString locale )
{
    const auto language = languageSettings().find( locale );
    if ( language == languageSettings().end() )
    {
        return;
    }
    settings::setSetting( language->second.promptSeen, true );
    settings::saveChangedSettings();
}

void OverlayController::resetAiTranslationPrompts()
{
    for ( const auto& language : languageSettings() )
    {
        settings::setSetting( language.second.promptSeen, false );
    }
    settings::saveChangedSettings();
}

void OverlayController::playActivationSound()
{
    if ( !m_noSound )
    {
        m_soundPlayer->playActivation();
    }
}

void OverlayController::playFocusChangedSound()
{
    if ( !m_noSound )
    {
        m_soundPlayer->playFocusChanged();
    }
}

void OverlayController::playAlarm01Sound( bool loop )
{
    if ( !m_noSound )
    {
        m_soundPlayer->playAlarm01( loop );
    }
}

void OverlayController::setAlarm01SoundVolume( float vol )
{
    m_soundPlayer->setAlarm01Volume( static_cast<double>( vol ) );
}

void OverlayController::cancelAlarm01Sound()
{
    m_soundPlayer->cancelAlarm01();
}

void OverlayController::OnNetworkReply( QNetworkReply* reply )
{
    if ( reply->error() == QNetworkReply::NoError )
    {
        QByteArray replyByteData = reply->readAll();
        qInfo() << "Version Check: Recieved Data: " << replyByteData;
        QJsonParseError parseError;
        m_remoteVersionJsonDocument
            = QJsonDocument::fromJson( replyByteData, &parseError );
        if ( parseError.error == QJsonParseError::NoError )
        {
            m_remoteVersionJsonObject = m_remoteVersionJsonDocument.object();
            m_remoteVersionMajor
                = m_remoteVersionJsonObject.value( "major" ).toInt();
            m_remoteVersionMinor
                = m_remoteVersionJsonObject.value( "minor" ).toInt();
            m_remoteVersionPatch
                = m_remoteVersionJsonObject.value( "patch" ).toInt();
            m_updateMessage
                = m_remoteVersionJsonObject.value( "updateMessage" ).toString();
            m_optionalMessage
                = m_remoteVersionJsonObject.value( "optionalMessage" )
                      .toString();

            // this is a little convoluted to ensure if our local version is
            // somehow higher than remote, it doesn't detect an update from
            // just higher remote "minor" or "patch" values.
            if ( ( m_remoteVersionMajor > m_localVersionMajor )
                 || ( m_remoteVersionMajor == m_localVersionMajor
                      && m_remoteVersionMinor > m_localVersionMinor )
                 || ( m_remoteVersionMajor == m_localVersionMajor
                      && m_remoteVersionMinor == m_localVersionMinor
                      && m_remoteVersionPatch > m_localVersionPatch ) )
            {
                setNewVersionDetected( true );
                if ( m_updateMessage.length() > 0 )
                {
                    setVersionCheckText( m_updateMessage );
                }
                else
                {
                    setVersionCheckText(
                        tr( "Newer version (%1.%2.%3) available." )
                            .arg( m_remoteVersionMajor )
                            .arg( m_remoteVersionMinor )
                            .arg( m_remoteVersionPatch ) );
                }
                qInfo() << "Version Check: Newer version ("
                        << m_remoteVersionMajor << "." << m_remoteVersionMinor
                        << "." << m_remoteVersionPatch << ") available.";
            }
            else
            {
                if ( m_optionalMessage.length() > 0 )
                {
                    setVersionCheckText( m_optionalMessage );
                }
                setNewVersionDetected( false );
                qInfo() << "Version Check: Installed version is latest "
                           "release.";
            }
        }
        else
        {
            qCritical()
                << "Version Check: Error parsing json. QJsonParseError = "
                << parseError.error;
        }
    }
    else
    {
        qCritical() << "Version Check: Error connecting to network. "
                       "QNetworkReply::NetworkError = "
                    << reply->error();
    }
    reply->deleteLater();
}

} // namespace advsettings
