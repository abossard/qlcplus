/*
  Q Light Controller Plus
  app.h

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

#ifndef APP_H
#define APP_H

#include <QQmlEngine>
#include <QQuickView>
#include <QQuickItem>
#include <QPointer>
#include <QObject>
#include <QPointer>
#include "doc.h"

class MainView2D;
class ShowManager;
class ShowCommandRecorder;
class ShowEventModel;
class SimpleDesk;
class UiManager;
class ActionManager;
class FixtureBrowser;
class FixtureManager;
class PaletteManager;
class ContextManager;
class VirtualConsole;
class FunctionManager;
class QXmlStreamReader;
class FixtureGroupEditor;
class FixtureRemapManager;
class InputOutputManager;
class ImportManager;
class NetworkManager;
class VideoProvider;
class FixtureEditor;
class FlowConsole;
class StageWizard;
class ConsolePageCreator;
class Tardis;
class VdjBridge;
class DjManager;
class EdmAnalysisManager;
class EdmAnalysisQueue;
class EdmStructure;
class EdmStructureMapping;
class SongDirector;
class DjSetRecorder;
class QLCIOPlugin;
class QMouseEvent;

#define SETTINGS_LANGUAGE "ui/language"

#define KXMLQLCWorkspace QStringLiteral("Workspace")

class App final : public QQuickView
{
    Q_OBJECT
    Q_DISABLE_COPY(App)
    Q_PROPERTY(bool docLoaded READ docLoaded NOTIFY docLoadedChanged)
    Q_PROPERTY(bool docModified READ docModified NOTIFY docModifiedChanged)
    Q_PROPERTY(QString saveError READ saveError NOTIFY saveErrorChanged)
    Q_PROPERTY(bool saveErrorAutosave READ saveErrorAutosave NOTIFY saveErrorChanged)
    Q_PROPERTY(QStringList recentFiles READ recentFiles NOTIFY recentFilesChanged)
    Q_PROPERTY(QString workingPath READ workingPath WRITE setWorkingPath NOTIFY workingPathChanged)
    Q_PROPERTY(int accessMask READ accessMask WRITE setAccessMask NOTIFY accessMaskChanged)
    Q_PROPERTY(bool projectActionsAllowed READ projectActionsAllowed NOTIFY accessMaskChanged)
    Q_PROPERTY(int runningFunctionsCount READ runningFunctionsCount NOTIFY runningFunctionsCountChanged)

    Q_PROPERTY(QString appName READ appName CONSTANT)
    Q_PROPERTY(QString appVersion READ appVersion CONSTANT)
    Q_PROPERTY(bool is3DSupported READ is3DSupported CONSTANT)
    Q_PROPERTY(qreal screenDiagonal READ screenDiagonal NOTIFY screenDiagonalChanged)
    Q_PROPERTY(bool smallScreen READ smallScreen NOTIFY screenDiagonalChanged)

public:
    App();
    ~App();

    QString appName() const;
    QString appVersion() const;

    enum MouseEvents
    {
        Pressed = 0,
        Released,
        Clicked,
        DoubleClicked,
        DragStarted,
        DragFinished,
        Checked
    };
    Q_ENUM(MouseEvents)

    enum FileDialogOpModes
    {
        OpenMode = 0,
        SaveMode,
        SaveAsMode,
        ImportMode
    };
    Q_ENUM(FileDialogOpModes)

    enum DragItemType
    {
        NoDragItem,
        GenericDragItem,
        FolderDragItem,
        FunctionDragItem,
        UniverseDragItem,
        FixtureGroupDragItem,
        FixtureDragItem,
        ChannelDragItem,
        PaletteDragItem,
        HeadDragItem,
        ShowDragItem,
        TrackDragItem,
        WidgetDragItem
    };
    Q_ENUM(DragItemType)

    enum ChannelType
    {
        DimmerType      = (1 << QLCChannel::Intensity),
        ColorMacroType  = (1 << QLCChannel::Colour), // Color wheels, color macros
        GoboType        = (1 << QLCChannel::Gobo),
        SpeedType       = (1 << QLCChannel::Speed),
        PanType         = (1 << QLCChannel::Pan),
        TiltType        = (1 << QLCChannel::Tilt),
        ShutterType     = (1 << QLCChannel::Shutter),
        PrismType       = (1 << QLCChannel::Prism),
        BeamType        = (1 << QLCChannel::Beam),
        EffectType      = (1 << QLCChannel::Effect),
        MaintenanceType = (1 << QLCChannel::Maintenance),
        ColorType       = (1 << (QLCChannel::Maintenance + 1)) // RGB/CMY/WAUV
    };
    Q_ENUM(ChannelType)

    enum ChannelColors
    {
        Red     = (1 << 0),
        Green   = (1 << 1),
        Blue    = (1 << 2),
        Cyan    = (1 << 3),
        Magenta = (1 << 4),
        Yellow  = (1 << 5),
        White   = (1 << 6),
        Amber   = (1 << 7),
        UV      = (1 << 8),
        Lime    = (1 << 9),
        Indigo  = (1 << 10),
    };
    Q_ENUM(ChannelColors)

    enum AccessControl
    {
        AC_FixtureEditing  = (1 << 0),
        AC_FunctionEditing = (1 << 1),
        AC_VCControl       = (1 << 2),
        AC_VCEditing       = (1 << 3),
        AC_SimpleDesk      = (1 << 4),
        AC_ShowManager     = (1 << 5),
        AC_InputOutput     = (1 << 6)
    };
    Q_ENUM(AccessControl)

    /** Method to turn the key and start the engine */
    void startup();

    /** Toggle between windowed and fullscreeen mode */
    Q_INVOKABLE void toggleFullscreen();

    Q_INVOKABLE void setLanguage(QString locale);

    Q_INVOKABLE QString goboSystemPath() const;

    void enableKioskMode();
    void createKioskCloseButton(const QRect& rect);

    /** Return the number of pixels in 1mm */
    qreal pixelDensity() const;

    /** Return the physical diagonal size of the current screen, in inches */
    qreal screenDiagonal() const;

    /** Return true if the current screen is a small one (8 inches or below),
     *  where the UI needs to compact itself to save space */
    bool smallScreen() const;

    /** Get/Set the UI access mask */
    int defaultMask() const;
    void setAccessMask(int mask);
    int accessMask() const;

    /** Return true if the whole project can be created, loaded or written to
     *  disk. These operations replace or dump the entire workspace, and the
     *  file dialogs they open give access to the filesystem, so they require
     *  an unrestricted access mask: neither the kiosk mode nor a network
     *  client holding limited rights is allowed to perform them */
    bool projectActionsAllowed() const;

    /** Get/Set the 3D support status */
    bool is3DSupported() const;
    void set3dSupported(bool enable);

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;

    Q_INVOKABLE void aboutQt();

    Q_INVOKABLE void exit(bool force = false);

protected:
    void keyPressEvent(QKeyEvent * e) override;
    void keyReleaseEvent(QKeyEvent * e) override;
    void mousePressEvent(QMouseEvent *e) override;
    bool event(QEvent *event) override;

private:
    bool ownsShowKey(QKeyEvent *event) const;
    QQuickItem *showKeyOwner() const;
    struct KeyOwner
    {
        QPointer<QQuickItem> item;
        Qt::KeyboardModifiers modifiers;
        quint32 showId;
        bool local;
        bool cancelled = false;
        QVariant revision;
    };
    QHash<int, KeyOwner> m_keyOwners;
    /** Returns true if the event is a text-editing shortcut and a text input has focus */
    bool isTextInputShortcut(QKeyEvent *e) const;
    /** Returns true if the current QML active-focus item is a text input or text edit */
    bool isTextInputFocused() const;
    /** Closing asks first: unsaved changes or an armed recording, unless forced */
    bool closingNeedsConfirmation() const;

protected slots:
    void slotSceneGraphInitialized();
    void slotScreenChanged(QScreen *screen);
    void slotClosing();
    void slotClientAccessRequest(QString sessionId, QString name,
                                 QString peerAddress, quint16 peerPort);
    void slotClientAccessRequestCancelled(QString sessionId);

public slots:
    /** Serve the current workspace to a client that requested it */
    void slotClientProjectRequest(QString sessionId);

protected slots:
    void slotAccessMaskChanged(int mask);
    void slotDocAutosave();

signals:
    void accessMaskChanged(int mask);
    void screenDiagonalChanged();

private:
    /** Flag to quit the application forcefully */
    bool m_forceQuit = false;

    /** The number of pixels in one millimeter */
    qreal m_pixelDensity;

    /** The physical diagonal size of the current screen, in inches */
    qreal m_screenDiagonal = 0;

    /** Bitmask to enable/disable UI functionalities */
    int m_accessMask;

    /** 3D support flag */
    bool m_is3dSupported;

    QTranslator *m_translator;
    QTranslator *m_translator_base;

    FixtureBrowser *m_fixtureBrowser;
    FixtureManager *m_fixtureManager;
    FixtureGroupEditor *m_fixtureGroupEditor;
    PaletteManager *m_paletteManager;
    ContextManager *m_contextManager;
    FunctionManager *m_functionManager;
    InputOutputManager *m_ioManager;
    VirtualConsole *m_virtualConsole;
    ShowManager *m_showManager;
    ShowCommandRecorder *m_showCommandRecorder = nullptr;
    ShowEventModel *m_showEvents = nullptr;
    SimpleDesk *m_simpleDesk;
    ActionManager *m_actionManager;
    VideoProvider *m_videoProvider;
    NetworkManager *m_networkManager;
    UiManager *m_uiManager;
    StageWizard *m_stageWizard;
    ConsolePageCreator *m_consolePageCreator;
    Tardis *m_tardis;
    FlowConsole *m_flowConsole;
    VdjBridge *m_vdjBridge;
    DjManager *m_djManager = nullptr;
    EdmAnalysisManager *m_edmAnalysis = nullptr;
    EdmAnalysisQueue *m_edmQueue = nullptr;
    EdmStructure *m_edmStructure = nullptr;
    EdmStructureMapping *m_edmMapping = nullptr;
    SongDirector *m_songDirector = nullptr;
    DjSetRecorder *m_djSetRecorder = nullptr;

    /*********************************************************************
     * Doc
     *********************************************************************/
public:
    /** Return a reference to the Doc instance */
    Doc *doc();

    /** Return the QML Virtual Console instance */
    VirtualConsole *virtualConsole() const;
    ShowManager *showManager() const { return m_showManager; }

    /** Return the QML Function Manager instance */
    FunctionManager *functionManager() const;

    /** Return the QML Simple Desk instance */
    SimpleDesk *simpleDesk() const;

    /** Return the network manager instance */
    NetworkManager *networkManager() const;

    /** Return the Flow Console instance */
    FlowConsole *flowConsole() const;

    /** Return if the current Doc instance has been loaded */
    bool docLoaded();

    /** Set the status of the doc loading state */
    void setDocLoaded(bool loaded);

    /** Return the Doc instance modified flag */
    bool docModified() const;

    /** Reset the currently loaded Doc instance */
    void clearDocument();

    /** Return the number of currently running Functions */
    int runningFunctionsCount() const;

    /** Stop all the currently running Functions */
    Q_INVOKABLE void stopAllFunctions();

private:
    void initDoc();
    bool canChangeWorkspace() const;

signals:
    void docLoadedChanged();
    void documentCleared();
    void docModifiedChanged();
    void saveErrorChanged();
    void runningFunctionsCountChanged();

private:
    void setSaveError(const QString &error, bool autosave);

    Doc *m_doc;
    bool m_docLoaded;
    QString m_saveError;
    bool m_saveErrorAutosave = false;

    /*********************************************************************
     * Printer
     *********************************************************************/
public:
    /** Send $item content to a printer */
    Q_INVOKABLE void printItem(QQuickItem *item);

protected slots:
    void slotItemReadyForPrinting();

private:
    /** The item being printed. The grab is asynchronous and the print
     *  dialog is modal, so the item might be destroyed in the meantime */
    QPointer<QQuickItem> m_printItem;
    QSharedPointer<QQuickItemGrabResult> m_printerImage;

    /*********************************************************************
     * Load & Save
     *********************************************************************/
public:
    /** Get/Set the name of the current workspace file */
    Q_INVOKABLE QString fileName() const;
    void setFileName(const QString& fileName);

    /**
     * Get the autosave version of the name
     * of the current workspace file
     */
    QString autoSaveFileName() const;

    /** Return the list of the recently opened files */
    QStringList recentFiles() const;

    /** Open the file from last session */
    void loadLastWorkspace();

    /** Get/Set the path currently used by QLC+ to access projects and resources */
    QString workingPath() const;
    void setWorkingPath(QString workingPath);

    /** Reset everything and start a new workspace */
    Q_INVOKABLE bool newWorkspace();

    /** Load the workspace with the given $fileName */
    Q_INVOKABLE bool loadWorkspace(const QString& fileName);

    /** Save the current workspace with the given $fileName */
    Q_INVOKABLE bool saveWorkspace(const QString& fileName);

    /** Why the last workspace save, autosave or save for a client failed;
     *  empty once one went through */
    QString saveError() const;

    /** The last save error is the timed autosave's: nobody waits on it, so
     *  it opens no dialog */
    bool saveErrorAutosave() const;

    /**
     * Load workspace contents from a XML file with the given name.
     *
     * @param fileName The name of the file to load from.
     * @return QFile::NoError if successful.
     */
    QFile::FileError loadXML(const QString& fileName);

    /**
     * Load workspace contents from the given XML document.
     *
     * @param doc The XML document to load from.
     */
    bool loadXML(QXmlStreamReader &doc, bool goToConsole = false, bool fromMemory = false);

    /** Who a save is for. A copy (autosave or client) keeps the file name,
     *  the modified state and the recording as they are */
    enum SaveOrigin
    {
        WorkspaceSave,  // menu, shortcut, MCP, autostart
        ClientCopy,     // the project served to a network client
        Autosave        // the timed autosave
    };

    /**
     * Save workspace contents to a file with the given name. Changes the
     * current workspace file name to the given fileName.
     *
     * @param fileName The name of the file to save to.
     * @return QFile::NoError if successful.
     */
    QFile::FileError saveXML(const QString& fileName, SaveOrigin origin = WorkspaceSave);

private:
    /**
     * Update the list of the recently open files.
     * If filename is specified, it will be removed from the list
     * if present and added to the beginning of the list
     */
    void updateRecentFilesList(QString filename = QString());

signals:
    void recentFilesChanged();
    void workingPathChanged(QString workingPath);

public slots:
    void slotLoadDocFromMemory(QByteArray &xmlData);

    /** Clear the whole workspace on request of the connected server, which
     *  is about to replace its own project */
    void slotClearDocFromNetwork();

    void slotSaveAutostart(QString fileName);

private:
    QString m_fileName;
    QStringList m_recentFiles;
    QString m_workingPath;

    /*********************************************************************
     * Import project
     *********************************************************************/
public:
    /** Start the import process for the workspace with the given $fileName */
    Q_INVOKABLE bool loadImportWorkspace(const QString& fileName);

    /** Cancel an ongoing import process started with loadImportWorkspace */
    Q_INVOKABLE void cancelImport();

    /** Perform the actual import of the selected items */
    Q_INVOKABLE void importFromWorkspace();

private:
    ImportManager *m_importManager;
    FixtureRemapManager *m_fixtureRemapManager;

    /*********************************************************************
     * Fixture editor
     *********************************************************************/
public:
    /** Request to create a new fixture definition. If the Fixture Editor
     *  doesn't exist, it will be created */
    Q_INVOKABLE void createFixture();
    Q_INVOKABLE void loadFixture(QString fileName);
    Q_INVOKABLE void editFixture(QString manufacturer, QString model);
    Q_INVOKABLE void closeFixtureEditor();

private:
    FixtureEditor *m_fixtureEditor;
};
#endif // APP_H
