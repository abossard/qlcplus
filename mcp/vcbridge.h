/*
  Q Light Controller Plus
  vcbridge.h

  Copyright (C) Massimo Callegari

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

#ifndef VCBRIDGE_H
#define VCBRIDGE_H

#include <QColor>
#include <QKeySequence>
#include <QRect>
#include <QRectF>
#include <QString>
#include <QVariant>
#include <QVariantMap>
#include <QList>
#include <QMap>
#include <algorithm>
#include <limits>
#include <optional>
#include <variant>

/**
 * Abstract interface for Virtual Console operations.
 * Decouples MCP server tools from the specific UI (v4 Widget vs v5 QML).
 * Each UI provides its own implementation.
 */
class VCBridge
{
public:
    virtual ~VCBridge() {}

    virtual QVariantMap setPerformMode(bool)
    { return {{QStringLiteral("error"), QStringLiteral("DJ control is unavailable")}}; }
    virtual QVariantMap djState() const
    { return {{QStringLiteral("error"), QStringLiteral("DJ control is unavailable")}}; }
    virtual QVariantMap setRecording(bool)
    { return {{QStringLiteral("error"), QStringLiteral("Recording control is unavailable")}}; }
    virtual QVariantMap recordingState() const
    { return {{QStringLiteral("error"), QStringLiteral("Recording control is unavailable")}}; }
    /** The set Perform records into: read-only, as the Show Manager shows it */
    virtual bool showRecorded(quint32) const { return false; }
    /** Song Director: open the Show in the Show Manager and create its blocks there */
    virtual QVariantMap createSongBlocks(quint32)
    { return {{QStringLiteral("error"), QStringLiteral("Song Director is unavailable")}}; }
    /** The default Function per section label. With setFunction, first sets label's default
     *  (functionID Function::invalidId() clears it, as the mapping editor's "none") */
    virtual QVariantMap songLookDefaults(const QString &, quint32, bool)
    { return {{QStringLiteral("error"), QStringLiteral("Song Director is unavailable")}}; }
    /** Drop Functions at timeMs on the Show's Song Director track, as the Show Manager's drop does */
    virtual QVariantMap dropOnSongBlock(quint32, const QList<quint32> &, quint32)
    { return {{QStringLiteral("error"), QStringLiteral("Song Director is unavailable")}}; }
    /** A section edit on the song Show, as the Show Manager's section ruler does
     *  (action, section index, timeMs in Show time, label) */
    virtual QVariantMap editSongSections(quint32, const QString &, qint64, quint32, const QString &)
    { return {{QStringLiteral("error"), QStringLiteral("Song Director is unavailable")}}; }
    /** Song Director (D16): the Show's director track, and a block Collection of any song Show */
    virtual bool isSongDirectorTrack(quint32, quint32) const { return false; }
    virtual bool isSongBlockFunction(quint32) const { return false; }
    /** The song Show's effective sections and the user's section edits */
    virtual QVariantMap songSections(quint32) const
    { return {{QStringLiteral("error"), QStringLiteral("Song Director is unavailable")}}; }
    /** The Show's Song Director track and what each of its blocks was generated as */
    virtual QVariantMap songBlocks(quint32) const
    { return {{QStringLiteral("error"), QStringLiteral("Song Director is unavailable")}}; }
    virtual QVariantMap pressWidget(quint32, const QString &)
    { return {{QStringLiteral("error"), QStringLiteral("Live VC input is unavailable")}}; }

    struct WidgetInfo
    {
        int id;
        QString type;         // display rendering (VCWidget::typeToString)
        QString machineType;  // stable VCType tag; use for logic
        QString caption;
        QRect geometry;
        quint32 functionID;
    };

    struct FeedbackInfo
    {
        int idleValue = 0;
        int activeValue = 0;
        int monitorValue = 0;
        int idleMidiCh = 0;
        int activeMidiCh = 0;
        int monitorMidiCh = 0;
    };

    struct InputMapping
    {
        quint32 universe;
        quint32 channel;
        quint32 sourceId = 0;
        QString sourceName;
        FeedbackInfo feedback;
    };

    /** Describes a valid input source on a widget type */
    struct SourceDef
    {
        QString name;        // e.g., "pan", "tilt", "next"
        quint32 id;          // QLC+ input source ID
        QString description; // e.g., "Pan (X axis)"
    };

    /** Per-fixture configuration for XY Pad creation */
    struct XYPadFixtureConfig
    {
        quint32 fixtureID = 0;
        int head = 0;           // head index for multi-head fixtures
        qreal xMin = 0.0;      // pan range minimum (0.0–1.0 proportion)
        qreal xMax = 1.0;      // pan range maximum
        bool xReverse = false;
        qreal yMin = 0.0;      // tilt range minimum (0.0–1.0 proportion)
        qreal yMax = 1.0;      // tilt range maximum
        bool yReverse = false;
    };

    /** Fixture info returned from XY Pad widget details */
    struct XYPadFixtureInfo
    {
        quint32 fixtureID = 0;
        int head = 0;
        QString name;
        qreal xMin = 0.0;
        qreal xMax = 1.0;
        bool xReverse = false;
        qreal yMin = 0.0;
        qreal yMax = 1.0;
        bool yReverse = false;
        qreal panDegreesMax = 0;   // from fixture physical spec
        qreal tiltDegreesMax = 0;
    };

    /** Optional slider configuration for create/update operations. */
    struct SliderConfig
    {
        std::optional<QString> clickAndGoType;    // "none"/"colors"/"preset"
        std::optional<QString> valueDisplayStyle; // "dmx"/"percentage"
        std::optional<bool>    invertedAppearance;
        std::optional<qreal>   rangeLowLimit;     // 0–255
        std::optional<qreal>   rangeHighLimit;    // 0–255
        std::optional<bool>    monitorEnabled;
        std::optional<QString> gmValueMode;       // "limit"/"reduce"  (grandmaster only)
        std::optional<QString> gmChannelMode;     // "intensity"/"allchannels" (grandmaster only)
    };

    /** Button extended configuration */
    struct ButtonConfig
    {
        std::optional<quint32> functionID;
        std::optional<QString> action;         // "toggle"/"flash"/"blackout"/"stopall"/"freeze"/"freezehold"
        std::optional<QString> iconPath;
        std::optional<bool> startupIntensityEnabled;
        std::optional<qreal> startupIntensity; // 0.0-1.0
        std::optional<bool> flashOverride;
        std::optional<bool> flashForceLTP;
        std::optional<int> stopAllFadeTime;    // ms
    };

    /** Frame/SoloFrame configuration */
    struct FrameConfig
    {
        std::optional<bool> multipageMode;
        std::optional<int> totalPages;
        std::optional<bool> pagesLoop;
        std::optional<QStringList> pageLabels;
        std::optional<bool> headerVisible;
        std::optional<bool> enableButtonVisible;
        std::optional<bool> collapsed;
        // SoloFrame only:
        std::optional<bool> soloframeMixing;
        std::optional<bool> excludeMonitoredFunctions;
    };

    /** CueList configuration */
    struct CueListConfig
    {
        std::optional<quint32> chaserID;
        std::optional<QString> nextPrevBehavior;  // "defaultRunFirst"/"runNext"/"select"/"nothing"
        std::optional<QString> playbackLayout;    // "playPauseStop"/"playStopPause"
        std::optional<QString> sideFaderMode;     // "none"/"crossfade"/"steps"
    };

    /** Matrix (Animation) configuration */
    struct MatrixConfig
    {
        std::optional<quint32> functionID;
        std::optional<QColor> color1, color2, color3, color4, color5;
        std::optional<QVector<QColor>> colors;   // dynamic colors array (takes precedence over colorN)
        std::optional<QString> animation;        // algorithm name
        std::optional<bool> instantApply;
        std::optional<quint32> visibilityMask;
    };

    /** Clock schedule entry */
    struct ClockScheduleInfo
    {
        quint32 functionID = (quint32)-1;
        int hour = 0, minute = 0, second = 0;
    };

    /** Clock configuration */
    struct ClockConfig
    {
        std::optional<QString> clockType;        // "clock"/"stopwatch"/"countdown"
        std::optional<int> countdownH, countdownM, countdownS;
        std::optional<QList<ClockScheduleInfo>> schedules;
    };

    /** SpeedDial function with per-function multipliers */
    struct SpeedDialFunctionInfo
    {
        quint32 functionID = (quint32)-1;
        QString fadeInMultiplier = "none";    // "none","0","1/16","1/8","1/4","1/2","1","2","4","8","16"
        QString fadeOutMultiplier = "none";
        QString durationMultiplier = "1";
    };

    /** SpeedDial preset (named speed value) */
    struct SpeedDialPresetInfo
    {
        QString name;
        int value = 0;  // milliseconds
    };

    /** SpeedDial configuration */
    struct SpeedDialConfig
    {
        std::optional<QList<SpeedDialFunctionInfo>> functions;
        std::optional<QList<SpeedDialPresetInfo>> presets;
        std::optional<quint32> absoluteValueMin;
        std::optional<quint32> absoluteValueMax;
        std::optional<quint32> visibilityMask;
        std::optional<bool> resetFactorOnDialChange;
    };

    /** RecordPanel configuration */
    struct RecordPanelConfig
    {
        std::optional<QString> targetFolder;
        std::optional<QString> scenePrefix;
        std::optional<QString> chaserPrefix;
        std::optional<uint> defaultFadeIn;
        std::optional<uint> defaultHold;
        std::optional<uint> defaultFadeOut;
    };

    /** XY Pad preset */
    struct XYPadPresetInfo
    {
        QString name;
        QString type;  // "position"/"efx"/"scene"/"fixtureGroup"
        QPointF position;           // for position type
        quint32 functionID = (quint32)-1;  // for efx/scene type
    };

    /** Font configuration */
    struct FontConfig
    {
        std::optional<QString> family;
        std::optional<int> pointSize;
        std::optional<bool> bold;
        std::optional<bool> italic;
    };

    struct WidgetDetails
    {
        int id = -1;
        QString type;         // display rendering (VCWidget::typeToString)
        QString machineType;  // stable VCType tag; use for logic
        QString caption;
        QRect geometry;
        quint32 functionID = (quint32)-1;  // Function::invalidId() when unbound
        QString action;          // Button only: toggle/flash/blackout/stopall/freeze/freezehold
        QString sliderMode;      // Slider only: level/playback/submaster/grandmaster
        QList<QPair<quint32, quint32>> channels;  // Slider level-mode channels
        QList<InputMapping> inputMappings;
        QColor bgColor;
        QColor fgColor;
        QList<SourceDef> validSources;
        int parentID = -1;
        int childPageIndex = 0;

        // Slider extended properties
        QString clickAndGoType;               // "none"/"colors"/"preset"
        QString valueDisplayStyle;            // "dmx"/"percentage"
        bool sliderInvertedAppearance = false;
        qreal rangeLowLimit = 0;
        qreal rangeHighLimit = 255;
        bool monitorEnabled = false;
        QString gmValueMode;                  // "limit"/"reduce"
        QString gmChannelMode;                // "intensity"/"allchannels"

        // XY Pad specific
        QString displayMode;                  // "degrees", "percentage", "dmx"
        bool invertedAppearance = false;
        QList<XYPadFixtureInfo> xyPadFixtures;
        QPointF xyPadPosition;                // current position (0.0–1.0)

        // Audio Triggers specific
        bool captureEnabled = false;
        int volumeLevel = 100;                // 0–255
        int barsNumber = 0;
        struct AudioBarInfo
        {
            int barIndex = 0;
            QString sourceKey;
            QString label;
            QString color;
            QString type;                     // "none", "dmx", "function", "widget"
            int minThreshold = 51;            // 0–255 (default 20%)
            int maxThreshold = 204;           // 0–255 (default 80%)
            int divisor = 1;
            quint32 functionID = (quint32)-1;
            QString functionName;
            quint32 widgetID = (quint32)-1;
            QString widgetName;
            QList<QPair<quint32, quint32>> dmxChannels; // {fixtureID, channel}
        };
        QList<AudioBarInfo> audioBars;

        // Button extended
        QString iconPath;
        bool startupIntensityEnabled = false;
        qreal startupIntensity = 1.0;
        bool flashOverride = false;
        bool flashForceLTP = false;
        int stopAllFadeTime = 0;
        int buttonState = 0;          // 0=Inactive, 1=Monitoring, 2=Active

        // Slider extended
        QString widgetStyle;              // "slider"/"knob"
        bool catchValues = false;

        // Frame extended
        bool multipageMode = false;
        int totalPages = 1;
        int currentPage = 0;
        bool pagesLoop = false;
        QStringList pageLabels;
        bool headerVisible = true;
        bool enableButtonVisible = false;
        bool collapsed = false;
        bool soloframeMixing = false;
        bool excludeMonitoredFunctions = false;

        // Frame grid layout
        QString gridLayoutMode;               // "free" (default) / "grid"
        int gridColumns = 12;
        int gridRowHeight = 0;                // 0 = auto from snapping
        bool gridCompact = true;

        // CueList extended
        QString nextPrevBehavior;
        QString playbackLayout;
        QString sideFaderMode;

        // Clock extended
        QString clockType;
        int countdownH = 0, countdownM = 0, countdownS = 0;
        QList<ClockScheduleInfo> clockSchedules;

        // SpeedDial extended
        QList<SpeedDialFunctionInfo> speedDialFunctions;
        QList<SpeedDialPresetInfo> speedDialPresets;
        quint32 absoluteValueMin = 0;
        quint32 absoluteValueMax = 0;
        quint32 speedDialVisibilityMask = 0;
        bool resetFactorOnDialChange = false;

        // Matrix extended
        quint32 matrixVisibilityMask = 0;
        bool matrixInstantApply = false;
        QColor matrixColor1, matrixColor2, matrixColor3, matrixColor4, matrixColor5;
        QVector<QColor> matrixColors;  // all colors as dynamic array
        int matrixColorCount = 0;
        QString matrixAnimation;

        // XY Pad presets
        QList<XYPadPresetInfo> xyPadPresets;

        // RecordPanel extended
        QString rpTargetFolder;
        QString rpScenePrefix;
        QString rpChaserPrefix;
        uint rpDefaultFadeIn = 0;
        uint rpDefaultHold = 0;
        uint rpDefaultFadeOut = 0;
        bool rpIsRecordingChaser = false;

        // Base widget extended
        FontConfig fontConfig;
        QString backgroundImage;
        bool disabled = false;
    };

    struct PageInfo
    {
        int index;
        QString name;
        QString externalInputMode;  // "Normal", "Override", or "Inherit"
        QList<WidgetInfo> widgets;
    };

    // ─── MCP authoring contracts (S0b shared checkpoint) ───────────────────

    struct AuthoringSetupQuery
    {
        enum class Kind
        {
            Widgets,
            Pages,
            Subpages,
        };

        Kind kind = Kind::Widgets;
        int limit = 100;
        QString cursor;
        QStringList fields;
        quint32 pageWidgetID = (quint32)-1;
        quint32 frameWidgetID = (quint32)-1;
        int childSubpage = -1;
        QList<quint32> widgetIDs;
        bool recursive = true;
        QString nameFilter;
        QString typeFilter;
    };

    struct AuthoringTargetControlQuery
    {
        enum class Kind
        {
            Targets,
            Sources,
            Profiles,
        };

        Kind kind = Kind::Targets;
        int limit = 100;
        QString cursor;
        QStringList fields;
        QList<quint32> widgetIDs;
        QString pluginName;
        QString profileName;
        quint32 inputUniverseID = (quint32)-1;
    };

    struct AuthoringRecordingQuery
    {
        enum class Kind
        {
            References,
            Commands,
        };

        Kind kind = Kind::References;
        int limit = 100;
        QString cursor;
        QStringList fields;
        quint32 showFunctionID = (quint32)-1;
        QString controlRecordingUUID;
        qint64 fromTimeMs = -1;
        qint64 toTimeMs = -1;
    };

    using AuthoringQuery = std::variant<AuthoringSetupQuery, AuthoringTargetControlQuery, AuthoringRecordingQuery>;

    struct AuthoringGeometryChange
    {
        quint32 widgetID = (quint32)-1;
        QRectF logicalRect;
    };

    struct AuthoringLayoutRequest
    {
        enum class Operation
        {
            Geometry,
            Reorder,
            MoveGroup,
            Align,
            PageCreate,
            PageRename,
            PageDelete,
            FramePages,
        };

        Operation operation = Operation::Geometry;
        QList<AuthoringGeometryChange> geometryChanges;
        QList<quint32> widgetIDs;
        std::optional<quint32> destinationFrameWidgetID;
        std::optional<int> destinationSubpage;
        std::optional<quint32> beforeWidgetID;
        std::optional<quint32> anchorWidgetID;
        std::optional<QPointF> logicalAnchor;
        std::optional<quint32> frameWidgetID;
        std::optional<quint32> pageWidgetID;
        std::optional<int> columns;
        std::optional<int> padding;
        std::optional<QString> name;
        std::optional<int> totalPages;
        std::optional<QStringList> pageLabels;
        std::optional<bool> pagesLoop;
        bool requireAtomic = false;
        QString diffDetail = QStringLiteral("summary");
        QString expectedBasis;
        bool snapToGrid = false;
    };

    struct AuthoringSourceKey
    {
        std::optional<quint8> controlSlotID;
        std::optional<quint32> inputUniverseID;
        std::optional<quint32> inputChannel;
        std::optional<int> childSubpage;
    };

    struct AuthoringDestination
    {
        std::optional<quint32> inputUniverseID;
        std::optional<quint32> inputChannel;
        std::optional<QString> profileName;
    };

    struct AuthoringBindingItem
    {
        enum class Kind
        {
            Function,
            Controller,
            Key,
            Feedback,
        };

        enum class Action
        {
            Set,
            Clear,
            Append,
            Move,
            Remove,
        };

        quint32 widgetID = (quint32)-1;
        Kind kind = Kind::Function;
        Action action = Action::Set;
        std::optional<quint8> controlSlotID;
        std::optional<quint32> functionID;
        std::optional<AuthoringSourceKey> sourceKey;
        std::optional<AuthoringDestination> destination;
        std::optional<QString> keySequence;
        std::optional<int> idleValue;
        std::optional<int> activeValue;
        std::optional<int> monitorValue;
        std::optional<int> idleChannel;
        std::optional<int> activeChannel;
        std::optional<int> monitorChannel;
    };

    struct AuthoringBindingsRequest
    {
        QList<AuthoringBindingItem> items;
        QString expectedBasis;
        bool allowFanout = false;
        bool requireAtomic = false;
        QString diffDetail = QStringLiteral("summary");
    };

    struct AuthoringRecordPanelItem
    {
        quint32 widgetID = (quint32)-1;
        std::optional<QString> targetFolder;
        std::optional<QString> scenePrefix;
        std::optional<QString> chaserPrefix;
        std::optional<uint> defaultFadeIn;
        std::optional<uint> defaultHold;
        std::optional<uint> defaultFadeOut;
    };

    struct AuthoringRecordPanelRequest
    {
        QList<AuthoringRecordPanelItem> items;
        QString expectedBasis;
        bool requireAtomic = false;
        QString diffDetail = QStringLiteral("summary");
    };

    using AuthoringRequest = std::variant<AuthoringLayoutRequest, AuthoringBindingsRequest, AuthoringRecordPanelRequest>;

    struct AuthoringLimitation
    {
        QString code;
        QString scope;
        QString message;
    };

    struct AuthoringWorkSummary
    {
        int scannedSummaryRows = 0;
        int hydratedRows = 0;
        int serializedRows = 0;
        int payloadBytes = 0;
    };

    struct AuthoringReadRow
    {
        struct SetupPageRow
        {
            quint32 pageWidgetID = (quint32)-1;
            int pageIndex = -1;
            QString caption;
            QString externalInputMode;
            std::optional<QString> configurationDigest;
        };

        struct SetupSubpageRow
        {
            quint32 frameWidgetID = (quint32)-1;
            int childSubpage = -1;
            QString label;
            std::optional<QString> configurationDigest;
        };

        struct SetupWidgetRow
        {
            quint32 widgetID = (quint32)-1;
            quint32 pageWidgetID = (quint32)-1;
            qint32 parentWidgetID = -1;
            int childSubpage = -1;
            int siblingIndex = -1;
            QString machineType;
            QString caption;
            std::optional<QRectF> logicalGeometry;
            struct FunctionBindingGroup
            {
                std::optional<quint32> functionID;
                std::optional<QString> action;
            };
            struct InputBindingGroup
            {
                struct Entry
                {
                    AuthoringSourceKey sourceKey;
                    std::optional<int> sourceOrdinal;
                    std::optional<QString> sourceName;
                    std::optional<QString> configurationDigest;
                    bool duplicate = false;
                    bool ambiguous = false;
                };
                QList<Entry> entries;
            };
            struct FeedbackGroup
            {
                struct Entry
                {
                    AuthoringSourceKey sourceKey;
                    std::optional<int> sourceOrdinal;
                    std::optional<int> idleValue;
                    std::optional<int> activeValue;
                    std::optional<int> monitorValue;
                    std::optional<int> idleChannel;
                    std::optional<int> activeChannel;
                    std::optional<int> monitorChannel;
                    std::optional<QString> configurationDigest;
                };
                QList<Entry> entries;
            };
            struct RecordPanelGroup
            {
                std::optional<QString> targetFolder;
                std::optional<QString> scenePrefix;
                std::optional<QString> chaserPrefix;
                std::optional<uint> defaultFadeIn;
                std::optional<uint> defaultHold;
                std::optional<uint> defaultFadeOut;
            };
            struct AppearanceGroup
            {
                std::optional<QColor> bgColor;
                std::optional<QColor> fgColor;
                std::optional<bool> disabled;
            };
            struct FrameConfigurationGroup
            {
                std::optional<int> totalPages;
                std::optional<int> currentPage;
                std::optional<bool> pagesLoop;
                std::optional<QStringList> pageLabels;
            };
            std::optional<FunctionBindingGroup> functionBinding;
            std::optional<InputBindingGroup> inputBindings;
            std::optional<FeedbackGroup> feedback;
            std::optional<RecordPanelGroup> recordPanel;
            std::optional<AppearanceGroup> appearance;
            std::optional<FrameConfigurationGroup> frameConfiguration;
            std::optional<QString> configurationDigest;
        };

        struct TargetRow
        {
            quint32 widgetID = (quint32)-1;
            quint8 controlSlotID = 0;
            QString label;
            QString sourceName;
            std::optional<QString> validationLevel;
            std::optional<bool> assignmentSupported;
            std::optional<QString> valueDomain;
            std::optional<bool> keyboardAllowed;
            std::optional<SetupWidgetRow::InputBindingGroup> inputBindings;
            std::optional<SetupWidgetRow::FeedbackGroup> feedback;
            std::optional<QString> configurationDigest;
        };

        struct SourceRow
        {
            QString pluginName;
            QString direction;
            std::optional<quint32> inputLine;
            std::optional<quint32> outputLine;
            std::optional<QString> inputUID;
            std::optional<QString> outputUID;
            std::optional<quint32> inputUniverseID;
            std::optional<QString> status;
            std::optional<QString> reason;
            std::optional<int> sourceOrdinal;
            std::optional<QString> configurationDigest;
        };

        struct ProfileRow
        {
            QString profileName;
            QString manufacturer;
            QString model;
            QString type;
            std::optional<QString> configurationDigest;
        };

        struct ProfileChannelRow
        {
            enum class Movement
            {
                Absolute,
                Relative,
            };

            QString profileName;
            int profileChannelNumber = -1;
            quint32 inputChannel = (quint32)-1;
            QString name;
            QString type;
            Movement movement = Movement::Absolute;
            int sensitivity = 0;
            std::optional<QString> configurationDigest;
        };

        struct ProfileFeedbackTableRow
        {
            QString profileName;
            QString table;
            int key = -1;
            std::optional<QString> label;
            std::optional<QString> color;
            std::optional<QString> configurationDigest;
        };

        struct RecordingReferenceRow
        {
            quint32 showFunctionID = (quint32)-1;
            QString controlRecordingUUID;
            QString role;
            QString attribute;
            std::optional<QString> status;
            std::optional<QString> reason;
            int count = 0;
        };

        struct RecordingCommandRow
        {
            quint32 showFunctionID = (quint32)-1;
            quint32 eventID = (quint32)-1;
            std::optional<qint64> timeMs;
            std::optional<int> order;
            std::optional<quint32> pairID;
            std::optional<QString> action;
            QString controlRecordingUUID;
            std::optional<QString> role;
            std::optional<QString> attribute;
            std::optional<QVariant> payload;
        };

        using TypedRow = std::variant<SetupPageRow, SetupSubpageRow, SetupWidgetRow,
                                      TargetRow, SourceRow, ProfileRow, ProfileChannelRow, ProfileFeedbackTableRow,
                                      RecordingReferenceRow, RecordingCommandRow>;

        // Avoid GCC's default-construction check on the first nested alternative.
        TypedRow row{SetupPageRow{}};
        QList<AuthoringLimitation> limitations;
    };

    struct AuthoringReadResult
    {
        int version = 1;
        QString basis;
        QString basisScope;
        QList<AuthoringReadRow> rows;
        bool complete = false;
        QString nextCursor;
        QString code;
        QString error;
        QList<AuthoringLimitation> limitations;
        AuthoringWorkSummary work;
    };

    struct AuthoringFieldChange
    {
        QString field;
        QVariant before;
        QVariant after;
        bool changed = false;
        QString note;
    };

    struct AuthoringPreconditionObservation
    {
        QString name;
        bool met = false;
        QString scope;
        QString reason;
    };

    struct AuthoringPreparationItem
    {
        enum class Status
        {
            Ok,
            Error,
        };

        enum class Outcome
        {
            Prepared,
            Unchanged,
            Refused,
            Unsupported,
        };

        int index = -1;
        Status status = Status::Ok;
        Outcome outcome = Outcome::Prepared;
        QString code;
        QString error;
        quint32 targetWidgetID = (quint32)-1;
        std::optional<quint32> selectedPageWidgetID;
        std::optional<qint32> selectedParentWidgetID;
        std::optional<int> selectedChildSubpage;
        std::optional<quint8> selectedControlSlotID;
        std::optional<quint32> selectedFunctionID;
        std::optional<quint32> selectedFunctionBeforeID;
        std::optional<quint32> selectedFunctionAfterID;
        std::optional<AuthoringSourceKey> selectedSourceKey;
        std::optional<int> sourceOrdinal;
        std::optional<QString> configurationDigest;
        QList<AuthoringFieldChange> changes;
        int changedCount = 0;
        QRectF beforeLogicalRect;
        QRectF afterLogicalRect;
        QList<AuthoringLimitation> limitations;
    };

    struct AuthoringPreparationResult
    {
        enum class AtomicScope
        {
            NativeGroup,
            IndependentItems,
        };

        enum class DiffDetail
        {
            Summary,
            Full,
        };

        int version = 1;
        QString basis;
        QString code;
        QString error;
        QString preparationToken;
        int expiresInMs = 0;
        AtomicScope atomicScope = AtomicScope::NativeGroup;
        DiffDetail diffDetail = DiffDetail::Summary;
        QString candidateDigest;
        bool diffComplete = true;
        QList<AuthoringPreparationItem> items;
        QList<AuthoringLimitation> limitations;
        QList<AuthoringPreconditionObservation> preconditions;
        AuthoringWorkSummary work;
    };

    struct AuthoringApplyItem
    {
        enum class Status
        {
            Ok,
            Error,
        };

        enum class Outcome
        {
            Applied,
            Unchanged,
            Refused,
            Partial,
            NotApplied,
        };

        int index = -1;
        Status status = Status::Ok;
        Outcome outcome = Outcome::Applied;
        QString code;
        QString error;
        quint32 targetWidgetID = (quint32)-1;
        std::optional<quint32> selectedPageWidgetID;
        std::optional<qint32> selectedParentWidgetID;
        std::optional<int> selectedChildSubpage;
        std::optional<quint8> selectedControlSlotID;
        std::optional<quint32> selectedFunctionID;
        std::optional<quint32> selectedFunctionBeforeID;
        std::optional<quint32> selectedFunctionAfterID;
        std::optional<AuthoringSourceKey> selectedSourceKey;
        std::optional<int> sourceOrdinal;
        std::optional<QString> configurationDigest;
        QList<AuthoringFieldChange> changes;
        int changedCount = 0;
        QRectF beforeLogicalRect;
        QRectF afterLogicalRect;
        QList<AuthoringLimitation> limitations;
    };

    struct AuthoringApplyResult
    {
        using AtomicScope = AuthoringPreparationResult::AtomicScope;

        int version = 1;
        bool applied = false;
        bool tokenConsumed = false;
        QString code;
        QString error;
        AtomicScope atomicScope = AtomicScope::NativeGroup;
        QList<AuthoringApplyItem> items;
        QList<AuthoringLimitation> limitations;
        AuthoringWorkSummary work;
    };

    static constexpr int kAuthoringMaxLiveRecords = 32;
    static constexpr qint64 kAuthoringRecordTtlMs = 60000;
    static constexpr int kAuthoringMaxItemsPerRequest = 128;
    static constexpr int kAuthoringMaxGuardsPerRecord = 4096;
    static constexpr int kAuthoringMaxCanonicalRequestBytes = 65536;

    virtual AuthoringReadResult queryAuthoring(const AuthoringQuery &query) const
    {
        Q_UNUSED(query);
        return unsupportedAuthoringRead();
    }

    virtual AuthoringPreparationResult prepareAuthoring(const AuthoringRequest &request)
    {
        Q_UNUSED(request);
        return unsupportedAuthoringPreparation();
    }

    virtual AuthoringApplyResult applyAuthoring(const QString &preparationToken)
    {
        Q_UNUSED(preparationToken);
        return unsupportedAuthoringApply();
    }

protected:
    static AuthoringReadResult unsupportedAuthoringRead()
    {
        AuthoringReadResult result;
        result.code = QStringLiteral("unsupportedBridge");
        result.error = QStringLiteral("Authoring operations are not supported by this bridge");
        return result;
    }

    static AuthoringPreparationResult unsupportedAuthoringPreparation()
    {
        AuthoringPreparationResult result;
        result.code = QStringLiteral("unsupportedBridge");
        result.error = QStringLiteral("Authoring operations are not supported by this bridge");
        return result;
    }

    static AuthoringApplyResult unsupportedAuthoringApply()
    {
        AuthoringApplyResult result;
        result.code = QStringLiteral("unsupportedBridge");
        result.error = QStringLiteral("Authoring operations are not supported by this bridge");
        return result;
    }

public:

    // Pages
    virtual int addPage(const QString &name) = 0;
    virtual QList<PageInfo> pages() const = 0;
    virtual int pagesCount() const = 0;

    // Frames
    virtual int addFrame(int pageIndex, const QRect &geometry,
                         const QString &caption, bool solo) = 0;
    virtual int addFrameInFrame(int parentID, const QRect &geometry,
                                const QString &caption, bool solo)
        { Q_UNUSED(parentID); Q_UNUSED(geometry); Q_UNUSED(caption); Q_UNUSED(solo); return -1; }

    // Widgets — return widget ID, -1 on failure
    virtual int addButton(int parentID, const QRect &geometry,
                          quint32 functionID, const QString &caption,
                          const QString &action,
                          int stopAllFadeTime = 0) = 0;

    virtual int addSlider(int parentID, const QRect &geometry,
                          const QString &mode, const QString &caption,
                          quint32 functionID,
                          const QList<QPair<quint32, quint32>> &channels) = 0;

    virtual int addXYPad(int parentID, const QRect &geometry,
                         const QList<quint32> &fixtureIDs) = 0;

    /** Extended XY Pad creation with per-fixture config, display mode, and inverted Y */
    virtual int addXYPadEx(int parentID, const QRect &geometry,
                           const QList<XYPadFixtureConfig> &fixtures,
                           const QString &displayMode = "degrees",
                           bool invertedAppearance = false)
    {
        // Default: delegate to simple version (backwards compat)
        QList<quint32> ids;
        for (const auto &f : fixtures)
            ids.append(f.fixtureID);
        Q_UNUSED(displayMode); Q_UNUSED(invertedAppearance);
        return addXYPad(parentID, geometry, ids);
    }

    // XY Pad runtime position control
    virtual bool setXYPadPosition(int widgetID, qreal x, qreal y)
        { Q_UNUSED(widgetID); Q_UNUSED(x); Q_UNUSED(y); return false; }

    // XY Pad property mutations
    virtual bool setXYPadDisplayMode(int widgetID, const QString &mode)
        { Q_UNUSED(widgetID); Q_UNUSED(mode); return false; }
    virtual bool setXYPadInvertedAppearance(int widgetID, bool inverted)
        { Q_UNUSED(widgetID); Q_UNUSED(inverted); return false; }
    virtual bool addXYPadFixture(int widgetID, const XYPadFixtureConfig &config)
        { Q_UNUSED(widgetID); Q_UNUSED(config); return false; }
    virtual bool removeXYPadFixture(int widgetID, quint32 fixtureID, int head = 0)
        { Q_UNUSED(widgetID); Q_UNUSED(fixtureID); Q_UNUSED(head); return false; }

    virtual int addCueList(int parentID, const QRect &geometry,
                           quint32 chaserID, const QString &caption) = 0;

    virtual int addLabel(int parentID, const QRect &geometry,
                         const QString &text) = 0;

    // Input mapping
    virtual bool mapWidgetInput(int widgetID, quint32 universe,
                                quint32 channel) = 0;

    // Feedback (legacy — operates on first input source)
    virtual bool setWidgetFeedback(int widgetID,
                                   int idleValue, int activeValue, int monitorValue,
                                   int idleMidiCh, int activeMidiCh, int monitorMidiCh) = 0;

    // Read feedback from the widget's first input source
    virtual FeedbackInfo getWidgetFeedback(int widgetID) const
        { Q_UNUSED(widgetID); return FeedbackInfo(); }

    // Number of input sources on a widget
    virtual int widgetInputSourceCount(int widgetID) const
        { Q_UNUSED(widgetID); return 0; }

    // Get valid source names/IDs for a widget type
    virtual QList<SourceDef> getWidgetSourceDefs(int widgetID) const
        { Q_UNUSED(widgetID); return {}; }

    // Set feedback on a specific named source
    virtual bool setWidgetFeedbackByName(int widgetID, const QString &sourceName,
                                         int idleVal, int activeVal, int monitorVal,
                                         int idleCh, int activeCh, int monitorCh)
        { Q_UNUSED(widgetID); Q_UNUSED(sourceName);
          Q_UNUSED(idleVal); Q_UNUSED(activeVal); Q_UNUSED(monitorVal);
          Q_UNUSED(idleCh); Q_UNUSED(activeCh); Q_UNUSED(monitorCh); return false; }

    // Get feedback for a specific named source
    virtual FeedbackInfo getWidgetFeedbackByName(int widgetID, const QString &sourceName) const
        { Q_UNUSED(widgetID); Q_UNUSED(sourceName); return FeedbackInfo(); }

    // Widget colors
    virtual bool setWidgetColors(int widgetID,
                                 const QColor &bgColor = QColor(),
                                 const QColor &fgColor = QColor()) = 0;

    // Speed Dial widget
    virtual int addSpeedDial(int parentID, const QRect &geometry,
                             const QList<quint32> &functionIDs) = 0;

    // Audio Triggers widget
    virtual int addAudioTriggers(int parentID, const QRect &geometry) = 0;

    /** Per-bar configuration for audio triggers */
    struct AudioBarConfig
    {
        int barIndex = 0;
        QString type = "none";               // "none", "dmx", "function", "widget"
        int minThreshold = 20;               // 0–100 scale (default 20%)
        int maxThreshold = 80;               // 0–100 scale (default 80%)
        int divisor = 1;
        quint32 functionID = (quint32)-1;
        quint32 widgetID = (quint32)-1;
        QList<QPair<quint32, quint32>> dmxChannels; // {fixtureID, channel}
    };

    // Audio Triggers property mutations
    virtual bool configureAudioTriggerBar(int widgetID, const AudioBarConfig &config)
        { Q_UNUSED(widgetID); Q_UNUSED(config); return false; }
    virtual bool setAudioTriggerCapture(int widgetID, bool enabled)
        { Q_UNUSED(widgetID); Q_UNUSED(enabled); return false; }
    virtual bool setAudioTriggerVolume(int widgetID, int volume)
        { Q_UNUSED(widgetID); Q_UNUSED(volume); return false; }
    virtual bool setAudioTriggerBarsNumber(int widgetID, int count)
        { Q_UNUSED(widgetID); Q_UNUSED(count); return false; }

    // Clock widget
    virtual int addClock(int parentID, const QRect &geometry,
                         const QString &clockType) = 0;

    // RecordPanel widget
    virtual int addRecordPanel(int parentID, const QRect &geometry) = 0;

    // Idempotency lookups (default: not found → always create)
    virtual int findPageByName(const QString &name) const
        { Q_UNUSED(name); return -1; }
    virtual int findWidgetByCaption(int parentID, const QString &widgetType,
                                    const QString &caption) const
        { Q_UNUSED(parentID); Q_UNUSED(widgetType); Q_UNUSED(caption); return -1; }

    // Auto-layout: returns next available position inside a parent frame
    virtual QRect nextWidgetPosition(int parentID, int width, int height) const
        { Q_UNUSED(parentID); return QRect(0, 0, width, height); }

    // Horizontal flow layout: places widgets left-to-right, wrapping to next row.
    // columns=0 auto-computes from parent width and widget width.
    virtual QRect nextWidgetPositionFlow(int parentID, int widgetWidth, int widgetHeight,
                                         int columns = 0) const
        { Q_UNUSED(parentID); Q_UNUSED(columns); return QRect(0, 0, widgetWidth, widgetHeight); }

    // Widget details query
    virtual WidgetDetails getWidgetDetails(int widgetID) const
        { Q_UNUSED(widgetID); return WidgetDetails(); }
    virtual bool setWidgetPage(int widgetID, int pageIndex)
        { Q_UNUSED(widgetID); Q_UNUSED(pageIndex); return false; }

    // Widget property mutations
    virtual bool setWidgetCaption(int widgetID, const QString &caption)
        { Q_UNUSED(widgetID); Q_UNUSED(caption); return false; }
    virtual bool setButtonFunction(int widgetID, quint32 functionID)
        { Q_UNUSED(widgetID); Q_UNUSED(functionID); return false; }
    virtual bool setButtonAction(int widgetID, const QString &action)
        { Q_UNUSED(widgetID); Q_UNUSED(action); return false; }
    virtual bool setSliderMode(int widgetID, const QString &mode)
        { Q_UNUSED(widgetID); Q_UNUSED(mode); return false; }
    virtual bool setSliderFunction(int widgetID, quint32 functionID)
        { Q_UNUSED(widgetID); Q_UNUSED(functionID); return false; }
    virtual bool setSliderChannels(int widgetID, const QList<QPair<quint32, quint32>> &channels)
        { Q_UNUSED(widgetID); Q_UNUSED(channels); return false; }
    virtual bool configureSlider(int widgetID, const SliderConfig &config)
        { Q_UNUSED(widgetID); Q_UNUSED(config); return false; }

    // Input mapping (add without clearing existing)
    virtual bool addWidgetInput(int widgetID, quint32 universe, quint32 channel)
        { Q_UNUSED(widgetID); Q_UNUSED(universe); Q_UNUSED(channel); return false; }
    virtual bool removeWidgetInput(int widgetID, quint32 universe, quint32 channel)
        { Q_UNUSED(widgetID); Q_UNUSED(universe); Q_UNUSED(channel); return false; }

    // Widget reparenting — move widget to a different frame
    virtual bool reparentWidget(int widgetID, int newParentID, const QRect &geo)
        { Q_UNUSED(widgetID); Q_UNUSED(newParentID); Q_UNUSED(geo); return false; }

    // Resize an existing widget
    virtual void setWidgetGeometry(int widgetID, const QRect &geo)
        { Q_UNUSED(widgetID); Q_UNUSED(geo); }
    virtual QString setWidgetGeometryChecked(int widgetID, const QRect &geo)
        { Q_UNUSED(widgetID); Q_UNUSED(geo); return QStringLiteral("Geometry editing is not supported by this bridge"); }
    virtual int createWidgetOnPage(int parentID, const QString &type, const QRect &geo,
                                   const QString &caption, int subpage)
    {
        Q_UNUSED(parentID); Q_UNUSED(type); Q_UNUSED(geo);
        Q_UNUSED(caption); Q_UNUSED(subpage);
        return -1;
    }

    /** Pure-math flow layout helper: computes position for the childCount-th widget. */
    static QRect computeFlowPosition(int parentWidth, int headerHeight,
                                      int childCount, int widgetWidth, int widgetHeight,
                                      int columns, int pad)
    {
        if (columns <= 0)
            columns = qMax(1, (parentWidth - pad) / (widgetWidth + pad));

        int effectiveWidth = (parentWidth - (columns + 1) * pad) / columns;

        int row = childCount / columns;
        int col = childCount % columns;
        int x = pad + col * (effectiveWidth + pad);
        int y = headerHeight + row * (widgetHeight + pad);

        return QRect(x, y, effectiveWidth, widgetHeight);
    }

    // Widget deletion
    virtual bool removeWidget(int widgetID)
        { Q_UNUSED(widgetID); return false; }

    /** Get the current snap-to-grid size in pixels */
    virtual int snappingSize() const { return 5; }

    // Matrix widget
    virtual int addMatrix(int parentID, const QRect &geometry,
                          quint32 functionID, const QString &caption)
        { Q_UNUSED(parentID); Q_UNUSED(geometry); Q_UNUSED(functionID); Q_UNUSED(caption); return -1; }
    virtual bool configureMatrix(int widgetID, const MatrixConfig &config)
        { Q_UNUSED(widgetID); Q_UNUSED(config); return false; }

    // Button extended config
    virtual bool configureButton(int widgetID, const ButtonConfig &config)
        { Q_UNUSED(widgetID); Q_UNUSED(config); return false; }

    // Frame extended config
    virtual bool configureFrame(int widgetID, const FrameConfig &config)
        { Q_UNUSED(widgetID); Q_UNUSED(config); return false; }

    // CueList extended config
    virtual bool configureCueList(int widgetID, const CueListConfig &config)
        { Q_UNUSED(widgetID); Q_UNUSED(config); return false; }

    // Clock extended config
    virtual bool configureClock(int widgetID, const ClockConfig &config)
        { Q_UNUSED(widgetID); Q_UNUSED(config); return false; }

    // SpeedDial extended config
    virtual bool configureSpeedDial(int widgetID, const SpeedDialConfig &config)
        { Q_UNUSED(widgetID); Q_UNUSED(config); return false; }

    // RecordPanel extended config
    virtual bool configureRecordPanel(int widgetID, const RecordPanelConfig &config)
        { Q_UNUSED(widgetID); Q_UNUSED(config); return false; }

    // XY Pad presets
    virtual bool setXYPadPresets(int widgetID, const QList<XYPadPresetInfo> &presets)
        { Q_UNUSED(widgetID); Q_UNUSED(presets); return false; }

    // Key sequences (generic — sourceName determines which input source)
    virtual bool setWidgetKeySequence(int widgetID, const QString &sourceName,
                                       const QKeySequence &keySequence)
        { Q_UNUSED(widgetID); Q_UNUSED(sourceName); Q_UNUSED(keySequence); return false; }

    // Multi-input mapping with named source
    virtual bool mapWidgetInputByName(int widgetID, const QString &sourceName,
                                       quint32 universe, quint32 channel)
        { Q_UNUSED(widgetID); Q_UNUSED(sourceName); Q_UNUSED(universe); Q_UNUSED(channel); return false; }

    // Base widget properties
    virtual bool setWidgetFont(int widgetID, const FontConfig &font)
        { Q_UNUSED(widgetID); Q_UNUSED(font); return false; }
    virtual bool setWidgetBackgroundImage(int widgetID, const QString &path)
        { Q_UNUSED(widgetID); Q_UNUSED(path); return false; }
    virtual bool setWidgetDisableState(int widgetID, bool disabled)
        { Q_UNUSED(widgetID); Q_UNUSED(disabled); return false; }

    // Page rename
    virtual bool renamePage(int pageIndex, const QString &name)
        { Q_UNUSED(pageIndex); Q_UNUSED(name); return false; }

    // Page delete. Refuses to remove the last remaining page.
    virtual bool deletePage(int pageIndex)
        { Q_UNUSED(pageIndex); return false; }

    // Slider widget style (slider/knob)
    virtual bool setSliderWidgetStyle(int widgetID, const QString &style)
        { Q_UNUSED(widgetID); Q_UNUSED(style); return false; }
    virtual bool setSliderCatchValues(int widgetID, bool enable)
        { Q_UNUSED(widgetID); Q_UNUSED(enable); return false; }

    // ─── Layout analysis types (pure value types) ───────────────────

    /** Lightweight snapshot of a widget tree — no Qt object pointers. */
    struct WidgetSnapshot
    {
        int id = -1;
        int parentID = -1;
        int type = 0;               // VCWidget::WidgetType (or 0 for unknown)
        bool showHeader = true;     // frame header visible (affects child y offset)
        QRect geometry;
        QList<WidgetSnapshot> children;
    };

    /** Describes one pair of overlapping sibling widgets. */
    struct OverlapInfo
    {
        int widgetA;
        int widgetB;
        QRect intersection;
    };

    /** Options controlling reflow behaviour. */
    struct ReflowOptions
    {
        int columns = 0;            // 0 = auto-compute from parent width
        int pad = 5;
        int headerHeight = 40;
        int framePad = 10;          // vertical gap between top-level frames
        int defaultButtonWidth = 100;
        int defaultButtonHeight = 60;
        int defaultSliderWidth = 60;
        int defaultSliderHeight = 200;
        int gridSize = 0;           // snap-to-grid size (0 = disabled)
        int overlapTolerance = 0;   // 0 = auto-compute from pad/gridSize
    };

    /** The result of a layout computation: proposed geometry changes + detected overlaps. */
    struct LayoutPlan
    {
        QMap<int, QRect> geometries;     // widgetID → new geometry
        QList<OverlapInfo> overlaps;     // overlaps detected after reflow
    };

    // ─── Pure layout functions (static, no side effects) ────────────

    /** Round a rectangle's position and size to the nearest grid multiple. No-op if g <= 0. */
    static QRect snapRectToGrid(const QRect &r, int g)
    {
        if (g <= 0) return r;
        auto snap = [g](int v) { return ((v + g / 2) / g) * g; };
        return QRect(snap(r.x()), snap(r.y()),
                     qMax(snap(r.width()), g), qMax(snap(r.height()), g));
    }

    /** Detect overlapping widgets among a list of siblings. O(n²). */
    static QList<OverlapInfo> detectOverlaps(const QList<WidgetSnapshot> &siblings)
    {
        QList<OverlapInfo> result;
        for (int i = 0; i < siblings.size(); ++i)
        {
            for (int j = i + 1; j < siblings.size(); ++j)
            {
                QRect inter = siblings[i].geometry.intersected(siblings[j].geometry);
                if (!inter.isEmpty())
                    result.append({siblings[i].id, siblings[j].id, inter});
            }
        }
        return result;
    }

    /**
     * Reflow children within a container snapshot (mutates snapshot in-place).
     * Groups children by type: buttons → sliders → nested frames → others,
     * then lays each group out using computeFlowPosition.
     * Recurses into nested frames first (bottom-up) to determine their height.
     * Returns the required height of the container.
     */
    static int reflowChildren(WidgetSnapshot &container, const ReflowOptions &opts)
    {
        int hdrH = container.showHeader ? opts.headerHeight : 0;

        const bool invalidOptions = opts.columns < 0 || opts.pad < 0 || opts.framePad < 0 ||
                                    opts.defaultButtonWidth <= 0 || opts.defaultButtonHeight <= 0 ||
                                    opts.defaultSliderWidth <= 0 || opts.defaultSliderHeight <= 0 ||
                                    qint64(opts.defaultButtonWidth) + opts.pad >
                                        std::numeric_limits<int>::max() ||
                                    qint64(opts.defaultSliderWidth) + opts.pad >
                                        std::numeric_limits<int>::max();
        if (invalidOptions)
            return container.geometry.height();

        if (container.children.isEmpty())
            return hdrH + opts.pad;

        // Classify children by type, preserving order within each group
        // Sort by x-position so reflow respects the intended left-to-right order
        QList<WidgetSnapshot *> buttons, sliders, frames, others;
        for (int i = 0; i < container.children.size(); ++i)
        {
            WidgetSnapshot &c = container.children[i];
            switch (c.type)
            {
                case 1: // ButtonWidget
                    buttons.append(&c); break;
                case 2: // SliderWidget
                    sliders.append(&c); break;
                case 4: // FrameWidget
                case 5: // SoloFrameWidget
                    frames.append(&c); break;
                default:
                    others.append(&c); break;
            }
        }

        // Sort buttons and sliders by x then y so reflow preserves visual order
        auto byPosition = [](const WidgetSnapshot *a, const WidgetSnapshot *b) {
            if (a->geometry.y() != b->geometry.y())
                return a->geometry.y() < b->geometry.y();
            return a->geometry.x() < b->geometry.x();
        };
        std::sort(buttons.begin(), buttons.end(), byPosition);
        std::sort(sliders.begin(), sliders.end(), byPosition);

        int parentWidth = container.geometry.width();
        int y = hdrH + opts.pad;  // gap between header and first content
        int g = opts.gridSize;

        // Buttons in flow grid
        if (!buttons.isEmpty())
        {
            int cols = opts.columns > 0 ? opts.columns
                : qMax(1, (parentWidth - opts.pad) / (opts.defaultButtonWidth + opts.pad));
            for (int i = 0; i < buttons.size(); ++i)
            {
                QRect pos = computeFlowPosition(parentWidth, y, i,
                    opts.defaultButtonWidth, opts.defaultButtonHeight, cols, opts.pad);
                buttons[i]->geometry = snapRectToGrid(pos, g);
            }
            int rows = (buttons.size() + cols - 1) / cols;
            y += rows * (opts.defaultButtonHeight + opts.pad);
        }

        // Sliders in flow grid
        if (!sliders.isEmpty())
        {
            int cols = opts.columns > 0 ? opts.columns
                : qMax(1, (parentWidth - opts.pad) / (opts.defaultSliderWidth + opts.pad));
            for (int i = 0; i < sliders.size(); ++i)
            {
                QRect pos = computeFlowPosition(parentWidth, y, i,
                    opts.defaultSliderWidth, opts.defaultSliderHeight, cols, opts.pad);
                sliders[i]->geometry = snapRectToGrid(pos, g);
            }
            int rows = (sliders.size() + cols - 1) / cols;
            y += rows * (opts.defaultSliderHeight + opts.pad);
        }

        // Nested frames — recurse first to determine height
        for (WidgetSnapshot *f : frames)
        {
            int nestedHeight = reflowChildren(*f, opts);
            f->geometry = snapRectToGrid(QRect(opts.pad, y, parentWidth - 2 * opts.pad, nestedHeight), g);
            y += f->geometry.height() + opts.framePad;
        }

        // Other widgets — stack vertically
        for (WidgetSnapshot *o : others)
        {
            o->geometry = snapRectToGrid(QRect(opts.pad, y, parentWidth - 2 * opts.pad, o->geometry.height()), g);
            y += o->geometry.height() + opts.pad;
        }

        return y;
    }

    /**
     * Reflow an entire page: auto-detects column groupings from x-positions,
     * then stacks frames vertically within each column independently.
     * Preserves multi-column layouts (e.g. main content + sidebar).
     * Returns a LayoutPlan with all proposed geometry changes.
     */
    static LayoutPlan reflowPage(WidgetSnapshot &page, const ReflowOptions &opts)
    {
        LayoutPlan plan;

        // --- Step 1: Cluster children into columns by x-overlap ---
        struct Column {
            int x;                              // left edge
            int right;                          // right edge
            QList<WidgetSnapshot *> children;
        };
        QList<Column> columns;

        // Sort children indices by x position for stable clustering
        QList<int> sortedIdx;
        for (int i = 0; i < page.children.size(); ++i)
            sortedIdx.append(i);
        std::sort(sortedIdx.begin(), sortedIdx.end(), [&](int a, int b) {
            return page.children[a].geometry.x() < page.children[b].geometry.x();
        });

        const int tol = (opts.overlapTolerance > 0) ? opts.overlapTolerance
            : qMax(qMax(opts.pad * 2, opts.gridSize * 2), 10);

        for (int idx : sortedIdx)
        {
            WidgetSnapshot &child = page.children[idx];
            const int cx = child.geometry.x();
            const int cr = cx + child.geometry.width();

            int bestCol = -1;
            int bestOverlap = tol - 1;  // must exceed threshold

            for (int i = 0; i < columns.size(); ++i)
            {
                const auto &col = columns[i];
                const int overlap = qMin(cr, col.right) - qMax(cx, col.x);
                if (overlap > bestOverlap)
                {
                    bestOverlap = overlap;
                    bestCol = i;
                }
            }

            if (bestCol >= 0)
            {
                columns[bestCol].children.append(&child);
                columns[bestCol].x     = qMin(columns[bestCol].x, cx);
                columns[bestCol].right = qMax(columns[bestCol].right, cr);
            }
            else
            {
                columns.append({cx, cr, {&child}});
            }
        }

        // Sort columns left-to-right
        std::sort(columns.begin(), columns.end(), [](const Column &a, const Column &b) {
            return a.x < b.x;
        });

        // --- Step 2: Reflow within each column independently ---
        int maxColumnBottom = 0;
        int g = opts.gridSize;

        for (auto &col : columns)
        {
            // Sort children within column by original y position
            std::sort(col.children.begin(), col.children.end(),
                [](const WidgetSnapshot *a, const WidgetSnapshot *b) {
                    return a->geometry.y() < b->geometry.y();
                });

            int colWidth = col.right - col.x;
            int y = opts.pad;

            for (WidgetSnapshot *child : col.children)
            {
                bool isFrame = (child->type == 4 || child->type == 5);

                if (isFrame)
                {
                    int requiredHeight = reflowChildren(*child, opts);
                    child->geometry = snapRectToGrid(QRect(col.x, y, colWidth, requiredHeight), g);
                    y += child->geometry.height() + opts.framePad;
                }
                else
                {
                    child->geometry = snapRectToGrid(QRect(col.x, y, child->geometry.width(), child->geometry.height()), g);
                    y += child->geometry.height() + opts.pad;
                }
            }

            maxColumnBottom = qMax(maxColumnBottom, y);
        }

        // --- Step 3: Grow page height if tallest column overflows ---
        int requiredPageHeight = maxColumnBottom + opts.pad;
        if (requiredPageHeight > page.geometry.height())
        {
            page.geometry.setHeight(requiredPageHeight);
            plan.geometries.insert(page.id, page.geometry);
        }

        // Collect all changed geometries (recursive)
        collectGeometries(page, plan);

        // Detect overlaps at each level
        plan.overlaps = detectOverlaps(page.children);

        return plan;
    }

    /** Helper: recursively collect widget geometries from a snapshot tree into a LayoutPlan. */
    static void collectGeometries(const WidgetSnapshot &node, LayoutPlan &plan)
    {
        for (const WidgetSnapshot &child : node.children)
        {
            plan.geometries.insert(child.id, child.geometry);
            collectGeometries(child, plan);
        }
    }

    // ─── Virtual snapshot / apply (override in UI-specific bridge) ───

    virtual WidgetSnapshot snapshotFrame(int frameID) const
        { Q_UNUSED(frameID); return WidgetSnapshot(); }
    virtual WidgetSnapshot snapshotPage(int pageIndex) const
        { Q_UNUSED(pageIndex); return WidgetSnapshot(); }
    virtual void applyLayoutPlan(const LayoutPlan &plan, bool skipSnap = false)
        { Q_UNUSED(plan); Q_UNUSED(skipSnap); }
    virtual QString applyLayoutPlanChecked(const LayoutPlan &plan, bool skipSnap = false)
        { Q_UNUSED(plan); Q_UNUSED(skipSnap); return QStringLiteral("Layout application is not supported by this bridge"); }

    struct LayoutEditResult
    {
        QMap<int, QRectF> geometries;
        QString error;
        bool applied = false;
    };
    virtual LayoutEditResult alignLayout(int frameID, int pageIndex, int columns,
                                         int padding, bool dryRun)
    {
        Q_UNUSED(frameID); Q_UNUSED(pageIndex); Q_UNUSED(columns);
        Q_UNUSED(padding); Q_UNUSED(dryRun);
        LayoutEditResult result;
        result.error = QStringLiteral("Ordered alignment is not supported by this bridge");
        return result;
    }

    // Frame grid layout accessors. Implementations should locate the frame by id
    // and cast to VCFrame. Return false / empty result when the widget is not a frame.
    struct FrameGridLayout
    {
        bool found = false;
        QString layoutMode;   // "free" / "grid"
        int columns = 12;
        int rowHeight = 0;
        bool compact = true;
    };
    virtual bool setFrameGridLayout(int frameID, const QString &mode,
                                     int columns, int rowHeight, bool compact)
    { Q_UNUSED(frameID); Q_UNUSED(mode); Q_UNUSED(columns);
      Q_UNUSED(rowHeight); Q_UNUSED(compact); return false; }
    virtual FrameGridLayout getFrameGridLayout(int frameID) const
    { Q_UNUSED(frameID); return FrameGridLayout(); }
};

#endif // VCBRIDGE_H
