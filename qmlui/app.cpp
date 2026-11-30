/*
  Q Light Controller Plus
  app.cpp

  Copyright (c) Massimo Callegari

  Licensed under the Apache License, Version 2.0 (the "License");
  you may not use this file except in compliance with the License.
  You may obtain a copy of the License at

      http://www.apache.org/licenses/LICENSE-2.0.txt

  Unless required by applicable law or agreed to in writing, software
  distributed under the License is distributed on an "AS IS" BASIS,
  WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
  See the License for the specific language governing permissions and
  limitations under the License.
*/

#include <QQuickItemGrabResult>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>
#include <QCoreApplication>
#include <QtCore/qbuffer.h>
#include <QFontDatabase>
#include <QOpenGLContext>
#include <QPrintDialog>
#include <QApplication>
#include <QLibraryInfo>
#include <QTranslator>
#include <QQmlContext>
#include <QQuickItem>
#include <QSettings>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPrinter>
#include <QPainter>
#include <QScreen>
#include <QtMath>
#include <QFileInfo>
#include <QFileOpenEvent>
#include <QSaveFile>
#include <QScopeGuard>
#include <QDir>
#include <algorithm>
#include <unistd.h>

#include "app.h"
#include "vcbutton.h"
#include "uimanager.h"
#include "simpledesk.h"
#include "showmanager.h"
#include "showcommandrecorder.h"
#include "showeventmodel.h"
#include "fixtureeditor.h"
#include "modelselector.h"
#include "folderbrowser.h"
#include "videoprovider.h"
#include "importmanager.h"
#include "contextmanager.h"
#include "virtualconsole.h"
#include "fixturebrowser.h"
#include "fixturemanager.h"
#include "fixtureremapmanager.h"
#include "palettemanager.h"
#include "functionmanager.h"
#include "fixturegroupeditor.h"
#include "inputoutputmanager.h"

#include "tardis.h"
#include "networkmanager.h"
#include "flowconsole.h"
#include "vdjbridge.h"
#include "showfactory.h"
#include "djmanager.h"
#include "edmanalysismanager.h"
#include "edmanalysisqueue.h"
#include "edmstructure.h"
#include "edmstructuremapping.h"
#include "songdirector.h"
#include "audio.h"
#include "show.h"
#include "djsetrecorder.h"
#include "stagewizard.h"
#include "consolepagecreator.h"

#include "qlcfixturedefcache.h"
#include "audioplugincache.h"
#include "ioplugincache.h"
#include "qlcioplugin.h"
#include "serviceloader.h"
#include "rgbscriptscache.h"
#include "huescriptscache.h"
#include "qlcconfig.h"
#include "qlcfile.h"

#define SETTINGS_GEOMETRY      QStringLiteral("workspace/windowrect")
#define SETTINGS_WORKINGPATH   QStringLiteral("workspace/workingpath")
#define SETTINGS_RECENTFILE    QStringLiteral("workspace/recent")
#define KXMLQLCWorkspaceWindow QStringLiteral("CurrentWindow")

#define MAX_RECENT_FILES    10

/** Screen diagonal (in inches) at or below which the UI is considered
 *  to be running on a small screen and needs to compact itself.
 *  "7 inch" panels usually report between 7.0 and 7.9 inches */
#define SMALL_SCREEN_INCHES 8.0

/** Physical area (in millimeters, landscape) the UI needs to fit at scaling
 *  factor 1.0. Smaller screens get an automatic scaling factor below 1.0 */
#define UI_REFERENCE_WIDTH_MM   225.0
#define UI_REFERENCE_HEIGHT_MM  125.0

/** Lower bound of the automatic scaling factor, to keep text readable */
#define UI_MIN_AUTO_SCALING     0.5

/** Resolution multiplier applied when grabbing an item for printing.
 *  3x brings a screen resolution item close to a 300DPI page */
#define PRINT_OVERSAMPLING  3.0

App::App()
    : QQuickView()
    , m_forceQuit(false)
    , m_accessMask(defaultMask())
    , m_is3dSupported(true)
    , m_translator(nullptr)
    , m_translator_base(nullptr)
    , m_fixtureBrowser(nullptr)
    , m_fixtureManager(nullptr)
    , m_contextManager(nullptr)
    , m_ioManager(nullptr)
    , m_showManager(nullptr)
    , m_simpleDesk(nullptr)
    , m_videoProvider(nullptr)
    , m_networkManager(nullptr)
    , m_uiManager(nullptr)
    , m_stageWizard(nullptr)
    , m_consolePageCreator(nullptr)
    , m_flowConsole(nullptr)
    , m_vdjBridge(nullptr)
    , m_doc(nullptr)
    , m_docLoaded(false)
    , m_printItem(nullptr)
    , m_fileName(QString())
    , m_importManager(nullptr)
    , m_fixtureRemapManager(nullptr)
    , m_fixtureEditor(nullptr)
{
    QSettings settings;

    setResizeMode(QQuickView::SizeRootObjectToView);

    updateRecentFilesList();

    QVariant dir = settings.value(SETTINGS_WORKINGPATH);
    if (dir.isValid())
        m_workingPath = dir.toString();

    connect(this, &App::screenChanged, this, &App::slotScreenChanged);
    connect(this, SIGNAL(closing(QQuickCloseEvent*)), this, SLOT(slotClosing()));
    connect(this, &App::sceneGraphInitialized, this, &App::slotSceneGraphInitialized);
    connect(this, &QQuickWindow::activeFocusItemChanged, this, [this]() {
        for (auto &owner : m_keyOwners)
            if (owner.local && owner.item != showKeyOwner())
                owner.cancelled = true;
    });
    qApp->installEventFilter(this);
}

App::~App()
{
    disconnect(this, &QQuickWindow::activeFocusItemChanged, this, nullptr);
    QSettings settings;

    stopAllFunctions();

    // exit fullscreen before saving the geometry, otherwise the full screen
    // rect would be stored and the window would be hard to resize at next startup
    if (windowState() & Qt::WindowFullScreen)
        showNormal();

#if defined(Q_OS_ANDROID)
    settings.setValue(SETTINGS_GEOMETRY, QVariant());
#else
    if (m_doc->isKiosk() == false && QLCFile::hasWindowManager())
        settings.setValue(SETTINGS_GEOMETRY, geometry());
    else
        settings.setValue(SETTINGS_GEOMETRY, QVariant());
#endif

    /* remove autosave file if present */
    QFile asFile(autoSaveFileName());
    if (asFile.exists())
        asFile.remove();
}

QString App::appName() const
{
    return QString(APPNAME);
}

QString App::appVersion() const
{
    return QString(APPVERSION);
}

void App::startup()
{
    qmlRegisterUncreatableType<App>("org.qlcplus.classes", 1, 0, "App", "Can't create an App!");
    qmlRegisterUncreatableType<Fixture>("org.qlcplus.classes", 1, 0, "Fixture", "Can't create a Fixture!");
    qmlRegisterUncreatableType<Function>("org.qlcplus.classes", 1, 0, "QLCFunction", "Can't create a Function!");
    qmlRegisterType<ModelSelector>("org.qlcplus.classes", 1, 0, "ModelSelector");
    qmlRegisterType<FolderBrowser>("org.qlcplus.classes", 1, 0, "FolderBrowser");

    setTitle(APPNAME);
    setIcon(QIcon(":/qlcplus.svg"));

    if (QFontDatabase::addApplicationFont(":/RobotoCondensed-Regular.ttf") < 0)
        qWarning() << "Roboto condensed cannot be loaded!";

    if (QFontDatabase::addApplicationFont(":/RobotoMono-Regular.ttf") < 0)
        qWarning() << "Roboto mono cannot be loaded!";

    if (QFontDatabase::addApplicationFont(":/FontAwesome7-Free-Solid-900.otf") < 0)
        qWarning() << "FontAwesome cannot be loaded!";

    rootContext()->setContextProperty("qlcplus", this);

    initDoc();

    m_uiManager = new UiManager(this, m_doc);
    rootContext()->setContextProperty("uiManager", m_uiManager);
    m_ioManager = new InputOutputManager(this, m_doc);
    m_fixtureBrowser = new FixtureBrowser(this, m_doc);
    m_fixtureManager = new FixtureManager(this, m_doc);
    m_fixtureGroupEditor = new FixtureGroupEditor(this, m_doc, m_fixtureManager);
    m_fixtureRemapManager = new FixtureRemapManager(this, m_doc);
    m_functionManager = new FunctionManager(this, m_doc);
    m_simpleDesk = new SimpleDesk(this, m_doc, m_functionManager);
    m_contextManager = new ContextManager(this, m_doc, m_fixtureManager, m_functionManager);
    m_paletteManager = new PaletteManager(this, m_doc, m_contextManager);

    m_virtualConsole = new VirtualConsole(this, m_doc, m_contextManager);
    m_showManager = new ShowManager(this, m_doc);
    connect(m_showManager, &ShowManager::itemClicked, m_contextManager, &ContextManager::setLastClickedType);
    connect(m_showManager, &ShowManager::selectedItemsCountChanged, this,
            [this, selected = m_showManager->selectedItemRefs()]() mutable {
        const QVariantList current = m_showManager->selectedItemRefs();
        // This signal also reports same-count replacements. Compare identities,
        // not wrapper geometry or delegates recreated by a normal redraw.
        if (current.size() == selected.size()
            && std::all_of(current.cbegin(), current.cend(),
                           [&selected](const QVariant &item) { return selected.contains(item); }))
            return;
        selected = current;
        for (auto it = m_keyOwners.begin(); it != m_keyOwners.end(); ++it)
            if (it->local && (it.key() == Qt::Key_Left || it.key() == Qt::Key_Right))
                it->cancelled = true;
    });

    // Command recording. The recorder only ever reads transport events; the
    // Virtual Console reaches it through its instance, like Tardis.
    m_showCommandRecorder = new ShowCommandRecorder(m_doc, this);
    m_showCommandRecorder->setVirtualConsole(m_virtualConsole);
    rootContext()->setContextProperty("showCommandRecorder", m_showCommandRecorder);
    m_showEvents = new ShowEventModel(m_doc, m_showCommandRecorder, this);
    rootContext()->setContextProperty("showEvents", m_showEvents);
    // the Show Manager's selection, also the Show its addItems() creates and
    // shows without setCurrentShowID()
    connect(m_showManager, &ShowManager::currentShowIDChanged,
            m_showCommandRecorder, [this](int showID)
    {
        m_showCommandRecorder->setResolvedShow(quint32(showID));
    });

    m_networkManager = new NetworkManager(this, m_doc, m_virtualConsole, m_simpleDesk);
    rootContext()->setContextProperty("networkManager", m_networkManager);

    connect(m_networkManager, &NetworkManager::clientAccessRequest, 
            this, &App::slotClientAccessRequest);
    connect(m_networkManager, &NetworkManager::clientAccessRequestCancelled,
            this, &App::slotClientAccessRequestCancelled);
    connect(m_networkManager, &NetworkManager::clientAutoAuthorized,
            this, &App::slotClientProjectRequest);
    connect(m_networkManager, &NetworkManager::accessMaskChanged, this, &App::setAccessMask);
    connect(m_networkManager, &NetworkManager::requestProjectLoad, this, &App::slotLoadDocFromMemory);
    connect(m_networkManager, &NetworkManager::requestProjectClear, this, &App::slotClearDocFromNetwork);
    connect(m_networkManager, &NetworkManager::clientProjectRequest, this, &App::slotClientProjectRequest);
    connect(m_networkManager, &NetworkManager::storeAutostartProject,
            this, &App::slotSaveAutostart);

    m_tardis = new Tardis(this, m_doc, m_networkManager, m_fixtureManager, m_functionManager,
                          m_contextManager, m_simpleDesk, m_showManager, m_virtualConsole);
    rootContext()->setContextProperty("tardis", m_tardis);

    m_flowConsole = new FlowConsole(this, m_doc);

    // VDJ telemetry bridge. Plugins have been loaded by initDoc() at this
    // point — look up "VDJ Bridge" and "OS2L", attach both, and open the
    // VDJ input so the TCP server + Bonjour come up at startup without
    // requiring the user to patch a universe.
    m_vdjBridge = new VdjBridge(this);
    m_vdjBridge->setDoc(m_doc);
    rootContext()->setContextProperty("vdjBridge", m_vdjBridge);

    {
        QLCIOPlugin *vdj = m_doc->ioPluginCache()->plugin("VDJ Bridge");
        if (vdj != nullptr)
        {
            QSettings settings;
            if (settings.contains("vdj/telemetryPort"))
                vdj->setParameter(0, 0, QLCIOPlugin::Input,
                                  QStringLiteral("hostPort"), settings.value("vdj/telemetryPort"));
            m_vdjBridge->attachVdjPlugin(vdj);
            if (settings.value("vdj/autoOpenInput", false).toBool())
                vdj->openInput(0, 0);
        }
    }

    // Perform's executor orders these itself: the recorder leaves a Show
    // before it stops and binds the next one before the Show Manager shows it
    connect(m_vdjBridge, &VdjBridge::performShowResolved, m_showCommandRecorder,
            [this](quint32 showId) { m_showCommandRecorder->setResolvedShow(showId, ShowRecordSource::Perform); });
    connect(m_vdjBridge, &VdjBridge::performReleased,
            m_showCommandRecorder, &ShowCommandRecorder::releasePerform);
    connect(m_vdjBridge, &VdjBridge::performShowSelected,
            m_showManager, &ShowManager::setPerformShowID);

    // Perform records the DJ set
    m_djSetRecorder = new DjSetRecorder(m_doc, m_vdjBridge->djFsm(), m_vdjBridge->showFactory(), this);
    connect(m_vdjBridge, &VdjBridge::performModeChanged, m_djSetRecorder,
            [this]() { m_djSetRecorder->setRecording(m_vdjBridge->performMode()); });
    // the shown set under way puts its record head on the cursor, unless it plays;
    // the last head, as Perform ends, is where the editable set takes input
    connect(m_djSetRecorder, &DjSetRecorder::recordHeadChanged, m_showManager,
            [this](quint32 setId, quint32 ms) {
                const Function *shown = m_doc->function(quint32(m_showManager->currentShowID()));
                if (shown == nullptr || shown->id() != setId || shown->isRunning())
                    return;
                QMetaObject::invokeMethod(m_showManager, "slotTimeChanged", Q_ARG(quint32, ms));
                if (m_djSetRecorder->isRecording() == false)
                    m_showCommandRecorder->setHostCursor(setId, ms);
            });

    // DJ Manager — standalone view for VDJ status + auto-created Shows.
    m_djManager = new DjManager(this, m_doc, m_vdjBridge,
                                m_vdjBridge ? m_vdjBridge->showFactory() : nullptr, this);

    // "Load show" from the DJ Manager switches the Show Manager to that show.
    if (m_djManager != nullptr && m_showManager != nullptr)
    {
        connect(m_djManager, &DjManager::showLoadRequested,
                m_showManager, &ShowManager::setCurrentShowID);
    }

    // Perform FSM drives the Show Manager read-only state: while Perform is
    // engaged (Armed/Live/Suspended), the Show Manager blocks all mutations.
    // Single writer — nothing else may call setReadOnly.
    if (m_vdjBridge != nullptr && m_showManager != nullptr)
    {
        PerformFsm *performFsm = m_vdjBridge->performFsm();
        connect(performFsm, &PerformFsm::stateChanged, m_showManager,
                [this, performFsm]() { m_showManager->setReadOnly(performFsm->readOnly()); });
        m_showManager->setReadOnly(performFsm->readOnly());
    }
    m_stageWizard = new StageWizard(m_doc, m_fixtureManager, m_functionManager,
                                    m_virtualConsole, m_contextManager, this);
    rootContext()->setContextProperty("stageWizard", m_stageWizard);
    m_consolePageCreator = new ConsolePageCreator(m_doc, m_virtualConsole, this, this);
    rootContext()->setContextProperty("consolePageCreator", m_consolePageCreator);

    m_contextManager->registerContext(m_virtualConsole);
    m_contextManager->registerContext(m_flowConsole);
    m_contextManager->registerContext(m_simpleDesk);
    m_contextManager->registerContext(m_showManager);
    m_contextManager->registerContext(m_ioManager);
    if (m_djManager != nullptr)
        m_contextManager->registerContext(m_djManager);
    m_edmAnalysis = new EdmAnalysisManager(this, m_doc, this);
    m_contextManager->registerContext(m_edmAnalysis);
    m_edmQueue = new EdmAnalysisQueue(m_edmAnalysis->outputDir(), this);
    m_edmQueue->setTool([page = QPointer<EdmAnalysisManager>(m_edmAnalysis)]() { return page ? page->toolCommand() : QStringList(); },
                        EdmAnalysisManager::toolEnvironment());
    connect(m_edmQueue, &EdmAnalysisQueue::runningChanged, this, [this]() { m_edmAnalysis->setQueueRunning(m_edmQueue->running()); });
    connect(m_edmAnalysis, &EdmAnalysisManager::progressChanged, this, [this]() { m_edmQueue->setBlocked(m_edmAnalysis->running()); });
    m_edmStructure = new EdmStructure(m_vdjBridge->djFsm(), m_edmQueue, m_edmAnalysis->outputDir(), this);
    rootContext()->setContextProperty("edmStructure", m_edmStructure);
    connect(m_edmStructure, &EdmStructure::analysisFilesChanged, m_showManager, &ShowManager::refreshAnalysisSections);
    m_edmMapping = new EdmStructureMapping(m_doc, this);
    rootContext()->setContextProperty("edmMapping", m_edmMapping);
    m_songDirector = new SongDirector(m_doc, this);
    m_songDirector->setMapping(m_edmMapping);
    m_songDirector->setFunctionRemover([this](quint32 id) { m_functionManager->deleteFunction(id); });
    m_showManager->setSongDirector(m_songDirector);
    // song Shows get their blocks once analysed, and untouched blocks follow a new analysis
    m_songDirector->setAnalysisDir(m_edmAnalysis->outputDir());
    m_showManager->setAnalysisDir(m_edmAnalysis->outputDir());
    m_songDirector->setSongShowFilter([this, factory = m_vdjBridge->showFactory()](Show *show) {
        const Audio *audio = ShowFactory::songAudio(m_doc, show);
        return audio != nullptr && factory->showIdForFilepath(audio->getSourceFileName()) == show->id();
    });
    connect(m_edmStructure, &EdmStructure::analysisFilesChanged, m_songDirector, qOverload<>(&SongDirector::sync));
    connect(m_vdjBridge->showFactory(), &ShowFactory::showCreatedForSong, m_songDirector, qOverload<>(&SongDirector::sync));
    connect(m_vdjBridge->showFactory(), &ShowFactory::mappingChanged, m_songDirector, [this](const QString &filepath) {
        if (filepath.isEmpty() == false)   // the user chose a Show for a song
            m_songDirector->sync();
    });

    // register an uncreatable type just to use the enums in QML
    qmlRegisterUncreatableType<ContextManager>("org.qlcplus.classes", 1, 0, "ContextManager", "Can't create a ContextManager!");
    qmlRegisterUncreatableType<ShowManager>("org.qlcplus.classes", 1, 0, "ShowManager", "Can't create a ShowManager!");
    qmlRegisterUncreatableType<NetworkManager>("org.qlcplus.classes", 1, 0, "NetworkManager", "Can't create a NetworkManager!");
    qmlRegisterUncreatableType<SimpleDesk>("org.qlcplus.classes", 1, 0, "SimpleDesk", "Can't create a SimpleDesk!");
    qmlRegisterUncreatableType<VdjBridge>("org.qlcplus.classes", 1, 0, "VdjBridge", "Use the vdjBridge context property");
    qmlRegisterUncreatableType<PerformFsm>("org.qlcplus.classes", 1, 0, "PerformFsm", "Perform state enum access only");

    // Start up in non-modified state
    m_doc->resetModified();

    QSettings settings;
    QRect rect(0, 0, 800, 600);
    bool restoreWindowGeometry = false;
    QVariant var = settings.value(SETTINGS_GEOMETRY);
#if defined(Q_OS_ANDROID)
    QScreen *currScreen = screen();
    rect = currScreen->geometry();
    setGeometry(rect);
    show();
#else
    if (var.isValid())
    {
        //qDebug() << "Restoring window position" << var.toRect();
        rect = var.toRect();

        // Make sure the saved geometry is still valid against the current display
        // configuration. If the window was closed on a secondary monitor that is no
        // longer connected, the stored rect would place it off-screen, making it
        // impossible to move back. Consider it valid only if a meaningful portion of
        // the window (enough to grab the title bar) overlaps a connected screen.
        bool geometryValid = false;
        for (QScreen *displayScreen : QGuiApplication::screens())
        {
            QRect overlap = displayScreen->availableGeometry().intersected(rect);
            if (overlap.width() >= 100 && overlap.height() >= 30)
            {
                geometryValid = true;
                break;
            }
        }

        if (geometryValid == false)
        {
            qDebug() << "Saved geometry" << rect << "is off-screen. Restoring on the current display";
            QRect available = screen()->availableGeometry();
            rect.setSize(rect.size().boundedTo(available.size()));
            rect.moveCenter(available.center());
        }

        restoreWindowGeometry = true;
        setGeometry(rect);
        show();
    }
    else
    {
        QScreen *currScreen = screen();
        rect.moveTopLeft(currScreen->geometry().topLeft());
        setGeometry(rect);
        showMaximized();
    }
#endif

    slotScreenChanged(screen());
    bool autoScaled = m_uiManager->initialize();
    m_showManager->initialize();

    // and here we go!
    setSource(QUrl("qrc:/MainView.qml"));

    // inform the user when the UI has been scaled down to fit the screen
    if (autoScaled)
        QMetaObject::invokeMethod(rootObject(), "showScalingInfo");

    if (restoreWindowGeometry)
        setGeometry(rect);
}

void App::toggleFullscreen()
{
    static int wstate = windowState();

    if (windowState() & Qt::WindowFullScreen)
    {
        if (wstate & Qt::WindowMaximized)
            showMaximized();
        else
            showNormal();
        wstate = windowState();
    }
    else
    {
        wstate = windowState();
        showFullScreen();
    }
}

void App::setLanguage(QString locale)
{
    if (m_translator != nullptr)
    {
        QCoreApplication::removeTranslator(m_translator);
        delete m_translator;
    }
    if (m_translator_base != nullptr)
    {
        QCoreApplication::removeTranslator(m_translator_base);
        delete m_translator_base;
    }

    QString translationPath = QLCFile::systemDirectory(TRANSLATIONDIR).absolutePath();

    if (locale.isEmpty() == true)
        locale = QLocale::system().name();

    m_translator = new QTranslator(QCoreApplication::instance());
    if (m_translator->load("qlcplus_" + locale, translationPath) == true)
        QCoreApplication::installTranslator(m_translator);

    m_translator_base = new QTranslator(QCoreApplication::instance());
#if defined(Q_OS_MACOS) || defined(APPIMAGE)
    if (m_translator_base->load("qtbase_" + locale, translationPath))
#else
    if (m_translator_base->load("qt_" + locale, QLibraryInfo::path(QLibraryInfo::TranslationsPath)))
#endif
        QCoreApplication::installTranslator(m_translator_base);

    QSettings settings;
    settings.setValue(SETTINGS_LANGUAGE, locale);

    engine()->retranslate();
}

QString App::goboSystemPath() const
{
    return QLCFile::systemDirectory(GOBODIR).absolutePath();
}

qreal App::pixelDensity() const
{
    return m_pixelDensity;
}

qreal App::screenDiagonal() const
{
    return m_screenDiagonal;
}

bool App::smallScreen() const
{
    return m_screenDiagonal > 0 && m_screenDiagonal <= SMALL_SCREEN_INCHES;
}

int App::accessMask() const
{
    return m_accessMask;
}

bool App::is3DSupported() const
{
    return m_is3dSupported;
}

void App::set3dSupported(bool enable)
{
    m_is3dSupported = enable;
}

void App::aboutQt()
{
    qApp->aboutQt();
}

void App::exit(bool force)
{
    m_forceQuit = force;
    stopAllFunctions();
    QApplication::quit();
}

void App::setAccessMask(int mask)
{
    if (mask == m_accessMask)
        return;

    m_accessMask = mask;
    emit accessMaskChanged(mask);
}

int App::defaultMask() const
{
    return AC_FixtureEditing | AC_FunctionEditing | AC_InputOutput |
            AC_ShowManager | AC_SimpleDesk | AC_VCControl | AC_VCEditing;
}

bool App::projectActionsAllowed() const
{
    return m_accessMask == defaultMask();
}

void App::keyPressEvent(QKeyEvent *e)
{
    auto held = m_keyOwners.find(e->key());
    bool firstPress = false;
    if (held != m_keyOwners.end() && held->cancelled && !e->isAutoRepeat())
    {
        m_keyOwners.erase(held);
        held = m_keyOwners.end();
    }
    const bool local = ownsShowKey(e);
    const bool mayTransfer = ((e->modifiers() == Qt::NoModifier
                             || e->modifiers() == Qt::ShiftModifier
                             || e->modifiers() == Qt::AltModifier)
        && (e->key() == Qt::Key_Left || e->key() == Qt::Key_Right
            || e->key() == Qt::Key_Space || e->key() == Qt::Key_Return
            || e->key() == Qt::Key_Enter || e->key() == Qt::Key_F2
            || e->key() == Qt::Key_Delete || e->key() == Qt::Key_Backspace))
        || (e->modifiers() == Qt::ControlModifier
            && (e->key() == Qt::Key_A || e->key() == Qt::Key_C
                || e->key() == Qt::Key_V || e->key() == Qt::Key_X));
    if (held == m_keyOwners.end() && (local || mayTransfer))
    {
        held = m_keyOwners.insert(e->key(), {showKeyOwner(), e->modifiers(),
            m_showManager ? quint32(m_showManager->currentShowID()) : Function::invalidId(),
            local, false, {}});
        firstPress = true;
    }
    if (held != m_keyOwners.end() && held->local)
    {
        if (held->item != showKeyOwner() || !held->item || !held->item->isVisible()
            || (!firstPress && held->revision != held->item->property("showKeyRevision"))
            || (m_showManager && held->showId != quint32(m_showManager->currentShowID())))
            held->cancelled = true;
        if (!held->cancelled)
        {
            e->setModifiers(held->modifiers);
            QQuickView::keyPressEvent(e);
            if (firstPress && held->item)
                held->revision = held->item->property("showKeyRevision");
        }
        e->accept();
        return;
    }

    // If a text input item (e.g. an inline name being edited) currently has
    // focus, let it handle the key press first (e.g. Delete/Backspace to edit
    // text) instead of triggering global shortcuts like function/item deletion
    QQuickItem *focusItem = activeFocusItem();
    if (focusItem && (focusItem->flags() & QQuickItem::ItemAcceptsInputMethod))
    {
        QQuickView::keyPressEvent(e);
        return;
    }

    e->ignore();

    if (m_contextManager)
        m_contextManager->handleKeyPress(e);

    if (!e->isAccepted())
        QQuickView::keyPressEvent(e);
}

bool App::isTextInputShortcut(QKeyEvent *e) const
{
    if (!(e->modifiers() & Qt::ControlModifier))
    {
        // Also guard bare Delete key when text input has focus
        if (e->key() == Qt::Key_Delete || e->key() == Qt::Key_Backspace)
            return isTextInputFocused();
        return false;
    }

    switch (e->key())
    {
        case Qt::Key_A:  // Select All
        case Qt::Key_Z:  // Undo / Redo
        case Qt::Key_C:  // Copy
        case Qt::Key_V:  // Paste
        case Qt::Key_X:  // Cut
            return isTextInputFocused();
        default:
            return false;
    }
}

bool App::isTextInputFocused() const
{
    QQuickItem *focusItem = activeFocusItem();
    if (!focusItem)
        return false;

    // Check for QML text input types (covers QQuickTextInput, QQuickTextField,
    // QQuickTextEdit, QQuickTextArea, and any subclasses)
    if (!focusItem->inherits("QQuickTextInput") && !focusItem->inherits("QQuickTextEdit"))
        return false;

    // Don't suppress global shortcuts for read-only or disabled text controls
    // (e.g. ComboBox internal TextField when not editable)
    if (!focusItem->isEnabled())
        return false;

    QVariant readOnly = focusItem->property("readOnly");
    if (readOnly.isValid() && readOnly.toBool())
        return false;

    return true;
}

void App::keyReleaseEvent(QKeyEvent *e)
{
    auto held = m_keyOwners.find(e->key());
    if (held != m_keyOwners.end())
    {
        const KeyOwner owner = held.value();
        if (!e->isAutoRepeat())
            m_keyOwners.erase(held);
        if (owner.local)
        {
            if (owner.item)
            {
                QKeyEvent release(QEvent::KeyRelease, e->key(), owner.modifiers,
                                  e->text(), e->isAutoRepeat(), e->count());
                QCoreApplication::sendEvent(owner.item, &release);
            }
            e->accept();
            return;
        }
        if (owner.item != activeFocusItem() || owner.modifiers != e->modifiers())
        {
            QKeyEvent release(QEvent::KeyRelease, e->key(), owner.modifiers,
                              e->text(), e->isAutoRepeat(), e->count());
            if (m_contextManager)
                m_contextManager->handleKeyRelease(&release);
            e->accept();
            return;
        }
    }
    e->ignore();

    if (m_contextManager && !isTextInputShortcut(e))
        m_contextManager->handleKeyRelease(e);

    if (!e->isAccepted())
        QQuickView::keyReleaseEvent(e);
}

void App::mousePressEvent(QMouseEvent *e)
{
    if (m_contextManager)
        m_contextManager->setLastClickedType(App::NoDragItem);

    QQuickView::mousePressEvent(e);
}

bool App::event(QEvent *event)
{
    if (event->type() == QEvent::ShortcutOverride)
    {
        auto *key = static_cast<QKeyEvent *>(event);
        if (m_keyOwners.contains(key->key()) || ownsShowKey(key))
        {
            key->accept();
            return true;
        }
    }
    if (event->type() == QEvent::WindowDeactivate || event->type() == QEvent::FocusOut)
    {
        for (auto &owner : m_keyOwners)
            owner.cancelled = true;
    }
    if (event->type() == QEvent::Close)
    {
        if (closingNeedsConfirmation())
        {
            QMetaObject::invokeMethod(rootObject(), "saveBeforeExit");
            event->ignore();
            return false;
        }
    }
    return QQuickView::event(event);
}

bool App::ownsShowKey(QKeyEvent *event) const
{
    QQuickItem *focus = activeFocusItem();
    QQuickItem *scope = focus;
    while (scope && !scope->property("showKeyScope").toBool())
        scope = scope->parentItem();
    // Popup content is visually reparented to the window overlay. Its QObject
    // ancestry still identifies the Show-local dialog that owns the input.
    if (!scope)
        for (QObject *parent = focus; parent; parent = parent->parent())
            if (parent->property("showKeyScope").toBool())
            {
                scope = qobject_cast<QQuickItem *>(parent);
                break;
            }
    if (!scope || !scope->isVisible())
        return false;

    const int key = event->key();
    const auto modifiers = event->modifiers();
    const bool textInput = focus->flags() & QQuickItem::ItemAcceptsInputMethod;
    bool listNavigation = false;
    bool popup = false;
    for (QQuickItem *item = focus; item && item != scope; item = item->parentItem())
        listNavigation |= item->inherits("QQuickItemView") || item->inherits("QQuickComboBox")
            || item->inherits("QQuickSpinBox") || item->inherits("QQuickSlider");
    for (QObject *parent = focus; parent; parent = parent->parent())
        popup |= parent->inherits("QQuickPopup");
    if ((focus->flags() & QQuickItem::ItemAcceptsInputMethod)
        && (key == Qt::Key_Left || key == Qt::Key_Right || key == Qt::Key_Up
            || key == Qt::Key_Down || key == Qt::Key_Home || key == Qt::Key_End
            || key == Qt::Key_Delete || key == Qt::Key_Backspace))
        return true;
    // Save, Undo and application/context shortcuts keep their existing route.
    if (modifiers & (Qt::ControlModifier | Qt::MetaModifier))
        return (modifiers == Qt::ControlModifier
                && (key == Qt::Key_C || key == Qt::Key_V
                    || (key == Qt::Key_A && (textInput || listNavigation))
                    || (key == Qt::Key_X && textInput)));
    if (modifiers & ~(Qt::ShiftModifier | Qt::AltModifier))
        return false;
    if (modifiers & Qt::AltModifier)
        return key == Qt::Key_Left || key == Qt::Key_Right;
    if (key == Qt::Key_F2)
        return focus->property("showF2Editable").toBool();
    if (key == Qt::Key_Up || key == Qt::Key_Down || key == Qt::Key_Home || key == Qt::Key_End)
        return textInput || listNavigation;
    if (key == Qt::Key_Return || key == Qt::Key_Enter)
        return textInput || focus->inherits("QQuickAbstractButton")
            || focus->inherits("QQuickComboBox")
            || focus->property("showEnterAction").toBool();
    if (key == Qt::Key_Escape)
        return textInput || popup;
    if (textInput && (key < Qt::Key_Escape || key == Qt::Key_Tab || key == Qt::Key_Backtab))
        return true;
    return ((key == Qt::Key_Left || key == Qt::Key_Right)
            && (modifiers == Qt::NoModifier || showKeyOwner() != scope))
        || (key == Qt::Key_Space && (modifiers == Qt::NoModifier || focus != scope))
        || key == Qt::Key_Delete || key == Qt::Key_Backspace
        || key == Qt::Key_Tab || key == Qt::Key_Backtab;
}

QQuickItem *App::showKeyOwner() const
{
    for (QQuickItem *item = activeFocusItem(); item; item = item->parentItem())
        if (item->property("showKeyOwner").toBool())
            return item;
    return activeFocusItem();
}

bool App::eventFilter(QObject *obj, QEvent *event)
{
    if (event->type() == QEvent::Quit)
    {
        if (m_doc && rootObject() && closingNeedsConfirmation())
        {
            QMetaObject::invokeMethod(rootObject(), "saveBeforeExit");
            event->ignore();
            return true;
        }
    }
    else if (event->type() == QEvent::FileOpen)
    {
        // On macOS, opening a .qxw/.qxf file from Finder (double click,
        // "Open With", or a Dock drop) doesn't come in through argv: the OS
        // delivers it as a FileOpen event to the application instead, which
        // is why it needs to be caught here rather than in QCommandLineParser.
        QFileOpenEvent *foe = static_cast<QFileOpenEvent *>(event);
        if (foe->url().isLocalFile() && rootObject())
            QMetaObject::invokeMethod(rootObject(), "openFile",
                                      Q_ARG(QVariant, foe->url()));
        return true;
    }

    return QQuickView::eventFilter(obj, event);
}

bool App::closingNeedsConfirmation() const
{
    if (m_forceQuit)
        return false;

    return m_doc->isModified() || (m_showCommandRecorder != nullptr && m_showCommandRecorder->isRecording())
           || (m_djSetRecorder != nullptr && m_djSetRecorder->hasWaitingClips());
}

void App::slotSceneGraphInitialized()
{
    // TODO: Qt6
}

void App::slotScreenChanged(QScreen *screen)
{
    bool isLandscape = (screen->orientation() == Qt::LandscapeOrientation ||
                     screen->orientation() == Qt::InvertedLandscapeOrientation) ? true : false;
    qreal sSize = isLandscape ? screen->size().height() : screen->size().width();
    m_pixelDensity = qMax(screen->physicalDotsPerInch() *  0.039370, sSize / 220.0);

    /* Determine the physical diagonal size of the screen, in inches.
     * QScreen::physicalSize is the most accurate source, but some platforms
     * (and virtual/remote displays) report a bogus or null size, so fall back
     * to the pixel geometry divided by the reported DPI */
    qreal diagonal = 0;
    QSizeF physSize = screen->physicalSize();
    if (physSize.width() > 1 && physSize.height() > 1)
    {
        // physicalSize is in millimeters
        diagonal = qSqrt((physSize.width() * physSize.width()) +
                         (physSize.height() * physSize.height())) / 25.4;
    }
    else if (screen->physicalDotsPerInch() > 0)
    {
        QSize pxSize = screen->size();
        diagonal = qSqrt((qreal(pxSize.width()) * pxSize.width()) +
                         (qreal(pxSize.height()) * pxSize.height())) / screen->physicalDotsPerInch();
    }

    // note: no qFuzzyCompare here, since m_screenDiagonal starts at 0
    if (qAbs(diagonal - m_screenDiagonal) > 0.01)
    {
        m_screenDiagonal = diagonal;
        emit screenDiagonalChanged();
    }

    /* UI sizes are expressed in millimeters (screenPixelDensity units), so whether
     * the UI fits only depends on the physical size of the screen. Evaluate the
     * factor that shrinks the reference area into the screen, never enlarging it.
     * The UI is laid out in landscape, so compare the long and short sides */
    QSize pxSize = screen->size();
    qreal longMm = qMax(pxSize.width(), pxSize.height()) / m_pixelDensity;
    qreal shortMm = qMin(pxSize.width(), pxSize.height()) / m_pixelDensity;
    qreal autoScaling = qMin(longMm / UI_REFERENCE_WIDTH_MM, shortMm / UI_REFERENCE_HEIGHT_MM);
    autoScaling = qRound(qBound(UI_MIN_AUTO_SCALING, autoScaling, 1.0) * 100.0) / 100.0;

    if (m_uiManager)
        m_uiManager->setDefaultScalingFactor(autoScaling);

    qDebug() << "Screen changed to" << screen->name() << ", pixel density:" << m_pixelDensity
             << ", geometry:" << screen->size() << ", physical size:" << screen->physicalSize() << isLandscape
             << ", diagonal (inches):" << m_screenDiagonal << ", small screen:" << smallScreen()
             << ", auto scaling:" << autoScaling;
    rootContext()->setContextProperty("screenPixelDensity", m_pixelDensity);
}

void App::slotClosing()
{
    stopAllFunctions();

    if (m_contextManager)
    {
        delete m_contextManager;
        m_contextManager = nullptr;
    }

    QCoreApplication::quit();
    //QTimer::singleShot(2000, []() { QCoreApplication::exit(0); });
}

void App::slotClientAccessRequest(QString sessionId, QString name,
                                  QString peerAddress, quint16 peerPort)
{
    QMetaObject::invokeMethod(rootObject(), "openAccessRequest",
                              Q_ARG(QVariant, sessionId), Q_ARG(QVariant, name),
                              Q_ARG(QVariant, peerAddress), Q_ARG(QVariant, peerPort));
}

void App::slotClientAccessRequestCancelled(QString sessionId)
{
    QMetaObject::invokeMethod(rootObject(), "closeAccessRequest",
                              Q_ARG(QVariant, sessionId));
}

void App::slotClientProjectRequest(QString sessionId)
{
    /* The workspace is served from a file. If the current project has never
     * been saved, or has pending changes, dump it to a temporary file first,
     * otherwise the client would get a stale (or missing) project */
    QString fileName = m_fileName;

    if (fileName.isEmpty() || m_doc->isModified())
    {
        fileName = QString("%1/%2").arg(QDir::tempPath()).arg("qlcplus_netproject.qxw");
        if (saveXML(fileName, ClientCopy) != QFile::NoError)
        {
            qWarning() << Q_FUNC_INFO << "Unable to serve the project to" << sessionId;
            return;
        }
    }

    qDebug() << Q_FUNC_INFO << "Serving" << fileName << "to session" << sessionId;

    if (m_networkManager->sendWorkspaceToClient(sessionId, fileName) == false)
        qWarning() << Q_FUNC_INFO << "Failed to send the workspace to session" << sessionId;
}

void App::slotAccessMaskChanged(int mask)
{
    setAccessMask(mask);
}

/*********************************************************************
 * Doc
 *********************************************************************/
Doc *App::doc()
{
    return m_doc;
}

VirtualConsole *App::virtualConsole() const
{
    return m_virtualConsole;
}

FunctionManager *App::functionManager() const
{
    return m_functionManager;
}

SimpleDesk *App::simpleDesk() const
{
    return m_simpleDesk;
}

NetworkManager *App::networkManager() const
{
    return m_networkManager;
}

FlowConsole *App::flowConsole() const
{
    return m_flowConsole;
}

bool App::docLoaded()
{
    return m_docLoaded;
}

void App::setDocLoaded(bool loaded)
{
    if (m_docLoaded == loaded)
        return;

    m_docLoaded = loaded;
    emit docLoadedChanged();
}

bool App::docModified() const
{
    return m_doc->isModified();
}

void App::slotDocAutosave()
{
    if (saveXML(autoSaveFileName(), Autosave) != QFile::NoError)
        qWarning() << Q_FUNC_INFO << "Autosave failed:" << m_saveError;
}

void App::initDoc()
{
    Q_ASSERT(m_doc == nullptr);
    m_doc = new Doc(this);

    connect(m_doc, SIGNAL(modified(bool)), this, SIGNAL(docModifiedChanged()));
    connect(m_doc, SIGNAL(needAutosave()), this, SLOT(slotDocAutosave()));
    connect(m_doc->masterTimer(), SIGNAL(functionListChanged()),
            this, SIGNAL(runningFunctionsCountChanged()));

    /* Load user fixtures first so that they override system fixtures */
    m_doc->fixtureDefCache()->load(QLCFixtureDefCache::userDefinitionDirectory());
    m_doc->fixtureDefCache()->loadMap(QLCFixtureDefCache::systemDefinitionDirectory());

    /* Load channel modifiers templates */
    m_doc->modifiersCache()->load(QLCModifiersCache::systemTemplateDirectory(), true);
    m_doc->modifiersCache()->load(QLCModifiersCache::userTemplateDirectory());

    /* Load RGB scripts */
    m_doc->rgbScriptsCache()->load(RGBScriptsCache::systemScriptsDirectory());
    m_doc->rgbScriptsCache()->load(RGBScriptsCache::userScriptsDirectory());

    /* Offer HSV scripts as HUE patterns. Load stock scripts without the HSV
       contract for legacy HUEMatrix playback, not for its picker. */
    m_doc->hueScriptsCache()->load(HUEScriptsCache::systemScriptsDirectory(), true);
    m_doc->hueScriptsCache()->load(HUEScriptsCache::userScriptsDirectory(), true);
    m_doc->hueScriptsCache()->load(RGBScriptsCache::systemScriptsDirectory(), false);
    m_doc->hueScriptsCache()->load(RGBScriptsCache::userScriptsDirectory(), false);

    /* Load plugins */
#if defined Q_OS_ANDROID
    QString pluginsPath = QCoreApplication::applicationDirPath();
    m_doc->ioPluginCache()->load(QDir(pluginsPath));
#else
    m_doc->ioPluginCache()->load(IOPluginCache::systemPluginDirectory());
#endif

    /* Load audio decoder plugins
     * This doesn't use a AudioPluginCache::systemPluginDirectory() cause
     * otherwise the qlcconfig.h creation should have been moved into the
     * audio folder, which doesn't make much sense */
    m_doc->audioPluginCache()->load(QLCFile::systemDirectory(AUDIOPLUGINDIR, KExtPlugin));

#if !defined(Q_OS_ANDROID) && !defined(Q_OS_IOS)
    /* Load service plugins. They are optional and use the I/O plugins,
     * so they must be loaded after them */
    m_doc->serviceLoader()->load(ServiceLoader::systemServiceDirectory());
#endif

    m_videoProvider = new VideoProvider(this, m_doc);

    Q_ASSERT(m_doc->inputOutputMap() != nullptr);

    /* Load input plugins & profiles */
    m_doc->inputOutputMap()->loadProfiles(InputOutputMap::userProfileDirectory());
    m_doc->inputOutputMap()->loadProfiles(InputOutputMap::systemProfileDirectory());
    m_doc->inputOutputMap()->loadDefaults();

    m_doc->inputOutputMap()->setBeatGeneratorType(InputOutputMap::Internal);
    m_doc->inputOutputMap()->startUniverses();
    m_doc->masterTimer()->start();
}

bool App::canChangeWorkspace() const
{
    const QString error = m_virtualConsole ? m_virtualConsole->workspaceChangeError() : QString();
    if (error.isEmpty())
        return true;
    qWarning() << Q_FUNC_INFO << error;
    emit m_virtualConsole->editRejected(error);
    return false;
}

void App::clearDocument()
{
    if (!canChangeWorkspace())
        return;
    /* The user decided about the recording already: nothing of it may reach
       the next workspace */
    if (m_showCommandRecorder != nullptr)
        m_showCommandRecorder->discardRecording();

    if (m_videoProvider)
    {
        delete m_videoProvider;
        m_videoProvider = nullptr;
    }

    m_contextManager->resetFixtureSelection();
    //m_simpleDesk->resetContents(); // TODO
    m_showManager->resetContents();
    m_virtualConsole->resetContents();
    m_flowConsole->resetContents();

    // Drop the preview items *before* the Doc is emptied: they hold references
    // to fixtures that clearContents() is about to delete
    m_contextManager->resetViewItems();

    m_doc->masterTimer()->stop();
    m_doc->clearContents();

    m_tardis->resetHistory();
    m_doc->inputOutputMap()->resetUniverses();
    setFileName(QString());
    m_doc->resetModified();
    m_doc->inputOutputMap()->startUniverses();
    m_doc->masterTimer()->start();

    emit documentCleared();
}

int App::runningFunctionsCount() const
{
    return m_doc->masterTimer()->runningFunctions();
}

void App::stopAllFunctions()
{
    // first, gracefully stop via Function Manager (if that's the case)
    m_functionManager->setPreviewEnabled(false);

    // close any fullscreen video windows before stopping functions
    if (m_videoProvider)
        m_videoProvider->shutdown();

    // then, brutally kill the rest (could be started from VC, etc)
    m_doc->masterTimer()->stopAllFunctions();
}

void App::enableKioskMode()
{
    // enable Virtual console only
    setAccessMask(AC_VCControl);
}

void App::createKioskCloseButton(const QRect &rect)
{
    Q_UNUSED(rect)
    // TODO
}

/*********************************************************************
 * Printer
 *********************************************************************/

void App::printItem(QQuickItem *item)
{
    if (item == nullptr)
        return;

    m_printItem = item;

    // Grab the item at a multiple of its on-screen size, otherwise the capture
    // carries only screen resolution pixels (~96DPI) and looks blurry once
    // blown up to a 300DPI page. The factor is clamped so the offscreen
    // surface never exceeds what the GPU can allocate (GL_MAX_TEXTURE_SIZE is
    // commonly 16384), which would silently return an empty grab.
    const qreal maxDimension = 16384.0;
    qreal factor = PRINT_OVERSAMPLING;

    if (item->width() > 0)
        factor = qMin(factor, maxDimension / item->width());
    if (item->height() > 0)
        factor = qMin(factor, maxDimension / item->height());
    factor = qMax(factor, 1.0);

    QSize targetSize(qRound(item->width() * factor), qRound(item->height() * factor));

    m_printerImage = item->grabToImage(targetSize);
    if (m_printerImage.isNull())
    {
        qWarning() << "Failed to grab item for printing";
        m_printItem = nullptr;
        return;
    }

    connect(m_printerImage.data(), &QQuickItemGrabResult::ready, this, &App::slotItemReadyForPrinting);
}

void App::slotItemReadyForPrinting()
{
    QPrinter printer;
    QPrintDialog *dlg = new QPrintDialog(&printer);
    if (dlg->exec() == QDialog::Accepted)
    {
        // the page rectangle must be expressed in device pixels, since it is
        // used together with image pixels below. paintRect() would return
        // points instead, which are a much coarser unit
        QRect pageRect = printer.pageLayout().paintRectPixels(printer.resolution());
        QImage img = m_printerImage->image();

        qDebug() << "Page size:" << pageRect << ", image size:" << img.size();

        if (img.isNull() == false && pageRect.isEmpty() == false)
        {
            QPainter painter(&printer);
            painter.setRenderHint(QPainter::Antialiasing, true);
            painter.setRenderHint(QPainter::SmoothPixmapTransform, true);

            // scale factor to map image pixels to page pixels. Shrink an image
            // wider than the page, but never enlarge a narrower one
            qreal scale = qMin(qreal(1.0), pageRect.width() / qreal(img.width()));

            // number of image rows that fit on a single page
            int sliceHeight = qMax(1, int(pageRect.height() / scale));

            // handle multi-page printing. Offsets are in image coordinates and
            // the painter does the scaling, so the full grabbed resolution is
            // handed to the print device rather than a pre-downscaled copy
            for (int yOffset = 0; yOffset < img.height(); yOffset += sliceHeight)
            {
                int height = qMin(sliceHeight, img.height() - yOffset);
                QRectF srcRect(0, yOffset, img.width(), height);
                QRectF dstRect(0, 0, img.width() * scale, height * scale);

                painter.drawImage(dstRect, img, srcRect);

                if (yOffset + sliceHeight < img.height())
                    printer.newPage();
            }

            painter.end();
        }
    }

    m_printerImage.clear();
    if (m_printItem != nullptr)
        m_printItem->setProperty("isPrinting", false);
    m_printItem = nullptr;
}

/*********************************************************************
 * Load & Save
 *********************************************************************/

void App::setFileName(const QString &fileName)
{
    m_fileName = fileName;
}

QString App::fileName() const
{
    return m_fileName;
}

QString App::autoSaveFileName() const
{
    QString fName = m_fileName;

    if (fName.isEmpty())
        fName = "NewProject.autosave.qxw";
    else
    {
        fName.remove(".qxw");
        fName.append(".autosave.qxw");
    }

    return fName;
}

void App::updateRecentFilesList(QString filename)
{
    QSettings settings;
    if (filename.isEmpty() == false)
    {
        m_recentFiles.removeAll(filename); // in case the string is already present, remove it...
        m_recentFiles.prepend(filename); // and add it to the top
        for (int i = 0; i < m_recentFiles.count(); i++)
        {
            settings.setValue(QString("%1%2").arg(SETTINGS_RECENTFILE).arg(i), m_recentFiles.at(i));
            emit recentFilesChanged();
        }
    }
    else
    {
        for (int i = 0; i < MAX_RECENT_FILES; i++)
        {
            QVariant recent = settings.value(QString("%1%2").arg(SETTINGS_RECENTFILE).arg(i));
            if (recent.isValid())
                m_recentFiles.append(recent.toString());
        }
    }
}

QStringList App::recentFiles() const
{
    return m_recentFiles;
}

void App::loadLastWorkspace()
{
    if (m_recentFiles.isEmpty())
        return;

    if (!QFile::exists(m_recentFiles.first()))
        return;

    loadWorkspace(m_recentFiles.first());
}

QString App::workingPath() const
{
    return m_workingPath;
}

void App::setWorkingPath(QString workingPath)
{
    QString strippedPath = workingPath.replace("file://", "");

    if (m_workingPath == strippedPath)
        return;

    m_workingPath = strippedPath;

    QSettings settings;
    settings.setValue(SETTINGS_WORKINGPATH, m_workingPath);

    emit workingPathChanged(strippedPath);
}

bool App::newWorkspace()
{
    if (!canChangeWorkspace())
        return false;
    /* Warn the connected clients before dropping everything */
    m_networkManager->notifyProjectChanging();

    clearDocument();
    m_fixtureManager->slotDocLoaded();
    m_functionManager->slotDocLoaded();
    m_contextManager->resetContexts();

    /* Let the connected clients pick up the empty workspace */
    m_networkManager->notifyProjectLoaded();

    return true;
}

bool App::loadWorkspace(const QString &fileName)
{
    if (!canChangeWorkspace())
        return false;
    /* Warn the connected clients before dropping everything */
    m_networkManager->notifyProjectChanging();

    m_contextManager->resetContexts();

    /* Clear existing document data */
    clearDocument();
    setDocLoaded(false);

    QString localFilename =  fileName;
    if (localFilename.startsWith("file:"))
        localFilename = QUrl(fileName).toLocalFile();

    if (loadXML(localFilename) == QFile::NoError)
    {
        setTitle(QString("%1 - %2").arg(APPNAME).arg(localFilename));
        setFileName(localFilename);
        updateRecentFilesList(localFilename);
        setDocLoaded(true);
        m_doc->resetModified();
        // an analysis made or changed while the workspace was closed
        m_songDirector->sync();
        m_videoProvider = new VideoProvider(this, m_doc);
        m_contextManager->resetContexts();

        // autostart Function if set
        if (m_doc->startupFunction() != Function::invalidId())
        {
            Function *func = m_doc->function(m_doc->startupFunction());
            if (func != nullptr)
            {
                qDebug() << Q_FUNC_INFO << "Starting startup function. (" << m_doc->startupFunction() << ")";
                func->start(m_doc->masterTimer(), FunctionParent::master());
            }
            else
            {
                qWarning() << Q_FUNC_INFO << "Startup function does not exist, erasing. (" << m_doc->startupFunction() << ")";
                m_doc->setStartupFunction(Function::invalidId());
            }
        }

        m_doc->inputOutputMap()->startUniverses();

        /* The workspace is complete: let the connected clients request it */
        m_networkManager->notifyProjectLoaded();

        return true;
    }
    return false;
}

void App::slotLoadDocFromMemory(QByteArray &xmlData)
{
    if (xmlData.isEmpty())
        return;
    if (!canChangeWorkspace())
        return;

    m_contextManager->resetContexts();

    /* Clear existing document data */
    clearDocument();
    setDocLoaded(false);

    QBuffer databuf;
    databuf.setData(xmlData);
    databuf.open(QIODevice::ReadOnly | QIODevice::Text);

    //qDebug() << "Buffer data:" << databuf.data();
    QXmlStreamReader doc(&databuf);

    if (doc.hasError())
    {
        qWarning() << Q_FUNC_INFO << "Unable to read from XML in memory";
        return;
    }

    while (!doc.atEnd())
    {
        if (doc.readNext() == QXmlStreamReader::DTD)
            break;
    }
    if (doc.hasError())
    {
        qDebug() << "XML has errors:" << doc.errorString();
        return;
    }

    if (doc.dtdName() == KXMLQLCWorkspace)
    {
        /* Do not force the Virtual Console: honour the context saved in the
         * received project. Clients restricted to VC control only are still
         * switched to it by loadXML itself */
        loadXML(doc, false, true);
        setDocLoaded(true);
        m_doc->resetModified();
        m_doc->inputOutputMap()->startUniverses();
        m_contextManager->resetContexts();
    }
    else
        qDebug() << "XML doesn't have a Workspace tag";
}

void App::slotClearDocFromNetwork()
{
    if (!canChangeWorkspace())
        return;
    qDebug() << Q_FUNC_INFO << "Clearing workspace on server request";

    /* Same teardown performed before loading a project: drop the view items
     * and the Virtual Console contents while the Doc is still populated,
     * so nothing keeps a reference to what is about to be deleted */
    m_contextManager->resetContexts();
    clearDocument();
    setDocLoaded(false);
}

void App::slotSaveAutostart(QString fileName)
{
    m_doc->setWorkspacePath(QFileInfo(fileName).absolutePath());
    QFile::FileError error = saveXML(fileName);
    if (error != QFile::NoError)
        qWarning() << Q_FUNC_INFO << "Unable to save autostart project" << fileName << error;
}

bool App::saveWorkspace(const QString &fileName)
{
    QString localFilename = fileName;
    QString asfName = autoSaveFileName();

    if (localFilename.startsWith("file:"))
        localFilename = QUrl(fileName).toLocalFile();

    /* Always use the workspace suffix, except for Android content URIs
       (the name is chosen in the system picker) */
    if (!localFilename.startsWith("content:") && localFilename.right(4) != KExtWorkspace)
        localFilename += KExtWorkspace;

    /* Set the workspace path before saving the new XML. In this way local files
       can be loaded even if the workspace file will be moved */
    const QString previousPath = m_doc->workspacePath();
    m_doc->setWorkspacePath(QFileInfo(localFilename).absolutePath());

    if (saveXML(localFilename) == QFile::NoError)
    {
        /* remove autosave file if present */
        QFile asFile(asfName);
        if (asFile.exists())
            asFile.remove();

        setTitle(QString("%1 - %2").arg(APPNAME).arg(localFilename));
        updateRecentFilesList(localFilename);
        return true;
    }

    m_doc->setWorkspacePath(previousPath);
    return false;
}

QFileDevice::FileError App::loadXML(const QString &fileName)
{
    if (!canChangeWorkspace())
        return QFile::ReadError;
    QFile::FileError retval = QFile::NoError;

    if (fileName.isEmpty() == true)
        return QFile::OpenError;

    QXmlStreamReader *doc = QLCFile::getXMLReader(fileName);
    if (doc == nullptr || doc->device() == nullptr || doc->hasError())
    {
        qWarning() << Q_FUNC_INFO << "Unable to read from" << fileName;
        return QFile::ReadError;
    }

    while (!doc->atEnd())
    {
        if (doc->readNext() == QXmlStreamReader::DTD)
            break;
    }
    if (doc->hasError())
    {
        QLCFile::releaseXMLReader(doc);
        return QFile::ResourceError;
    }

    /* Set the workspace path before loading the new XML. In this way local files
       can be loaded even if the workspace file has been moved */
    m_doc->setWorkspacePath(QFileInfo(fileName).absolutePath());

    if (doc->dtdName() == KXMLQLCWorkspace)
    {
        if (loadXML(*doc) == false)
        {
            retval = QFile::ReadError;
        }
        else
        {
            setFileName(fileName);
            m_doc->resetModified();
            retval = QFile::NoError;
        }
    }
    else
    {
        retval = QFile::ReadError;
        qWarning() << Q_FUNC_INFO << fileName << "is not a workspace file";
    }

    QLCFile::releaseXMLReader(doc);

    return retval;
}

bool App::loadXML(QXmlStreamReader &doc, bool goToConsole, bool fromMemory)
{
    if (!canChangeWorkspace())
        return false;
    if (doc.readNextStartElement() == false)
        return false;

    if (doc.name() != KXMLQLCWorkspace)
    {
        qWarning() << Q_FUNC_INFO << "Workspace node not found";
        return false;
    }

    QString contextName = doc.attributes().value(KXMLQLCWorkspaceWindow).toString();

    while (doc.readNextStartElement())
    {
        if (doc.name() == KXMLQLCEngine)
        {
            m_doc->loadXML(doc);
        }
        else if (doc.name() == KXMLQLCVirtualConsole)
        {
            if (!m_virtualConsole->loadXML(doc))
                return false;
        }
        else if (doc.name() == QStringLiteral("FlowConsole"))
        {
            m_flowConsole->loadXML(doc);
        }
        else if (doc.name() == QStringLiteral("SongShows") && m_vdjBridge)
        {
            m_vdjBridge->showFactory()->loadXML(doc);
        }
        else if (doc.name() == QStringLiteral("SongStructure"))
        {
            m_edmMapping->loadXML(doc, [this](quint32 widgetId) {
                auto *button = qobject_cast<VCButton *>(m_virtualConsole->widget(widgetId));
                return button ? button->functionID() : Function::invalidId();
            });
        }
        else if (doc.name() == QStringLiteral("SongDirector"))
        {
            m_songDirector->loadXML(doc);
        }
#if 0
        else if (doc.name() == KXMLQLCSimpleDesk)
        {
            SimpleDesk::instance()->loadXML(doc);
        }
#endif
        else if (doc.name() == KXMLQLCCreator)
        {
            /* Ignore creator information */
            doc.skipCurrentElement();
        }
        else
        {
            qWarning() << Q_FUNC_INFO << "Unknown Workspace tag:" << doc.name().toString();
            doc.skipCurrentElement();
        }
    }

    if (goToConsole == true || accessMask() == AC_VCControl)
        // Force the active window to be Virtual Console
        m_contextManager->switchToContext("VirtualConsole");
    else
        // Set the active window to what was saved in the workspace file
        m_contextManager->switchToContext(contextName);

    // Perform post-load operations
    m_virtualConsole->postLoad();

    if (m_doc->errorLog().isEmpty() == false &&
        fromMemory == false)
    {
        // TODO: emit a signal to inform the QML UI to display an error message
        /*
        QMessageBox msg(QMessageBox::Warning, tr("Warning"),
                        tr("Some errors occurred while loading the project:") + "\n\n" + m_doc->errorLog(),
                        QMessageBox::Ok);
        msg.exec();
        */
    }

    return true;
}

QFile::FileError App::saveXML(const QString& fileName, SaveOrigin origin)
{
    const bool autosave = origin == Autosave;

    // a saved DJ set holds every song played
    if (origin == WorkspaceSave && m_djSetRecorder != nullptr && m_djSetRecorder->hasWaitingClips())
    {
        setSaveError(tr("A song of the DJ set waits for the set to stop playing. Stop the set, then save."), autosave);
        return QFile::AbortError;
    }

    /* A save stores the recording's accepted input and ends its Shows at their
       content; recording and playback go on. The Doc is marked unmodified
       below, so nothing accepted may be left unpublished. */
    if (origin == WorkspaceSave && m_showCommandRecorder != nullptr && m_showCommandRecorder->checkpoint() == false)
    {
        setSaveError(m_showCommandRecorder->lastError(), autosave);
        return QFile::AbortError;
    }
    // the snapshot the checkpoint armed is for this save only, written or not
    const auto endCheckpoint = qScopeGuard([this, origin]() {
        if (origin == WorkspaceSave && m_showCommandRecorder != nullptr)
            m_showCommandRecorder->endCheckpoint();
    });

#if defined(Q_OS_ANDROID)
    QFile file(fileName);
    if (file.open(QIODevice::WriteOnly | QIODevice::Truncate) == false)
    {
        setSaveError(file.errorString(), autosave);
        return file.error();
    }
#else
    /* The existing file is replaced only once the new one is complete */
    QSaveFile file(fileName);
    if (file.open(QIODevice::WriteOnly) == false)
    {
        setSaveError(file.errorString(), autosave);
        return file.error();
    }
#endif

    QXmlStreamWriter doc(&file);
    doc.setAutoFormatting(true);
    doc.setAutoFormattingIndent(1);

    doc.writeStartDocument();
    doc.writeDTD(QString("<!DOCTYPE %1>").arg(KXMLQLCWorkspace));

    doc.writeStartElement(KXMLQLCWorkspace);
    doc.writeAttribute("xmlns", QString("%1%2").arg(KXMLQLCplusNamespace).arg(KXMLQLCWorkspace));

    /* Currently active context */
    doc.writeAttribute(KXMLQLCWorkspaceWindow, m_contextManager->currentContext());

    /* Creator information */
    doc.writeStartElement(KXMLQLCCreator);
    doc.writeTextElement(KXMLQLCCreatorName, APPNAME);
    doc.writeTextElement(KXMLQLCCreatorVersion, APPVERSION);
    doc.writeTextElement(KXMLQLCCreatorAuthor, QLCFile::currentUserName());
    doc.writeEndElement();

    /* Write engine components to the XML document */
    m_doc->saveXML(&doc);

    /* Write virtual console to the XML document */
    m_virtualConsole->saveXML(&doc);

    /* Write Flow Console to the XML document */
    m_flowConsole->saveXML(&doc);

    /* Write the songs' Show choices to the XML document */
    if (m_vdjBridge)
        m_vdjBridge->showFactory()->saveXML(&doc);

    /* Write the song structure looks to the XML document */
    m_edmMapping->saveXML(&doc);

    /* Write the song Shows' Song Director tracks to the XML document */
    m_songDirector->saveXML(&doc);

    /* Write Simple Desk to the XML document */
    //SimpleDesk::instance()->saveXML(&doc);

    doc.writeEndElement(); // close KXMLQLCWorkspace

    /* End the document and close all the open elements */
    doc.writeEndDocument();

    if (doc.hasError())
    {
        qWarning() << Q_FUNC_INFO << "Error writing XML to" << fileName;
        setSaveError(tr("%1 could not be written").arg(fileName), autosave);
#if defined(Q_OS_ANDROID)
        file.close();
#else
        file.cancelWriting();
#endif
        return QFile::WriteError;
    }

#if defined(Q_OS_ANDROID)
    file.close();
    if (file.error() != QFile::NoError)
    {
        setSaveError(file.errorString(), autosave);
        return file.error();
    }
#else
    if (file.commit() == false)
    {
        qWarning() << Q_FUNC_INFO << "Could not save" << fileName;
        setSaveError(file.errorString(), autosave);
        return file.error();
    }
#endif

    if (origin == WorkspaceSave)
    {
        /* Set the file name for the current Doc instance and
           set it also in an unmodified state. */
        setFileName(fileName);
        m_doc->resetModified();
    }

    setSaveError(QString(), autosave);
    return QFile::NoError;
}

QString App::saveError() const
{
    return m_saveError;
}

bool App::saveErrorAutosave() const
{
    return m_saveErrorAutosave;
}

void App::setSaveError(const QString &error, bool autosave)
{
    // every failed save someone asked for says so; the autosave says the same failure once
    if (m_saveError == error && m_saveErrorAutosave == autosave && (autosave || error.isEmpty()))
        return;
    m_saveError = error;
    m_saveErrorAutosave = autosave;
    emit saveErrorChanged();
}

/*********************************************************************
 * Import project
 *********************************************************************/

bool App::loadImportWorkspace(const QString &fileName)
{
    if (m_importManager != nullptr)
        delete m_importManager;

    m_importManager = new ImportManager(this, m_doc);
    return m_importManager->loadWorkspace(fileName);
}

void App::cancelImport()
{
    if (m_importManager != nullptr)
        delete m_importManager;

    m_importManager = nullptr;
}

void App::importFromWorkspace()
{
    if (m_importManager == nullptr)
        return;

    m_importManager->apply();
    m_paletteManager->updatePaletteList();

    delete m_importManager;
    m_importManager = nullptr;
}

/*********************************************************************
 * Fixture editor
 *********************************************************************/

void App::createFixture()
{
    if (m_fixtureEditor == nullptr)
    {
        m_fixtureEditor = new FixtureEditor(this, m_doc);
        QMetaObject::invokeMethod(rootObject(), "switchToContext",
                                  Q_ARG(QVariant, "FXEDITOR"),
                                  Q_ARG(QVariant, "qrc:/FixtureEditor.qml"));
    }

    m_fixtureEditor->createDefinition();
}

void App::loadFixture(QString fileName)
{
    if (m_fixtureEditor == nullptr)
    {
        m_fixtureEditor = new FixtureEditor(this, m_doc);
        QMetaObject::invokeMethod(rootObject(), "switchToContext",
                                  Q_ARG(QVariant, "FXEDITOR"),
                                  Q_ARG(QVariant, "qrc:/FixtureEditor.qml"));
    }
    m_fixtureEditor->loadDefinition(fileName);
}

void App::editFixture(QString manufacturer, QString model)
{
    bool switchToEditor = false;

    if (m_fixtureEditor == nullptr)
    {
        m_fixtureEditor = new FixtureEditor(this, m_doc);
        switchToEditor = true;
    }

    if (m_fixtureEditor->editDefinition(manufacturer, model) == false)
    {
        delete m_fixtureEditor;
        m_fixtureEditor = nullptr;
        return;
    }

    if (switchToEditor)
    {
        QMetaObject::invokeMethod(rootObject(), "switchToContext",
                                  Q_ARG(QVariant, "FXEDITOR"),
                                  Q_ARG(QVariant, "qrc:/FixtureEditor.qml"));
    }
}

void App::closeFixtureEditor()
{
    if (m_fixtureEditor)
    {
        delete m_fixtureEditor;
        m_fixtureEditor = nullptr;
    }

    // reload the QLC+ main view
    //setSource(QUrl("qrc:/MainView.qml"));
    QMetaObject::invokeMethod(rootObject(), "switchToContext",
                              Q_ARG(QVariant, "FIXANDFUNC"),
                              Q_ARG(QVariant, "qrc:/FixturesAndFunctions.qml"));
}
