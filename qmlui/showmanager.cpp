/*
  Q Light Controller Plus
  showmanager.cpp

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

#include <QQmlContext>
#include <QtMath>
#include <QVector>
#include <algorithm>

#include "waveformimageprovider.h"
#include "showmanager.h"
#include "audio.h"
#include "sequence.h"
#include "showcommandrecorder.h"
#include "showclipeditor.h"
#include "songdirector.h"
#include "songsections.h"
#include "tardis.h"
#include "chaser.h"
#include "scene.h"
#include "track.h"
#include "show.h"
#include "showrunner.h"
#include "doc.h"
#include "app.h"

ShowManager::ShowManager(QQuickView *view, Doc *doc, QObject *parent)
    : PreviewContext(view, doc, "SHOWMGR", parent)
    , m_cursorMovedDuringPause(false)
    , m_isPlaying(false)
    , m_isPaused(false)
    , m_currentShow(nullptr)
    , m_stretchFunctions(false)
    , m_gridEnabled(true)
    , m_snapGuideX(-1.0)
    , m_timeScale(5.0)
    , m_timeScaleTime(5.0)
    , m_timeScaleBeats(1.0)
    , m_currentTime(0)
    , m_selectedTrackId(-1)
    , m_itemsColor(Qt::gray)
    , m_multipleSelection(false)
{
    view->rootContext()->setContextProperty("showManager", this);
    qmlRegisterUncreatableType<Show>("org.qlcplus.classes", 1, 0, "Show", "Can't create a Show");
    qmlRegisterType<Track>("org.qlcplus.classes", 1, 0, "Track");
    qmlRegisterUncreatableType<ShowFunction>("org.qlcplus.classes", 1, 0, "ShowFunction", "Can't create a ShowFunction");

    /* Create and register a Waveform image provider */
    m_waveformProvider = new WaveformImageProvider(doc);
    view->engine()->addImageProvider(QLatin1String("waveform"), m_waveformProvider);
    view->rootContext()->setContextProperty("waveformProvider", m_waveformProvider);

    /* Relay Function changes to the UI, so Show Items can update
       their preview lines when the referenced Function is edited */
    connect(m_doc, SIGNAL(functionChanged(quint32)),
            this, SIGNAL(functionChanged(quint32)));
    // the shown Show can be deleted elsewhere, e.g. in the Function Manager
    connect(m_doc, &Doc::functionRemoved, this, [this](quint32 id)
    {
        if (m_currentShow != nullptr && m_currentShow->id() == id)
            selectShow(Function::invalidId());
    });

    new ShowClipEditor(view, doc, this);

    setContextResource("qrc:/ShowManager.qml");
    setContextTitle(tr("Show Manager"));
}

void ShowManager::initialize()
{
    App *app = qobject_cast<App *>(m_view);
    m_tickSize = app->pixelDensity() * 18;

    if (m_waveformProvider)
        m_waveformProvider->setPixelDensity(app->pixelDensity());

    siComponent = new QQmlComponent(m_view->engine(), QUrl("qrc:/ShowItem.qml"));
    if (siComponent->isError())
        qDebug() << siComponent->errors();
}

int ShowManager::currentShowID() const
{
    if (m_currentShow == nullptr)
        return Function::invalidId();

    return m_currentShow->id();
}

Show *ShowManager::currentShow() const
{
    return m_currentShow;
}

bool ShowManager::isEditing() const
{
    return m_currentShow == nullptr ? false : true;
}

bool ShowManager::readOnly() const
{
    return m_readOnly;
}

void ShowManager::setReadOnly(bool readOnly)
{
    if (m_readOnly == readOnly)
        return;

    m_readOnly = readOnly;
    emit readOnlyChanged();
}

void ShowManager::setCurrentShowID(int currentShowID)
{
    if (m_readOnly)
        return;
    // a bound take keeps its Show until an automatic source moves it
    ShowCommandRecorder *recorder = ShowCommandRecorder::instance();
    if (recorder != nullptr && recorder->selectionAllowed(quint32(currentShowID)) == false)
        return;
    selectShow(currentShowID);
}

void ShowManager::setPerformShowID(int currentShowID)
{
    selectShow(currentShowID);
}

void ShowManager::selectShow(int currentShowID)
{
    if (m_currentShow != nullptr)
    {
        if (m_currentShow->id() == (quint32)currentShowID)
        {
            setPlaybackState(m_currentShow->isRunning(), m_currentShow->isPaused());
            if (m_currentShow->syncSource() == ShowRunner::External)
                slotTimeChanged(m_currentShow->externalElapsedTime());
            return;
        }
        disconnect(m_currentShow, SIGNAL(timeChanged(quint32)), this, SLOT(slotTimeChanged(quint32)));
        disconnect(m_currentShow, &Show::externalElapsedTimeChanged,
                   this, &ShowManager::slotExternalTimeChanged);
        disconnect(m_currentShow, SIGNAL(showFinished()), this, SLOT(slotShowFinished()));
        disconnect(m_currentShow, SIGNAL(running(quint32)), this, SLOT(slotShowStarted()));
        disconnect(m_currentShow, SIGNAL(stopped(quint32)), this, SLOT(slotShowStopped()));
        disconnect(m_currentShow, &Show::commandWorkDrained, this, &ShowManager::slotCommandWorkDrained);
    }

    m_currentShow = qobject_cast<Show*>(m_doc->function(currentShowID));
    m_cursorMovedDuringPause = false;
    if (m_currentShow != nullptr && m_currentShow->syncSource() == ShowRunner::External)
        slotTimeChanged(m_currentShow->externalElapsedTime());
    emit currentShowIDChanged(currentShowID);
    emit isEditingChanged();

    if (m_currentShow != nullptr)
    {
        connect(m_currentShow, SIGNAL(timeChanged(quint32)), this, SLOT(slotTimeChanged(quint32)));
        connect(m_currentShow, &Show::externalElapsedTimeChanged,
                this, &ShowManager::slotExternalTimeChanged);
        connect(m_currentShow, SIGNAL(showFinished()), this, SLOT(slotShowFinished()));
        // playback may be started externally (VDJ Perform mode): track it
        connect(m_currentShow, SIGNAL(running(quint32)), this, SLOT(slotShowStarted()));
        connect(m_currentShow, SIGNAL(stopped(quint32)), this, SLOT(slotShowStopped()));
        connect(m_currentShow, &Show::commandWorkDrained, this, &ShowManager::slotCommandWorkDrained);
        emit showDurationChanged(m_currentShow->totalDuration());
        emit showNameChanged(m_currentShow->name());
        emit bpmNumberChanged(m_currentShow->timeDivisionBPM());
    }
    else
    {
        emit showDurationChanged(0);
        emit showNameChanged("");
        emit bpmNumberChanged(0);
    }

    /* Emit time/beat change in case the new Show differs */
    emit beatsDivisionChanged(beatsDivision());
    emit timeDivisionChanged(timeDivision());
    m_timeScale = 0.0; // force setTimeScale() to recompute and notify
    setTimeScale(timeBasedDivision() ? m_timeScaleTime : m_timeScaleBeats);

    emit tracksChanged();
    updateVdjGrid();
    setPlaybackState(m_currentShow != nullptr ? m_currentShow->isRunning() : false,
                     m_currentShow != nullptr ? m_currentShow->isPaused() : false);
}

QString ShowManager::showName() const
{
    if (m_currentShow == nullptr)
        return QString();

    return m_currentShow->name();
}

void ShowManager::setShowName(QString showName)
{
    if (m_readOnly)
        return;

    if (m_currentShow == nullptr || m_currentShow->name() == showName)
        return;

    Tardis::instance()->enqueueAction(Tardis::FunctionSetName, m_currentShow->id(), m_currentShow->name(), showName);

    m_currentShow->setName(showName);
    emit showNameChanged(showName);
}

bool ShowManager::stretchFunctions() const
{
    return m_stretchFunctions;
}

void ShowManager::setStretchFunctions(bool stretchFunctions)
{
    if (m_stretchFunctions == stretchFunctions)
        return;

    m_stretchFunctions = stretchFunctions;
    emit stretchFunctionsChanged(stretchFunctions);
}

bool ShowManager::gridEnabled() const
{
    return m_gridEnabled;
}

void ShowManager::setGridEnabled(bool gridEnabled)
{
    if (m_gridEnabled == gridEnabled)
        return;

    m_gridEnabled = gridEnabled;
    emit gridEnabledChanged(m_gridEnabled);
}

double ShowManager::snapGuideX() const
{
    return m_snapGuideX;
}

void ShowManager::setSnapGuideX(double snapGuideX)
{
    if (qFuzzyCompare(m_snapGuideX, snapGuideX))
        return;

    m_snapGuideX = snapGuideX;
    emit snapGuideXChanged();
}

QVariantList ShowManager::getSnapEdges(quint32 excludeFuncId,
                                       double viewportLeft, double viewportRight) const
{
    QVariantList edges;

    if (m_currentShow == nullptr)
        return edges;

    int beatsDivision = m_currentShow->beatsDivision();

    for (Track *track : m_currentShow->tracks())
    {
        for (ShowFunction *sf : track->showFunctions())
        {
            if (sf->functionID() == excludeFuncId)
                continue;

            double startX, endX;
            const double scale = itemUnitsPerTimelineUnit(sf);
            if (scale <= 0)
                continue;
            const double startTime = sf->startTime() / scale;
            const double endTime = (double(sf->startTime()) + sf->duration()) / scale;

            if (Show::isTimeBasedDivision(timeDivision()))
            {
                startX = (startTime * m_tickSize) / (m_timeScale * 1000.0);
                endX = ((double)endTime * m_tickSize) / (m_timeScale * 1000.0);
            }
            else
            {
                startX = (m_tickSize / beatsDivision) * (startTime / 1000.0);
                endX = (m_tickSize / beatsDivision) * ((double)endTime / 1000.0);
            }

            // filter: skip items entirely outside the visible viewport
            if (viewportLeft >= 0 && viewportRight >= 0)
            {
                if (endX < viewportLeft || startX > viewportRight)
                    continue;
            }

            edges.append(startX);
            edges.append(endX);
        }
    }

    return edges;
}

/*********************************************************************
 * Time
 ********************************************************************/

Show::TimeDivision ShowManager::timeDivision() const
{
    if (m_currentShow == nullptr)
        return Show::Time;

    return m_currentShow->timeDivisionType();
}

bool ShowManager::hasBeatBasedItems() const
{
    if (m_currentShow == nullptr)
        return false;

    foreach (Track *track, m_currentShow->tracks())
    {
        foreach (ShowFunction *sf, track->showFunctions())
        {
            Function *func = m_doc->function(sf->functionID());
            if (func != nullptr && func->tempoType() == Function::Beats)
                return true;
        }
    }

    return false;
}

double ShowManager::itemUnitsPerTimelineUnit(ShowFunction *sf) const
{
    Function *func = sf ? m_doc->function(sf->functionID()) : nullptr;
    if (!func)
        return 0;
    const bool itemBeats = func->tempoType() == Function::Beats;
    if (itemBeats == !timeBasedDivision())
        return 1;
    if (bpmNumber() <= 0)
        return 0;
    return itemBeats ? bpmNumber() / 60.0 : 60.0 / bpmNumber();
}

void ShowManager::setTimeDivision(Show::TimeDivision division)
{
    if (m_readOnly)
        return;

    if (m_currentShow == nullptr)
        return;

    Show::TimeDivision current = m_currentShow->timeDivisionType();
    if (division == current)
        return;
    if (!Show::isTimeBasedDivision(division) && bpmNumber() <= 0)
        return;

    Tardis::instance()->enqueueAction(Tardis::ShowManagerSetTimeDivision, m_currentShow->id(),
                                      int(m_currentShow->timeDivisionType()), int(division));

    /* A beat tempo Function's items are always positioned in "beats as ms"
       (1000 units per beat) regardless of the Show's own timeline
       division, and are not affected by this switch. However, since they
       can be freely dragged/resized in pixels while the Show is showing a
       Time-based ruler, they may end up sitting at an arbitrary fractional
       beat position instead of on a beat. When the user switches to a BPM
       ruler, tidy those up by snapping them to the nearest whole beat (the
       user is warned about this beforehand, see hasBeatBasedItems()) */
    if (!Show::isTimeBasedDivision(division) && Show::isTimeBasedDivision(current))
    {
        foreach (Track *track, m_currentShow->tracks())
        {
            foreach (ShowFunction *sf, track->showFunctions())
            {
                Function *func = m_doc->function(sf->functionID());
                if (func == nullptr || func->tempoType() != Function::Beats)
                    continue;

                quint32 startBeats = qRound((double)sf->startTime() / 1000.0);
                quint32 durationBeats = qRound((double)sf->duration() / 1000.0);
                if (durationBeats == 0)
                    durationBeats = 1;

                Tardis::instance()->enqueueAction(Tardis::ShowManagerItemSetStartTime,
                                                   sf->id(), sf->startTime(), startBeats * 1000);
                Tardis::instance()->enqueueAction(Tardis::ShowManagerItemSetDuration,
                                                   sf->id(), sf->duration(), durationBeats * 1000);
                sf->setStartTime(startBeats * 1000);
                sf->setDuration(durationBeats * 1000);
            }
        }
    }

    // remember the zoom level of the mode we are leaving so switching back restores it
    if (Show::isTimeBasedDivision(current))
        m_timeScaleTime = m_timeScale;
    else
        m_timeScaleBeats = m_timeScale;

    // switch the division first so setTimeScale recomputes tickSize for the new mode
    m_currentShow->setTimeDivisionType(division);
    m_currentShow->setTempoType(Show::isTimeBasedDivision(division) ? Function::Time : Function::Beats);

    // Publish the new beat divider before setTimeScale triggers geometry updates.
    emit beatsDivisionChanged(m_currentShow->beatsDivision());

    // invalidate m_timeScale so setTimeScale always recomputes tickSize,
    // even when the restored zoom equals the current value
    m_timeScale = -1.0f;
    setTimeScale(Show::isTimeBasedDivision(division) ? m_timeScaleTime : m_timeScaleBeats);

    updateVdjGrid();

    emit timeDivisionChanged(division);
    m_doc->setModified();
}

int ShowManager::beatsDivision() const
{
    if (m_currentShow == nullptr)
        return 0;

    return m_currentShow->beatsDivision();
}

int ShowManager::bpmNumber() const
{
    if (m_currentShow == nullptr)
        return 0;

    return m_currentShow->timeDivisionBPM();
}

void ShowManager::setBpmNumber(int bpmNumber)
{
    if (m_readOnly)
        return;

    if (m_currentShow == nullptr)
        return;

    if (bpmNumber < 0)
        bpmNumber = 0;

    if (m_currentShow->timeDivisionBPM() == bpmNumber)
        return;

    m_currentShow->setTimeDivisionBPM(bpmNumber);
    m_doc->setModified();
    emit bpmNumberChanged(bpmNumber);

    // a beat grid cannot be drawn without a tempo: fall back to Time markers.
    // VDJBeat is exempt: its grid comes from the VirtualDJ database, not the BPM.
    if (bpmNumber <= 0 && !Show::isTimeBasedDivision(timeDivision()))
        setTimeDivision(Show::Time);
}

bool ShowManager::timeBasedDivision() const
{
    return Show::isTimeBasedDivision(timeDivision());
}

bool ShowManager::vdjGridValid() const
{
    return m_vdjGrid.valid;
}

double ShowManager::vdjBeatPeriodMs() const
{
    return m_vdjGrid.beatPeriodMs;
}

double ShowManager::vdjGridAnchorMs() const
{
    return m_vdjGrid.anchorMs;
}

QVariantList ShowManager::vdjPois() const
{
    QVariantList list;
    for (const VdjDatabaseReader::Poi &poi : m_vdjGrid.pois)
    {
        QVariantMap map;
        map.insert(QStringLiteral("name"), poi.name);
        map.insert(QStringLiteral("timeMs"), poi.posMs);
        map.insert(QStringLiteral("type"), poi.type);
        map.insert(QStringLiteral("num"), poi.num);
        map.insert(QStringLiteral("color"), poi.color);
        list.append(map);
    }
    return list;
}

QVariantList ShowManager::analysisSections() const
{
    return m_analysisSections;
}

void ShowManager::refreshAnalysisSections()
{
    updateVdjGrid();
}

void ShowManager::setSongDirector(SongDirector *director)
{
    m_songDirector = director;
    // new, moved or re-marked blocks of the open Show are drawn again
    connect(director, &SongDirector::blocksChanged, this, [this](quint32 showId) {
        if (m_currentShow != nullptr && m_currentShow->id() == showId)
        {
            updateVdjGrid();
            refreshView();
        }
    });
    // section edits redraw the section band
    connect(director, &SongDirector::sectionsChanged, this, [this](quint32 showId) {
        if (m_currentShow != nullptr && m_currentShow->id() == showId)
            updateVdjGrid();
    });
    // a block the director removes leaves the selection, the clipboard and the view first
    connect(director, &SongDirector::blockRemoving, this, [this](quint32 showId, ShowFunction *item) {
        if (m_currentShow != nullptr && m_currentShow->id() == showId)
            deleteShowItem(item);
    });
}

void ShowManager::setAnalysisDir(const QString &dir)
{
    m_analysisReader = EdmAnalysisReader(dir);
    updateVdjGrid();
}

QString ShowManager::editSongSection(const QString &action, int section, int timeMs, const QString &label)
{
    if (m_readOnly)
        return tr("the Show Manager is read-only");
    if (m_songDirector == nullptr || m_currentShow == nullptr)
        return tr("no Show open");
    SectionAction a;
    if (sectionActionType(action, &a.type) == false)
        return tr("unknown section action '%1'").arg(action);
    a.section = section;
    a.timeMs = timeMs;
    a.label = label;
    QString error;
    m_songDirector->editSections(m_currentShow, a, m_analysisReader, &error);
    return error;
}

double ShowManager::snapSongTime(double timeMs, double afterMs, double beforeMs)
{
    const ShowFunction *clip = m_currentShow ? EdmAnalysisReader::firstAudioClip(m_doc, m_currentShow) : nullptr;
    if (clip == nullptr)
        return -1;
    const EdmAnalysis analysis = m_analysisReader.analysis(EdmAnalysisReader::firstAudioFile(m_doc, m_currentShow));
    const double bar = analysis.grid.barMs;
    if (analysis.valid == false || bar <= 0)
        return -1;
    const double offset = EdmAudioClip(m_doc, clip).offset;
    double at = snapToBar(analysis.grid, timeMs - offset) + offset;
    // step a bar at a time back between the bounds, as the edit's own snap would land
    while (at <= afterMs && at + bar < beforeMs)
        at += bar;
    while (at >= beforeMs && at - bar > afterMs)
        at -= bar;
    return at > afterMs && at < beforeMs ? at : -1;
}

bool ShowManager::hasSongBlocks() const
{
    return m_songDirector != nullptr && m_songDirector->track(m_currentShow) != nullptr;
}

bool ShowManager::createSongBlocks()
{
    if (m_readOnly || m_songDirector == nullptr || m_currentShow == nullptr)
        return false;
    if (m_songDirector->createBlocks(m_currentShow, m_analysisReader) == false)
        return false;
    refreshView();
    return true;
}

bool ShowManager::dropOnSongBlock(int trackIdx, int startTime, const QVariantList &idsList)
{
    if (m_readOnly || m_songDirector == nullptr || m_currentShow == nullptr || startTime < 0
        || timeBasedDivision() == false || trackIdx < 0 || trackIdx >= m_currentShow->tracks().count())
        return false;
    QList<quint32> ids;
    for (const QVariant &id : idsList)
        ids << id.toUInt();
    return m_songDirector->dropOnBlock(m_currentShow, m_currentShow->tracks().at(trackIdx), quint32(startTime), ids);
}

// a song whose analysis is gone has no sections: its track and blocks are ordinary content
bool ShowManager::isSongDirectorTrack(const Track *track) const
{
    return track != nullptr && m_songDirector != nullptr && m_currentShow != nullptr
           && m_analysisSections.isEmpty() == false && m_songDirector->track(m_currentShow) == track;
}

bool ShowManager::isSongBlockItem(const ShowFunction *sf) const
{
    if (sf == nullptr || m_songDirector == nullptr || m_currentShow == nullptr || m_analysisSections.isEmpty())
        return false;
    const Track *track = m_songDirector->track(m_currentShow);
    return track != nullptr && track->showFunctions().contains(const_cast<ShowFunction *>(sf));
}

bool ShowManager::isSongBlockFunction(quint32 functionId) const
{
    if (m_songDirector == nullptr)
        return false;
    for (Function *f : m_doc->functionsByType(Function::ShowType))
    {
        Show *show = qobject_cast<Show *>(f);
        for (const SongDirectorBlock &block : m_songDirector->blocks(show))
            if (block.functionId == functionId)
                return m_songDirector->sections(show).isEmpty() == false;
    }
    return false;
}

bool ShowManager::isTimeFixed(const ShowFunction *sf) const
{
    return sf != nullptr && (sf->isLocked() || isSongBlockItem(sf));
}

QVariantMap ShowManager::songBlockMark(quint32 functionId) const
{
    if (m_songDirector == nullptr || m_currentShow == nullptr)
        return QVariantMap();
    for (const SongDirectorBlock &block : m_songDirector->blocks(m_currentShow))
    {
        if (block.functionId != functionId)
            continue;
        return QVariantMap{{QStringLiteral("unsure"), block.generated.unsure},
                           {QStringLiteral("confidence"), block.generated.confidence},
                           {QStringLiteral("label"), block.generated.label}};
    }
    return QVariantMap();
}

void ShowManager::updateVdjGrid()
{
    VdjDatabaseReader::SongGrid grid;

    if (m_currentShow != nullptr && m_currentShow->timeDivisionType() == Show::VDJBeat)
    {
        // find the first Audio function on the timeline: its source file
        // is the key into the VirtualDJ database
        for (Track *track : m_currentShow->tracks())
        {
            for (ShowFunction *sf : track->showFunctions())
            {
                Function *func = m_doc->function(sf->functionID());
                if (func == nullptr || func->type() != Function::AudioType)
                    continue;

                Audio *audio = qobject_cast<Audio *>(func);
                if (audio == nullptr)
                    continue;

                grid = m_vdjReader.lookup(audio->getSourceFileName());
                if (grid.valid == false)
                    qDebug() << "[ShowManager] no VDJ grid data for"
                             << audio->getSourceFileName();
                break;
            }
            if (grid.valid)
                break;
        }
    }

    m_vdjGrid = grid;
    if (m_songDirector != nullptr)
    {
        m_analysisSections.clear();
        for (const SongSection &s : m_songDirector->sections(m_currentShow, m_analysisReader))
            m_analysisSections.append(QVariantMap{{QStringLiteral("label"), s.label}, {QStringLiteral("startMs"), s.startMs},
                                                  {QStringLiteral("endMs"), s.endMs}, {QStringLiteral("confidence"), s.confidence},
                                                  {QStringLiteral("labelConfidence"), s.labelConfidence},
                                                  {QStringLiteral("edited"), s.edited}});
    }
    else
        m_analysisSections = m_analysisReader.showSections(m_doc, m_currentShow);
    emit vdjGridChanged();
}

float ShowManager::timeScale() const
{
    return m_timeScale;
}

void ShowManager::setTimeScale(float timeScale)
{
    if (m_timeScale == timeScale)
        return;

    m_timeScale = timeScale;
    float tickScale = Show::isTimeBasedDivision(timeDivision()) ? 1.0 : timeScale;

    if (m_detached)
    {
        m_tickSize = pixelDensity() * (18 * tickScale);
    }
    else
    {
        // the shown Show can go while the application is being destroyed
        App *app = qobject_cast<App *>(m_view);
        m_tickSize = (app != nullptr ? app->pixelDensity() : pixelDensity()) * (18 * tickScale);
    }

    emit tickSizeChanged(m_tickSize);
    emit timeScaleChanged(timeScale);
}

float ShowManager::tickSize() const
{
    return m_tickSize;
}

int ShowManager::currentTime() const
{
    return m_currentTime;
}

void ShowManager::setCurrentTime(int currentTime)
{
    if (m_currentTime == currentTime)
        return;

    if (m_currentShow != nullptr && m_currentShow->isPaused())
        m_cursorMovedDuringPause = true;

    m_currentTime = currentTime;

    // a stopped or paused cursor is where accepted input happens, without any
    // seek; a running or externally driven clock stays authoritative
    ShowCommandRecorder *recorder = ShowCommandRecorder::instance();
    if (recorder != nullptr && m_currentShow != nullptr && m_currentShow->syncSource() == ShowRunner::Autonomous &&
        (m_currentShow->isRunning() == false || m_currentShow->isPaused()))
        recorder->setHostCursor(m_currentShow->id(), quint32(qMax(0, currentTime)));

    emit currentTimeChanged(currentTime);
}

void ShowManager::requestSeek(int currentTime)
{
    if (m_readOnly || m_currentShow == nullptr)
        return;

    currentTime = qMax(0, currentTime);
    setCurrentTime(currentTime);
    if (m_currentShow->isRunning() && !m_currentShow->isPaused())
        m_currentShow->requestSeek(quint32(currentTime));
}

/*********************************************************************
 * Tracks
 ********************************************************************/

QVariant ShowManager::tracks() const
{
    if (m_currentShow)
        return QVariant::fromValue(m_currentShow->tracks());

    return QVariant();
}

int ShowManager::selectedTrackId() const
{
    return m_selectedTrackId;
}

void ShowManager::setSelectedTrackId(int id)
{
    if (m_selectedTrackId == id)
        return;

    m_selectedTrackId = id;
    emit selectedTrackIdChanged(id);
    emit itemClicked(App::TrackDragItem);
}

void ShowManager::setTrackSolo(int trackId, bool solo)
{
    if (m_readOnly)
        return;

    if (m_currentShow == nullptr || m_currentShow->track(trackId) == nullptr)
        return;

    for (Track *track : m_currentShow->tracks())
        setTrackMute(track->id(), int(track->id()) == trackId ? false : solo);
}

void ShowManager::setTrackMute(int trackId, bool mute)
{
    if (m_readOnly)
        return;

    Track *track = m_currentShow ? m_currentShow->track(trackId) : nullptr;

    if (track == nullptr || track->isMute() == mute)
        return;

    Tardis::instance()->enqueueAction(Tardis::ShowManagerTrackSetMute, m_currentShow->id(),
                                      QVariant::fromValue(UIntPair(trackId, track->isMute())),
                                      QVariant::fromValue(UIntPair(trackId, mute)));
    track->setMute(mute);
}

void ShowManager::setTrackName(Track *track, QString name)
{
    if (m_readOnly || track == nullptr || track->name() == name)
        return;

    track->setName(name);
    m_doc->setModified();
}

void ShowManager::setTrackMute(Track *track, bool mute)
{
    if (m_readOnly || track == nullptr)
        return;

    setTrackMute(track->id(), mute);
}

void ShowManager::moveTrack(int index, int direction)
{
    if (m_readOnly)
        return;

    QList<Track*> tracks = m_currentShow->tracks();

    if (index < 0 || index >= tracks.count())
        return;

    // moving a Track swaps its ID with the neighbour one
    Track *track = tracks.at(index);
    quint32 trackId = track->id();

    m_currentShow->moveTrack(track, direction);

    if (track->id() != trackId)
        Tardis::instance()->enqueueAction(Tardis::ShowManagerMoveTrack, m_currentShow->id(),
                                          QVariant::fromValue(UIntPair(track->id(), uint(-direction))),
                                          QVariant::fromValue(UIntPair(trackId, uint(direction))));
    m_doc->setModified();

    emit tracksChanged();
}

void ShowManager::deleteSelectedTrack()
{
    if (m_readOnly)
        return;

    if (m_currentShow == nullptr)
        return;

    Track *track = m_currentShow->track(selectedTrackId());
    if (track == nullptr || isSongDirectorTrack(track))
        return;

    qDebug() << "Deleting track" << track->id();

    // serialize the track (and its Functions) before removing it, as
    // the undo action needs to restore it from its XML representation
    Tardis::instance()->enqueueAction(
        Tardis::ShowManagerDeleteTrack, m_currentShow->id(),
        Tardis::instance()->actionToByteArray(Tardis::ShowManagerDeleteTrack, m_currentShow->id(), track->id()),
        QVariant());

    // removeTrack() destroys the track ShowFunctions too, so drop every
    // reference to them (items, selection, clipboard) beforehand
    QList <ShowFunction *> sfList = track->showFunctions();
    for (ShowFunction *sf : sfList)
        deleteShowItem(sf);

    m_currentShow->removeTrack(selectedTrackId());
    m_doc->setModified();

    QQuickItem *itemsArea = qobject_cast<QQuickItem*>(m_view->rootObject()->findChild<QObject *>("showItemsArea"));
    renderView(itemsArea);

    emit tracksChanged();
}

/*********************************************************************
  * Show Items
  ********************************************************************/

void ShowManager::addItems(QQuickItem *parent, int trackIdx, int startTime, QVariantList idsList,
                           ShowFunction *sourceFunc)
{
    if (m_readOnly)
        return;

    // a Song Director block's Collection is placed once, by the director (D16)
    for (int i = idsList.count() - 1; i >= 0; i--)
        if (isSongBlockFunction(idsList.at(i).toUInt()))
            idsList.removeAt(i);

    if (idsList.count() == 0)
        return;

    // if no show is selected, then create a new one
    if (m_currentShow == nullptr)
    {
        QString defaultName = QString("%1 %2").arg(tr("New Show")).arg(m_doc->nextFunctionID());
        m_currentShow = new Show(m_doc);
        m_currentShow->setName(defaultName);
        Function *f = qobject_cast<Function*>(m_currentShow);
        if (m_doc->addFunction(f) == false)
        {
            qDebug() << "Error in creating a new Show!";
            m_currentShow = nullptr;
            return;
        }

        Tardis::instance()->enqueueAction(Tardis::FunctionCreate, m_currentShow->id(), QVariant(),
                                          Tardis::instance()->actionToByteArray(Tardis::FunctionCreate, m_currentShow->id()));

        connect(m_currentShow, SIGNAL(timeChanged(quint32)), this, SLOT(slotTimeChanged(quint32)));
        connect(m_currentShow, &Show::externalElapsedTimeChanged,
                this, &ShowManager::slotExternalTimeChanged);
        connect(m_currentShow, SIGNAL(showFinished()), this, SLOT(slotShowFinished()));
        connect(m_currentShow, SIGNAL(running(quint32)), this, SLOT(slotShowStarted()));
        connect(m_currentShow, SIGNAL(stopped(quint32)), this, SLOT(slotShowStopped()));
        connect(m_currentShow, &Show::commandWorkDrained, this, &ShowManager::slotCommandWorkDrained);
        emit currentShowIDChanged(m_currentShow->id());
        emit showNameChanged(m_currentShow->name());
        emit isEditingChanged();
        setPlaybackState(false, false);
    }

    Track *selectedTrack = nullptr;

    // if no Track index is provided, then add a new one
    if (trackIdx == -1)
    {
        selectedTrack = new Track(Function::invalidId(), m_currentShow);
        selectedTrack->setName(tr("Track %1").arg(m_currentShow->tracks().count() + 1));
        m_currentShow->addTrack(selectedTrack);

        Tardis::instance()->enqueueAction(
            Tardis::ShowManagerAddTrack, m_currentShow->id(), QVariant(),
            Tardis::instance()->actionToByteArray(Tardis::ShowManagerAddTrack, m_currentShow->id(), selectedTrack->id()));

        trackIdx = m_currentShow->tracks().count() - 1;
        emit tracksChanged();
    }
    else
    {
        if (trackIdx >= m_currentShow->tracks().count())
        {
            qDebug() << "Track index out of bounds!" << trackIdx;
            return;
        }
        selectedTrack = m_currentShow->tracks().at(trackIdx);
    }

    for (QVariant &vID : idsList) // C++11
    {
        quint32 functionID = vID.toUInt();

        // and now create the actual ShowFunction and the QML item.
        // Forbid self-containment, either direct or through other Functions
        Function *func = m_doc->function(functionID);
        if (func == nullptr || func->contains(m_currentShow->id()))
            continue;
        if (isSongDirectorTrack(selectedTrack))
            continue;

        const bool showIsBeats = !timeBasedDivision();
        const bool funcIsBeats = func->tempoType() == Function::Beats;
        if (showIsBeats != funcIsBeats && bpmNumber() <= 0)
            continue;
        ShowFunction *showFunc = selectedTrack->createShowFunction(functionID);

        /* A Function keeps its own tempo type when dropped on a track: a
           Show can freely mix time-based and beat-based items regardless
           of its own timeline division, so dropping a Function here must
           not silently override a tempo type the user already chose for
           it in its own editor */
        if (funcIsBeats && (func->type() == Function::AudioType || func->type() == Function::VideoType))
            func->setTotalDuration(func->duration());
        const quint32 duration = ShowFunction::defaultDuration(func, bpmNumber());
        showFunc->setDuration(duration ? duration : (funcIsBeats ? 4000 : 5000));

        /* startTime is the drop position translated by the caller using
           the Show's own ruler (Time or BPM), i.e. it is only guaranteed
           to be in the dropped Function's own unit when that Function's
           tempo type matches the Show's current division. Since a
           Function keeps its own tempo type regardless of the Show's
           division, convert it to that Function's unit when they differ,
           using the Show's authoring BPM */
        quint32 itemStartTime = (quint32)startTime;

        if (showIsBeats != funcIsBeats)
        {
            itemStartTime = qRound64(itemStartTime * itemUnitsPerTimelineUnit(showFunc));
        }

        showFunc->setStartTime(itemStartTime);
        showFunc->setColor(ShowFunction::defaultColor(func->type()));

        // when pasting, inherit the customized properties of the source item
        if (sourceFunc != nullptr)
        {
            /* sourceFunc->duration() is expressed in the unit of ITS OWN
               Function (which may not even be the same Function as the one
               being pasted here, in a mixed selection), so it needs the
               same unit conversion as startTime above, relative to the
               Function this ShowFunction actually wraps */
            quint32 pastedDuration = sourceFunc->duration();
            Function *sourceOwnerFunc = m_doc->function(sourceFunc->functionID());
            bool sourceIsBeats = (sourceOwnerFunc != nullptr) ?
                        (sourceOwnerFunc->tempoType() == Function::Beats) : funcIsBeats;

            if (sourceIsBeats != funcIsBeats)
            {
                if (bpmNumber() <= 0)
                    continue;
                pastedDuration = qRound64(pastedDuration *
                                         (funcIsBeats ? bpmNumber() / 60.0 : 60.0 / bpmNumber()));
            }

            showFunc->setDuration(pastedDuration);
            showFunc->setColor(sourceFunc->color());
            showFunc->setLocked(sourceFunc->isLocked());
            showFunc->setClipAutomation(sourceFunc->clipAutomation());
        }

        Tardis::instance()->enqueueAction(
            Tardis::ShowManagerAddFunction, m_currentShow->id(), QVariant(),
            Tardis::instance()->actionToByteArray(Tardis::ShowManagerAddFunction, m_currentShow->id(), showFunc->id()));

        QQuickItem *newItem = qobject_cast<QQuickItem*>(siComponent->create());

        newItem->setParentItem(parent);
        newItem->setProperty("trackIndex", trackIdx);
        newItem->setProperty("sfRef", QVariant::fromValue(showFunc));
        newItem->setProperty("funcRef", QVariant::fromValue(func));

        m_itemsMap[showFunc->id()] = newItem;
        startTime += qRound64(showFunc->duration() / itemUnitsPerTimelineUnit(showFunc));
    }

    emit showDurationChanged(m_currentShow->totalDuration());
}

void ShowManager::addShowItem(ShowFunction *sf, quint32 trackId)
{
    if (m_currentShow == nullptr || sf == nullptr)
        return;

    // items are parented to the same item used by renderView()
    QQuickItem *parent = contextItem();
    if (parent == nullptr)
        return;

    Function *func = m_doc->function(sf->functionID());
    if (func == nullptr)
        return;

    // ShowItem places itself vertically by track *index*, not by track ID
    int trackIndex = m_currentShow->tracks().indexOf(m_currentShow->track(trackId));
    if (trackIndex < 0)
        return;

    QQuickItem *newItem = qobject_cast<QQuickItem*>(siComponent->create());

    newItem->setParentItem(parent);
    newItem->setProperty("trackIndex", trackIndex);
    newItem->setProperty("sfRef", QVariant::fromValue(sf));
    newItem->setProperty("funcRef", QVariant::fromValue(func));
    m_itemsMap[sf->id()] = newItem;
}

void ShowManager::deleteShowItems(QVariantList data)
{
    if (m_readOnly)
        return;

    Q_UNUSED(data);

    if (m_currentShow == nullptr)
        return;

    int clipboardCount = m_clipboard.count();
    QList<SelectedShowItem> kept;

    foreach (SelectedShowItem ssi, m_selectedItems)
    {
        quint32 trackIndex = ssi.m_trackIndex;
        qDebug() << "Selected item has track index:" << trackIndex;

        ShowFunction *showFunc = ssi.m_showFunc.data();
        if (showFunc == nullptr)
            continue;
        // a Song Director block stays with its section (D16)
        if (isSongBlockItem(showFunc))
        {
            kept.append(ssi);
            continue;
        }

        // drop any clipboard reference to the item being deleted to
        // avoid dangling pointers when pasting later
        for (int i = m_clipboard.count() - 1; i >= 0; i--)
        {
            if (m_clipboard.at(i).m_showFunc == showFunc)
                m_clipboard.removeAt(i);
        }

        if (trackIndex >= quint32(m_currentShow->tracks().count()))
            continue;

        Track *track = m_currentShow->tracks().at(trackIndex);
        quint32 sfId = showFunc->id();

        // serialize the item before removing it, as the undo action
        // needs to restore it from its XML representation
        Tardis::instance()->enqueueAction(
            Tardis::ShowManagerDeleteFunction, m_currentShow->id(),
            Tardis::instance()->actionToByteArray(Tardis::ShowManagerDeleteFunction, m_currentShow->id(), sfId),
            QVariant());

        track->removeShowFunction(showFunc, true);
        m_itemsMap.remove(sfId);
        if (ssi.m_item != nullptr)
            delete ssi.m_item.data();
    }

    m_selectedItems = kept;
    emit selectedItemsCountChanged(m_selectedItems.count());

    if (m_clipboard.count() != clipboardCount)
        emit clipboardItemsCountChanged(m_clipboard.count());
}

void ShowManager::refreshView()
{
    if (contextItem() != nullptr)
        renderView(contextItem());

    emit tracksChanged();
    if (m_currentShow != nullptr)
        emit showDurationChanged(m_currentShow->totalDuration());
}

void ShowManager::deleteShowItem(ShowFunction *sf)
{
    if (sf == nullptr)
        return;

    // the caller deletes the ShowFunction right after this, so drop
    // every reference to it before it becomes dangling
    int selectedCount = m_selectedItems.count();
    for (int i = m_selectedItems.count() - 1; i >= 0; i--)
    {
        if (m_selectedItems.at(i).m_showFunc == sf)
            m_selectedItems.removeAt(i);
    }
    if (m_selectedItems.count() != selectedCount)
        emit selectedItemsCountChanged(m_selectedItems.count());

    int clipboardCount = m_clipboard.count();
    for (int i = m_clipboard.count() - 1; i >= 0; i--)
    {
        if (m_clipboard.at(i).m_showFunc == sf)
            m_clipboard.removeAt(i);
    }
    if (m_clipboard.count() != clipboardCount)
        emit clipboardItemsCountChanged(m_clipboard.count());

    quint32 sfId = sf->id();
    delete m_itemsMap.take(sfId).data();
}

bool ShowManager::checkAndMoveItem(ShowFunction *sf, int originalTrackIdx, int newTrackIdx, int newStartTime)
{
    if (m_readOnly)
        return false;

    if (m_currentShow == nullptr || sf == nullptr || isSongBlockItem(sf) || newTrackIdx < 0)
        return false;

    //qDebug() << Q_FUNC_INFO << "origIdx:" << originalTrackIdx << "newIdx:" << newTrackIdx << "time:" << newStartTime;

    Track *dstTrack = nullptr;

    // check if it's moving on a new track or an existing one
    if (newTrackIdx >= m_currentShow->tracks().count())
    {
        // create a new track here
        dstTrack = new Track(Function::invalidId(), m_currentShow);
        dstTrack->setName(tr("Track %1").arg(m_currentShow->tracks().count() + 1));
        m_currentShow->addTrack(dstTrack);

        Tardis::instance()->enqueueAction(
            Tardis::ShowManagerAddTrack, m_currentShow->id(), QVariant(),
            Tardis::instance()->actionToByteArray(Tardis::ShowManagerAddTrack, m_currentShow->id(), dstTrack->id()));

        // the item is going to be moved on the newly created Track
        newTrackIdx = m_currentShow->tracks().count() - 1;
        emit tracksChanged();
    }
    else
    {
        dstTrack = m_currentShow->tracks().at(newTrackIdx);
        if (isSongDirectorTrack(dstTrack))
            return false;

        bool overlapping = checkOverlapping(dstTrack, sf, newStartTime, sf->duration());
        if (overlapping == true)
            return false;
    }

    Tardis::instance()->enqueueAction(Tardis::ShowManagerItemSetStartTime, sf->id(), sf->startTime(), newStartTime);
    sf->setStartTime(newStartTime);

    // check if we need to move the ShowFunction to a different Track
    if (newTrackIdx != originalTrackIdx)
    {
        Track *srcTrack = m_currentShow->tracks().at(originalTrackIdx);
        srcTrack->removeShowFunction(sf, false);
        dstTrack->addShowFunction(sf);

        Tardis::instance()->enqueueAction(Tardis::ShowManagerItemSetTrack, sf->id(),
                                          originalTrackIdx, newTrackIdx);
    }

    m_doc->setModified();

    return true;
}

bool ShowManager::moveShowItemToTrack(ShowFunction *sf, int trackIdx)
{
    if (m_currentShow == nullptr || sf == nullptr)
        return false;

    if (trackIdx < 0 || trackIdx >= m_currentShow->tracks().count())
        return false;

    Track *dstTrack = m_currentShow->tracks().at(trackIdx);
    Track *srcTrack = m_currentShow->getTrackFromShowFunctionID(sf->id());

    if (dstTrack == nullptr || srcTrack == dstTrack || isSongDirectorTrack(dstTrack) || isSongBlockItem(sf))
        return false;

    if (srcTrack != nullptr)
        srcTrack->removeShowFunction(sf, false);

    dstTrack->addShowFunction(sf);

    m_doc->setModified();

    // the item didn't move through the UI, so the view has to be rebuilt
    refreshView();

    return true;
}

bool ShowManager::setShowItemStartTime(ShowFunction *sf, int startTime)
{
    if (m_readOnly)
        return false;

    if (sf == nullptr || isSongBlockItem(sf))
        return false;

    Track *track = m_currentShow->getTrackFromShowFunctionID(sf->id());
    if (track == nullptr)
        return false;

    bool overlapping = checkOverlapping(track, sf, startTime, sf->duration());
    if (overlapping)
        return false;

    Tardis::instance()->enqueueAction(Tardis::ShowManagerItemSetStartTime, sf->id(), sf->startTime(), startTime);
    sf->setStartTime(startTime);

    return true;
}

bool ShowManager::setShowItemDuration(ShowFunction *sf, int duration)
{
    if (m_readOnly)
        return false;

    if (sf == nullptr || isSongBlockItem(sf))
        return false;

    Track *track = m_currentShow->getTrackFromShowFunctionID(sf->id());
    if (track == nullptr)
        return false;

    bool overlapping = checkOverlapping(track, sf, sf->startTime(), duration);
    if (overlapping)
        return false;

    Tardis::instance()->enqueueAction(Tardis::ShowManagerItemSetDuration, sf->id(), sf->duration(), duration);
    sf->setDuration(duration);

    return true;
}

QString ShowManager::shiftSelectedItems(int direction, double milliseconds, bool endpoint)
{
    if (m_readOnly || !isEditing())
        return tr("The Show is read only");
    if (!m_currentShow || m_selectedItems.isEmpty())
        return tr("Select timeline items first");
    if (!std::isfinite(milliseconds) || milliseconds <= 0 || milliseconds > INT_MAX
        || (direction != -1 && direction != 1))
        return tr("Choose a positive Move by time delta");

    struct Target
    {
        ShowFunction *item;
        Track *track;
        quint32 start;
        quint32 duration;
        double unitsPerMs;
    };
    QList<Target> targets;
    for (const SelectedShowItem &selected : std::as_const(m_selectedItems))
    {
        ShowFunction *sf = selected.m_showFunc;
        Track *track = nullptr;
        for (Track *candidate : m_currentShow->tracks())
            if (candidate->showFunctions().contains(sf))
                track = candidate;
        if (!track)
            return tr("A selected item no longer belongs to this Show");
        Function *function = m_doc->function(sf->functionID());
        if (!function || isTimeFixed(sf))
            return tr("A selected item is locked or its Function is missing");
        const bool beats = function->tempoType() == Function::Beats;
        if (beats && bpmNumber() <= 0)
            return tr("Beat-based items need a Show tempo");
        const double scale = beats ? bpmNumber() / 60.0 : 1.0;
        const double amount = milliseconds * scale;
        if (!std::isfinite(amount) || amount > INT_MAX)
            return tr("The time delta exceeds the item's native range");
        const qint64 delta = direction * qRound64(amount);
        if (delta == 0)
            return tr("The time delta is smaller than this item's native unit");
        if (endpoint && (sf->duration() == 0 || sf->duration() > INT_MAX))
            return tr("End adjustment needs a finite explicit scheduling duration");
        const qint64 start = qint64(sf->startTime()) + (endpoint ? 0 : delta);
        const qint64 duration = qint64(sf->duration()) + (endpoint ? delta : 0);
        if (start < 0 || start > INT_MAX || duration < (endpoint ? (beats ? 125 : 1) : 0)
            || duration > INT_MAX || start + duration > INT_MAX)
            return tr("The selection would exceed the timeline bounds or minimum duration");
        targets.append({sf, track, quint32(start), quint32(duration), scale});
    }

    // Compare the final selection, not an intermediate state where its neighbours
    // have not moved yet. Publish nothing until every target passes.
    for (const Target &target : std::as_const(targets))
    {
        const double start = target.start / target.unitsPerMs;
        const double end = (double(target.start) + target.duration) / target.unitsPerMs;
        for (ShowFunction *other : target.track->showFunctions())
        {
            if (other == target.item)
                continue;
            Function *function = m_doc->function(other->functionID());
            if (!function)
                continue;
            double scale = function->tempoType() == Function::Beats ? bpmNumber() / 60.0 : 1.0;
            if (scale <= 0)
                return tr("Beat-based items need a Show tempo");
            quint32 otherStart = other->startTime(), otherDuration = other->duration();
            for (const Target &replacement : std::as_const(targets))
                if (replacement.item == other)
                {
                    otherStart = replacement.start;
                    otherDuration = replacement.duration;
                    break;
                }
            if (start < (double(otherStart) + otherDuration) / scale && otherStart / scale < end)
                return tr("The selection would overlap another item");
        }
    }
    for (const Target &target : std::as_const(targets))
    {
        if (endpoint)
        {
            Tardis::instance()->enqueueAction(Tardis::ShowManagerItemSetDuration,
                target.item->id(), target.item->duration(), target.duration);
            target.item->setDuration(target.duration);
        }
        else
        {
            Tardis::instance()->enqueueAction(Tardis::ShowManagerItemSetStartTime,
                target.item->id(), target.item->startTime(), target.start);
            target.item->setStartTime(target.start);
        }
    }
    m_doc->setModified();
    return {};
}

quint32 ShowManager::itemRelativeTimeFromCursor(const ShowFunction *sf, int cursorTime) const
{
    if (sf == nullptr)
        return 0;

    const quint32 currentTimeValue = quint32(qMax(0, cursorTime));
    if (currentTimeValue <= sf->startTime())
        return 0;

    return qMin(sf->duration(), currentTimeValue - sf->startTime());
}

quint32 ShowManager::mapCursorToChaserTime(const ShowFunction *sf, Chaser *chaser, int cursorTime) const
{
    if (sf == nullptr || chaser == nullptr)
        return 0;

    quint32 itemRelativeTime = itemRelativeTimeFromCursor(sf, cursorTime);
    quint32 chaserRelativeTime = itemRelativeTime;
    quint32 chaserTotal = chaser->totalDuration();
    if (sf->duration() > 0 && chaserTotal > 0)
    {
        chaserRelativeTime = quint32(qRound((double(itemRelativeTime) * double(chaserTotal))
                                            / double(sf->duration())));
    }

    return chaserRelativeTime;
}

quint32 ShowManager::chaserStepDuration(Chaser *chaser, int index) const
{
    if (chaser == nullptr || index < 0 || index >= chaser->stepsCount())
        return 0;

    if (chaser->durationMode() == Chaser::Common)
        return chaser->duration();

    ChaserStep *step = chaser->stepAt(index);
    return step ? step->duration : 0;
}

int ShowManager::chaserStepIndexFromTime(Chaser *chaser, quint32 timeValue) const
{
    if (chaser == nullptr || chaser->stepsCount() == 0)
        return -1;

    quint32 elapsed = 0;
    for (int i = 0; i < chaser->stepsCount(); ++i)
    {
        quint32 stepDuration = chaserStepDuration(chaser, i);
        if (stepDuration == 0)
            stepDuration = 1;

        if (timeValue < elapsed + stepDuration)
            return i;

        elapsed += stepDuration;
    }

    return chaser->stepsCount() - 1;
}

bool ShowManager::setChaserStepDurationWithUndo(Chaser *chaser, int stepIndex, quint32 newDuration)
{
    if (chaser == nullptr || stepIndex < 0 || stepIndex >= chaser->stepsCount())
        return false;

    ChaserStep *stepRef = chaser->stepAt(stepIndex);
    if (stepRef == nullptr)
        return false;

    ChaserStep step = *stepRef;
    newDuration = qMax(quint32(1), newDuration);
    if (step.duration == newDuration)
        return true;

    UIntPair oldDuration(stepIndex, step.duration);
    UIntPair oldHold(stepIndex, step.hold);

    step.duration = newDuration;
    step.hold = Function::speedSubtract(step.duration, step.fadeIn);

    Tardis::instance()->enqueueAction(Tardis::ChaserSetStepDuration, chaser->id(),
                                      QVariant::fromValue(oldDuration),
                                      QVariant::fromValue(UIntPair(stepIndex, step.duration)));
    Tardis::instance()->enqueueAction(Tardis::ChaserSetStepHold, chaser->id(),
                                      QVariant::fromValue(oldHold),
                                      QVariant::fromValue(UIntPair(stepIndex, step.hold)));
    chaser->replaceStep(step, stepIndex);
    return true;
}

void ShowManager::convertChaserCommonToPerStep(Chaser *chaser)
{
    if (chaser == nullptr || chaser->durationMode() != Chaser::Common)
        return;

    quint32 commonDuration = qMax(quint32(1), chaser->duration());
    chaser->setDurationMode(Chaser::PerStep);
    for (int i = 0; i < chaser->stepsCount(); ++i)
    {
        ChaserStep *stepRef = chaser->stepAt(i);
        if (stepRef == nullptr)
            continue;

        setChaserStepDurationWithUndo(chaser, i, commonDuration);
    }
}

void ShowManager::setShowItemDurationWithUndo(ShowFunction *sf, int newDuration)
{
    if (sf == nullptr)
        return;

    Tardis::instance()->enqueueAction(Tardis::ShowManagerItemSetDuration, sf->id(), sf->duration(), newDuration);
    sf->setDuration(newDuration);
}

bool ShowManager::moveAllItemsAfterCursor(int cursorTime, int delta)
{
    if (m_currentShow == nullptr || delta == 0)
        return true;

    QList<ShowFunction *> itemsToMove;
    foreach (Track *track, m_currentShow->tracks())
    {
        foreach (ShowFunction *sf, track->showFunctions())
        {
            if (sf == nullptr || isSongBlockItem(sf))
                continue;

            const double scale = itemUnitsPerTimelineUnit(sf);
            if (scale <= 0 || sf->startTime() / scale <= cursorTime)
                continue;

            itemsToMove.append(sf);
        }
    }

    std::sort(itemsToMove.begin(), itemsToMove.end(),
              [this, delta](ShowFunction *a, ShowFunction *b)
              {
                  if (delta > 0)
                      return a->startTime() / itemUnitsPerTimelineUnit(a) >
                             b->startTime() / itemUnitsPerTimelineUnit(b);
                  return a->startTime() / itemUnitsPerTimelineUnit(a) <
                         b->startTime() / itemUnitsPerTimelineUnit(b);
              });

    for (ShowFunction *sf : itemsToMove)
    {
        int newStart = int(sf->startTime()) + qRound(delta * itemUnitsPerTimelineUnit(sf));
        if (newStart < 0)
            newStart = 0;

        if (setShowItemStartTime(sf, newStart) == false)
            return false;
    }

    return true;
}

bool ShowManager::insertShowItemTime(ShowFunction *sf, int length)
{
    if (m_readOnly)
        return false;

    return insertShowItemTimeAt(sf, length, m_currentTime);
}

bool ShowManager::insertShowItemTimeAt(ShowFunction *sf, int length, int cursorTime)
{
    if (m_currentShow == nullptr || sf == nullptr || length <= 0 || isSongBlockItem(sf))
        return false;

    Function *func = m_doc->function(sf->functionID());
    if (func == nullptr)
        return false;
    const double scale = itemUnitsPerTimelineUnit(sf);
    if (scale <= 0)
        return false;
    length = qRound(length * scale);
    cursorTime = qRound(cursorTime * scale);

    Track *track = m_currentShow->getTrackFromShowFunctionID(sf->id());
    if (track == nullptr)
        return false;

    int minDuration = func->tempoType() == Function::Time ? 1 : 125;

    switch (func->type())
    {
        case Function::AudioType:
        case Function::VideoType:
        {
            if (func->runOrder() != Function::Loop)
                return false;
        }
        Q_FALLTHROUGH();
        case Function::SceneType:
        case Function::CollectionType:
        case Function::EFXType:
        case Function::RGBMatrixType:
        case Function::HUEMatrixType:
        {
            int newDuration = sf->duration() + length;
            if (newDuration < minDuration)
                newDuration = minDuration;

            if (checkOverlapping(track, sf, sf->startTime(), newDuration))
                return false;

            setShowItemDurationWithUndo(sf, newDuration);
            m_doc->setModified();
            return true;
        }
        case Function::ChaserType:
        case Function::SequenceType:
        {
            Chaser *chaser = qobject_cast<Chaser *>(func);
            if (chaser == nullptr)
                return false;

            int stepsCount = chaser->stepsCount();
            if (stepsCount == 0 && func->type() != Function::SequenceType)
                return false;

            int newItemDuration = int(sf->duration()) + length;
            if (newItemDuration < minDuration)
                newItemDuration = minDuration;
            if (checkOverlapping(track, sf, sf->startTime(), newItemDuration))
                return false;

            quint32 chaserRelativeTime = mapCursorToChaserTime(sf, chaser, cursorTime);

            int insertIndex = chaserStepIndexFromTime(chaser, chaserRelativeTime);
            if (insertIndex < 0)
                return false;

            // In Common mode, all steps share one duration: switch to PerStep first
            // so we can stretch only the step covering the cursor.
            convertChaserCommonToPerStep(chaser);

            ChaserStep *targetStepRef = chaser->stepAt(insertIndex);
            if (targetStepRef == nullptr)
                return false;

            quint32 targetDuration = targetStepRef->duration + quint32(length);
            if (setChaserStepDurationWithUndo(chaser, insertIndex, targetDuration) == false)
                return false;

            setShowItemDurationWithUndo(sf, newItemDuration);
            m_doc->setModified();
            return true;
        }
        default:
        break;
    }

    return false;
}

bool ShowManager::cutShowItemTime(ShowFunction *sf, int length)
{
    if (m_readOnly)
        return false;

    return cutShowItemTimeAt(sf, length, m_currentTime);
}

bool ShowManager::cutShowItemTimeAt(ShowFunction *sf, int length, int cursorTime)
{
    if (m_currentShow == nullptr || sf == nullptr || length <= 0 || isSongBlockItem(sf))
        return false;

    Function *func = m_doc->function(sf->functionID());
    if (func == nullptr)
        return false;
    const double scale = itemUnitsPerTimelineUnit(sf);
    if (scale <= 0)
        return false;
    length = qRound(length * scale);
    cursorTime = qRound(cursorTime * scale);

    int minDuration = func->tempoType() == Function::Time ? 1 : 125;
    int maxCutDuration = int(sf->duration()) - minDuration;
    if (maxCutDuration <= 0)
        return false;

    int targetCutDuration = qMin(length, maxCutDuration);

    switch (func->type())
    {
        case Function::AudioType:
        case Function::VideoType:
        {
            if (func->runOrder() != Function::Loop)
                return false;
        }
        Q_FALLTHROUGH();
        case Function::SceneType:
        case Function::CollectionType:
        case Function::EFXType:
        case Function::RGBMatrixType:
        case Function::HUEMatrixType:
        {
            int newDuration = int(sf->duration()) - targetCutDuration;
            if (newDuration < minDuration)
                newDuration = minDuration;

            setShowItemDurationWithUndo(sf, newDuration);
            m_doc->setModified();
            return true;
        }
        case Function::ChaserType:
        case Function::SequenceType:
        {
            Chaser *chaser = qobject_cast<Chaser *>(func);
            if (chaser == nullptr || chaser->stepsCount() == 0)
                return false;

            convertChaserCommonToPerStep(chaser);

            quint32 chaserRelativeTime = mapCursorToChaserTime(sf, chaser, cursorTime);

            int cutStartIndex = chaserStepIndexFromTime(chaser, chaserRelativeTime);
            if (cutStartIndex < 0)
                return false;

            quint32 stepStartTime = 0;
            for (int i = 0; i < cutStartIndex; ++i)
                stepStartTime += qMax(quint32(1), chaserStepDuration(chaser, i));

            int cutRemaining = targetCutDuration;
            int cutDuration = 0;
            int stepIndex = cutStartIndex;
            quint32 cursorOffset = chaserRelativeTime > stepStartTime ? (chaserRelativeTime - stepStartTime) : 0;

            while (cutRemaining > 0 && stepIndex < chaser->stepsCount())
            {
                ChaserStep *stepRef = chaser->stepAt(stepIndex);
                if (stepRef == nullptr)
                    break;

                ChaserStep step = *stepRef;
                quint32 stepDuration = qMax(quint32(1), step.duration);
                quint32 offset = qMin(cursorOffset, stepDuration);
                int removable = (stepIndex == cutStartIndex) ? int(stepDuration - offset) : int(stepDuration);
                if (removable <= 0)
                {
                    cursorOffset = 0;
                    stepIndex++;
                    continue;
                }

                int consume = qMin(cutRemaining, removable);

                if (stepIndex == cutStartIndex && offset > 0)
                {
                    quint32 newStepDuration = stepDuration;
                    if (consume < removable)
                        newStepDuration = qMax(quint32(1), quint32(int(stepDuration) - consume));
                    else
                        newStepDuration = qMax(quint32(1), quint32(offset));
                    setChaserStepDurationWithUndo(chaser, stepIndex, newStepDuration);

                    cutDuration += consume;
                    cutRemaining -= consume;
                    cursorOffset = 0;
                    if (consume < removable)
                        break;
                    stepIndex++;
                    continue;
                }

                if (consume < removable)
                {
                    quint32 newStepDuration = qMax(quint32(1), quint32(int(stepDuration) - consume));
                    setChaserStepDurationWithUndo(chaser, stepIndex, newStepDuration);

                    cutDuration += consume;
                    cutRemaining = 0;
                    break;
                }

                if (chaser->stepsCount() <= 1)
                {
                    quint32 newStepDuration = 1;
                    int actualConsume = int(stepDuration - newStepDuration);
                    if (actualConsume <= 0)
                        break;

                    setChaserStepDurationWithUndo(chaser, stepIndex, newStepDuration);

                    cutDuration += actualConsume;
                    cutRemaining -= actualConsume;
                    break;
                }

                Tardis::instance()->enqueueAction(Tardis::ChaserRemoveStep, chaser->id(),
                                                  Tardis::instance()->actionToByteArray(Tardis::ChaserRemoveStep,
                                                                                        chaser->id(), stepIndex),
                                                  QVariant());
                if (chaser->removeStep(stepIndex) == false)
                    break;

                cutDuration += consume;
                cutRemaining -= consume;
            }

            if (cutDuration <= 0)
                return false;

            int newDuration = int(sf->duration()) - cutDuration;
            if (newDuration < minDuration)
                newDuration = minDuration;

            setShowItemDurationWithUndo(sf, newDuration);
            m_doc->setModified();
            return true;
        }
        default:
        break;
    }

    return false;
}

bool ShowManager::insertTimeAtCursor(int length, int cursorTime)
{
    if (m_readOnly)
        return false;

    if (m_currentShow == nullptr || length <= 0)
        return false;

    bool hasTarget = false;
    bool hasItemsAfterCursor = false;
    foreach (Track *track, m_currentShow->tracks())
    {
        foreach (ShowFunction *sf, track->showFunctions())
        {
            if (sf == nullptr || isTimeFixed(sf))
                continue;

            const double scale = itemUnitsPerTimelineUnit(sf);
            if (scale <= 0)
                return false;
            int startTime = qRound(sf->startTime() / scale);
            if (startTime > cursorTime)
                hasItemsAfterCursor = true;

            int endTime = startTime + qRound(sf->duration() / scale);
            if (cursorTime < startTime || cursorTime > endTime)
                continue;

            hasTarget = true;
            if (hasItemsAfterCursor)
                break;
        }

        if (hasTarget && hasItemsAfterCursor)
            break;
    }

    if (!hasTarget && !hasItemsAfterCursor)
        return false;

    if (moveAllItemsAfterCursor(cursorTime, length) == false)
        return false;

    bool changed = false;
    foreach (Track *track, m_currentShow->tracks())
    {
        foreach (ShowFunction *sf, track->showFunctions())
        {
            if (sf == nullptr || isTimeFixed(sf))
                continue;

            const double scale = itemUnitsPerTimelineUnit(sf);
            if (scale <= 0)
                return false;
            int startTime = qRound(sf->startTime() / scale);
            int endTime = startTime + qRound(sf->duration() / scale);
            if (cursorTime < startTime || cursorTime > endTime)
                continue;

            changed |= insertShowItemTimeAt(sf, length, cursorTime);
        }
    }

    if (hasTarget && !hasItemsAfterCursor && !changed)
        moveAllItemsAfterCursor(cursorTime, -length);

    return changed || hasItemsAfterCursor;
}

bool ShowManager::cutTimeAtCursor(int length, int cursorTime)
{
    if (m_readOnly)
        return false;

    if (m_currentShow == nullptr || length <= 0)
        return false;

    bool changed = false;
    foreach (Track *track, m_currentShow->tracks())
    {
        foreach (ShowFunction *sf, track->showFunctions())
        {
            if (sf == nullptr || isTimeFixed(sf))
                continue;

            const double scale = itemUnitsPerTimelineUnit(sf);
            if (scale <= 0)
                return false;
            int startTime = qRound(sf->startTime() / scale);
            int endTime = startTime + qRound(sf->duration() / scale);
            if (cursorTime < startTime || cursorTime > endTime)
                continue;

            changed |= cutShowItemTimeAt(sf, length, cursorTime);
        }
    }

    if (!changed)
        return false;

    moveAllItemsAfterCursor(cursorTime, -length);

    return changed;
}

void ShowManager::resetContents()
{
    resetView();
    m_currentTime = 0;
    emit currentTimeChanged(m_currentTime);

    m_selectedTrackId = -1;
    m_cursorMovedDuringPause = false;

    if (m_currentShow != nullptr)
    {
        disconnect(m_currentShow, SIGNAL(timeChanged(quint32)), this, SLOT(slotTimeChanged(quint32)));
        disconnect(m_currentShow, &Show::externalElapsedTimeChanged,
                   this, &ShowManager::slotExternalTimeChanged);
        disconnect(m_currentShow, SIGNAL(showFinished()), this, SLOT(slotShowFinished()));
        disconnect(m_currentShow, SIGNAL(running(quint32)), this, SLOT(slotShowStarted()));
        disconnect(m_currentShow, SIGNAL(stopped(quint32)), this, SLOT(slotShowStopped()));
        disconnect(m_currentShow, &Show::commandWorkDrained, this, &ShowManager::slotCommandWorkDrained);
    }

    m_currentShow = nullptr;
    updateVdjGrid();

    // the clipboard holds ShowFunction pointers belonging to the show
    // being closed, so drop them to avoid dangling references
    // (the selection is already cleared by resetView() above)
    if (m_clipboard.isEmpty() == false)
    {
        m_clipboard.clear();
        emit clipboardItemsCountChanged(0);
    }

    emit tracksChanged();
    emit isEditingChanged();
    setPlaybackState(false, false);
}

void ShowManager::resetView()
{
    // the selection references the items about to be destroyed,
    // so clear it before deleting anything
    if (m_selectedItems.isEmpty() == false)
    {
        m_selectedItems.clear();
        emit selectedItemsCountChanged(0);
    }

    QMapIterator<quint32, QPointer<QQuickItem>> it(m_itemsMap);
    while (it.hasNext())
    {
        it.next();
        delete it.value().data();
    }
    m_itemsMap.clear();
}

void ShowManager::renderView(QQuickItem *parent)
{
    // resetView() below deletes every QQuickItem; the selection list holds those
    // same pointers. Remember the selected ShowFunctions, drop the (about-to-be
    // dangling) item pointers, then re-map the selection onto the freshly created
    // items below. This preserves the selection across a normal re-render (e.g.
    // moving a track up/down) while it naturally clears on a show switch, where
    // the previously-selected ShowFunctions are no longer present.
    QList<ShowFunction *> previouslySelected;
    for (const SelectedShowItem &si : m_selectedItems)
    {
        if (si.m_showFunc != nullptr)
            previouslySelected.append(si.m_showFunc);
    }
    int previousCount = m_selectedItems.count();
    m_selectedItems.clear();

    resetView();

    if (m_currentShow == nullptr)
    {
        if (previousCount != 0)
            emit selectedItemsCountChanged(0);
        return;
    }

    setContextItem(parent);

    int trkIdx = 0;

    foreach (Track *track, m_currentShow->tracks())
    {
        foreach (ShowFunction *sf, track->showFunctions())
        {
            Function *func = m_doc->function(sf->functionID());
            if (func == nullptr)
                continue;

            QQuickItem *newItem = qobject_cast<QQuickItem*>(siComponent->create());

            newItem->setParentItem(parent);
            newItem->setProperty("trackIndex", trkIdx);
            newItem->setProperty("sfRef", QVariant::fromValue(sf));
            newItem->setProperty("funcRef", QVariant::fromValue(func));

            m_itemsMap[sf->id()] = newItem;

            // restore selection for ShowFunctions that survived the re-render
            if (previouslySelected.contains(sf))
            {
                newItem->setProperty("isSelected", true);
                SelectedShowItem ssi;
                ssi.m_trackIndex = trkIdx;
                ssi.m_showFunc = sf;
                ssi.m_item = newItem;
                m_selectedItems.append(ssi);
            }
        }

        trkIdx++;
    }

    if (m_selectedItems.count() != previousCount)
        emit selectedItemsCountChanged(m_selectedItems.count());
}

void ShowManager::enableFlicking(bool enable)
{
    QQuickItem *flickable = qobject_cast<QQuickItem*>(m_view->rootObject()->findChild<QObject *>("showItemsArea"));
    flickable->setProperty("interactive", enable);
}

int ShowManager::showDuration() const
{
    if (m_currentShow == nullptr)
        return 0;

    return m_currentShow->totalDuration();
}

void ShowManager::playShow()
{
    if (m_readOnly)
        return;

    if (m_currentShow == nullptr)
        return;

    if (m_currentShow->isRunning() == false)
    {
        m_cursorMovedDuringPause = false;
        m_currentShow->start(m_doc->masterTimer(), FunctionParent::master(), m_currentTime);
        setPlaybackState(true, false);
        return;
    }

    if (m_currentShow->isPaused())
    {
        // a moved cursor is a seek of the running traversal, never a restart:
        // requested first, so no paused tick sees the old traversal resume
        if (m_cursorMovedDuringPause)
        {
            m_cursorMovedDuringPause = false;
            m_currentShow->requestSeek(quint32(m_currentTime));
        }
        m_currentShow->setPause(false);

        setPlaybackState(true, false);
        return;
    }

    m_currentShow->setPause(true);
    setPlaybackState(true, true);
}

void ShowManager::stopShow()
{
    if (m_readOnly)
        return;

    if (m_currentShow != nullptr && m_currentShow->isRunning())
    {
        m_cursorMovedDuringPause = false;
        m_currentShow->stop(FunctionParent::master());
        setPlaybackState(false, false);
        return;
    }

    setPlaybackState(false, false);
    setCurrentTime(0);
}

bool ShowManager::isPlaying() const
{
    return m_isPlaying;
}

bool ShowManager::isPaused() const
{
    return m_isPaused;
}

bool ShowManager::pausing() const
{
    return m_pausing;
}

void ShowManager::updatePausing()
{
    const bool pausing = m_isPaused && m_currentShow != nullptr && m_currentShow->commandWorkPending();
    if (m_pausing == pausing)
        return;

    m_pausing = pausing;
    emit pausingChanged(m_pausing);
}

QColor ShowManager::itemsColor() const
{
    return m_itemsColor;
}

void ShowManager::setItemsColor(QColor itemsColor)
{
    if (m_readOnly)
        return;

    if (m_itemsColor == itemsColor)
        return;

    m_itemsColor = itemsColor;
    emit itemsColorChanged(itemsColor);
}

int ShowManager::selectedItemsCount() const
{
    return m_selectedItems.count();
}

int ShowManager::clipboardItemsCount() const
{
    return m_clipboard.count();
}

bool ShowManager::multipleSelection() const
{
    return m_multipleSelection;
}

void ShowManager::setMultipleSelection(bool multipleSelection)
{
    if (m_multipleSelection == multipleSelection)
        return;

    m_multipleSelection = multipleSelection;
    emit multipleSelectionChanged();
}

void ShowManager::setItemSelection(int trackIdx, ShowFunction *sf, QQuickItem *item, bool selected, int keyModifiers)
{
    bool allowMulti = m_multipleSelection
            || (keyModifiers & Qt::ControlModifier)
            || (keyModifiers & Qt::ShiftModifier);
    bool changed = false;

    if (selected == true)
    {
        if (!allowMulti)
        {
            for (int i = m_selectedItems.count() - 1; i >= 0; --i)
            {
                SelectedShowItem si = m_selectedItems.at(i);
                if (si.m_showFunc == sf)
                    continue;
                if (si.m_item != nullptr)
                    si.m_item->setProperty("isSelected", false);
                m_selectedItems.removeAt(i);
                changed = true;
            }
        }

        bool alreadySelected = false;
        foreach (SelectedShowItem si, m_selectedItems)
        {
            if (si.m_showFunc == sf)
            {
                alreadySelected = true;
                break;
            }
        }

        if (!alreadySelected)
        {
            SelectedShowItem selection;
            selection.m_trackIndex = trackIdx;
            selection.m_showFunc = sf;
            selection.m_item = item;
            m_selectedItems.append(selection);
            changed = true;
        }
    }
    else
    {
        for (int i = 0; i < m_selectedItems.count(); i++)
        {
            SelectedShowItem si = m_selectedItems.at(i);
            if (si.m_showFunc == sf)
            {
                m_selectedItems.removeAt(i);
                changed = true;
                break;
            }
        }
    }
    if (changed)
        emit selectedItemsCountChanged(m_selectedItems.count());
    emit itemClicked(App::ShowDragItem);
}

void ShowManager::resetItemsSelection()
{
    foreach (SelectedShowItem ssi, m_selectedItems)
    {
        if (ssi.m_item != nullptr)
            ssi.m_item->setProperty("isSelected", false);
    }
    m_selectedItems.clear();
    emit selectedItemsCountChanged(m_selectedItems.count());
}

QVariantList ShowManager::selectedItemRefs() const
{
    QVariantList list;
    foreach (SelectedShowItem si, m_selectedItems)
    {
        if (si.m_showFunc != nullptr)
            list.append(QVariant::fromValue(si.m_showFunc.data()));
    }
    return list;
}

QStringList ShowManager::selectedItemNames() const
{
    QStringList names;
    foreach (SelectedShowItem si, m_selectedItems)
    {
        if (si.m_showFunc == nullptr)
            continue;

        Function *func = m_doc->function(si.m_showFunc->functionID());
        if (func != nullptr)
            names.append(func->name());
    }

    return names;
}

bool ShowManager::selectedItemsLocked() const
{
    foreach (SelectedShowItem si, m_selectedItems)
    {
        // a director block keeps its time locked or not: it does not count
        if (si.m_showFunc != nullptr && si.m_showFunc->isLocked() && isSongBlockItem(si.m_showFunc) == false)
            return true;
    }
    return false;
}

void ShowManager::setSelectedItemsLock(bool lock)
{
    if (m_readOnly)
        return;

    foreach (SelectedShowItem si, m_selectedItems)
    {
        if (si.m_showFunc != nullptr && si.m_showFunc->isLocked() != lock && isSongBlockItem(si.m_showFunc) == false)
        {
            Tardis::instance()->enqueueAction(Tardis::ShowManagerItemSetLock, si.m_showFunc->id(),
                                              si.m_showFunc->isLocked(), lock);
            si.m_showFunc->setLocked(lock);
        }
    }
}

void ShowManager::slotTimeChanged(quint32 msec_time)
{
    m_currentTime = (int)msec_time;
    emit currentTimeChanged(m_currentTime);
}

void ShowManager::slotExternalTimeChanged(quint32 msec_time)
{
    if (sender() != m_currentShow || m_currentShow == nullptr
        || m_currentShow->syncSource() != ShowRunner::External)
        return;

    setPlaybackState(m_currentShow->isRunning(), m_currentShow->isPaused());
    if (!m_currentShow->isRunning() || m_currentShow->isPaused())
        slotTimeChanged(msec_time);
}

void ShowManager::slotShowFinished()
{
    stopShow();
}

void ShowManager::slotShowStarted()
{
    setPlaybackState(true, m_currentShow != nullptr ? m_currentShow->isPaused() : false);
}

void ShowManager::slotShowStopped()
{
    /* The stopped signal is emitted by the MasterTimer thread and so arrives
       queued. Ignore it if the Show has been started again in the meantime,
       like when resuming playback after moving the cursor during a pause */
    if (m_currentShow != nullptr && m_currentShow->stopped() == false)
        return;

    setPlaybackState(false, false);
}

void ShowManager::slotCommandWorkDrained()
{
    // queued from the timer thread: a Show no longer selected changes nothing
    if (sender() == m_currentShow)
        updatePausing();
}

void ShowManager::setPlaybackState(bool playing, bool paused)
{
    if (playing == false)
        paused = false;

    if (m_isPlaying != playing)
    {
        m_isPlaying = playing;
        emit isPlayingChanged(m_isPlaying);
    }

    if (m_isPaused != paused)
    {
        m_isPaused = paused;
        emit isPausedChanged(m_isPaused);
    }
    updatePausing();
}

bool ShowManager::checkOverlapping(Track *track, ShowFunction *sourceFunc,
                                   quint32 startTime, quint32 duration) const
{
    if (track == nullptr)
        return false;
    const double sourceScale = itemUnitsPerTimelineUnit(sourceFunc);
    if (sourceScale <= 0)
        return true;
    const double start = startTime / sourceScale;
    const double end = (double(startTime) + duration) / sourceScale;

    foreach (ShowFunction *sf, track->showFunctions())
    {
        if (sf == sourceFunc)
            continue;

        Function *func = m_doc->function(sf->functionID());
        if (func != nullptr)
        {
            const double scale = itemUnitsPerTimelineUnit(sf);
            if (scale <= 0)
                return true;
            const double fst = sf->startTime() / scale;
            if (start < (double(sf->startTime()) + sf->duration()) / scale && fst < end)
            {
                return true;
            }
        }
    }

    return false;
}

QVariantList ShowManager::previewData(Function *f) const
{
    QVariantList data;
    if (f == nullptr)
        return data;

    switch (f->type())
    {
        case Function::ChaserType:
        case Function::SequenceType:
        {
            Chaser *chaser = qobject_cast<Chaser *>(f);
            quint32 stepsTimeCounter = 0;

            foreach (ChaserStep step, chaser->steps())
            {
                uint stepFadeIn = step.fadeIn;
                uint stepFadeOut = step.fadeOut;
                uint stepDuration = step.duration;
                if (chaser->fadeInMode() == Chaser::Common)
                    stepFadeIn = chaser->fadeInSpeed();
                if (chaser->fadeOutMode() == Chaser::Common)
                    stepFadeOut = chaser->fadeOutSpeed();
                if (chaser->durationMode() == Chaser::Common)
                    stepDuration = chaser->duration();

                stepsTimeCounter += stepDuration;

                if (stepFadeIn > 0)
                {
                    data.append(FadeIn);
                    data.append(stepFadeIn);
                }
                data.append(StepDivider);
                data.append(stepsTimeCounter);

                if (stepFadeOut > 0)
                {
                    data.append(FadeOut);
                    data.append(stepFadeOut);
                }
            }
        }
        break;

        /* All the other Function types */
        case Function::AudioType:
        case Function::VideoType:
        {
            data.append(RepeatingDuration);
            data.append(f->totalDuration());
            data.append(FadeIn);
            data.append(f->fadeInSpeed());
            data.append(FadeOut);
            data.append(f->fadeOutSpeed());
        }
        break;
        default:
        {
            data.append(RepeatingDuration);
            data.append(f->totalDuration());
        }
        break;
    }

    return data;
}

void ShowManager::copyToClipboard()
{
    m_clipboard.clear();

    for (SelectedShowItem item : m_selectedItems)
        m_clipboard.append(item);

    emit clipboardItemsCountChanged(m_clipboard.count());
}

bool ShowManager::pasteFromClipboard()
{
    if (m_readOnly || m_currentShow == nullptr)
        return false;

    quint32 lowerTime = UINT_MAX;
    quint32 lowerTrack = UINT_MAX;

    // pre-parse copied items to find the ones with the
    // lowest start time and the topmost track
    for (SelectedShowItem item : m_clipboard)
    {
        // Song Director blocks are not pasted, so they do not anchor the paste either
        if (item.m_showFunc == nullptr || isSongBlockFunction(item.m_showFunc->functionID()))
            continue;

        const double scale = itemUnitsPerTimelineUnit(item.m_showFunc);
        if (scale <= 0)
            return false;
        lowerTime = qMin(lowerTime, quint32(qRound(item.m_showFunc->startTime() / scale)));

        if (item.m_trackIndex < lowerTrack)
            lowerTrack = item.m_trackIndex;
    }

    QList<Track*> trackList = m_currentShow->tracks();

    // paste on the currently selected track, if any. Items copied from
    // multiple tracks keep their relative track offset, just like they
    // keep their relative start time
    int targetTrack = trackList.indexOf(m_currentShow->track(selectedTrackId()));
    if (targetTrack < 0)
        targetTrack = int(lowerTrack);

    bool overlapping = false;
    int pasted = 0;

    // now add the ShowFunctions on the proper tracks
    // while keeping the delta time of the original items
    for (SelectedShowItem item : m_clipboard)
    {
        if (item.m_showFunc == nullptr)
            continue;

        int trackIdx = targetTrack + (int(item.m_trackIndex) - int(lowerTrack));

        // don't paste outside the existing tracks
        if (trackIdx < 0 || trackIdx >= trackList.count())
            continue;

        Track *track = trackList.at(trackIdx);
        if (isSongDirectorTrack(track) || isSongBlockFunction(item.m_showFunc->functionID()))
            continue;

        const double scale = itemUnitsPerTimelineUnit(item.m_showFunc);
        const double cursor = timeBasedDivision() ? m_currentTime : m_currentTime * bpmNumber() / 60.0;
        const int start = qRound(cursor + item.m_showFunc->startTime() / scale - lowerTime);
        if (checkOverlapping(track, item.m_showFunc, qRound(start * scale), item.m_showFunc->duration()))
        {
            overlapping = true;
            continue;
        }

        Function *func = m_doc->function(item.m_showFunc->functionID());
        if (func == nullptr)
            continue;

        if (func->type() == Function::SequenceType)
        {
            Sequence *sequence = qobject_cast<Sequence*>(func);
            Scene *scene = qobject_cast<Scene*>(m_doc->function(sequence->boundSceneID()));
            if (scene == nullptr)
                continue;

            sequence->setBoundSceneID(scene->id());
        }

        addItems(contextItem(), trackIdx,
                 start,
                 QVariantList() << func->id(), item.m_showFunc.data());
        pasted++;
    }

    // signal a failure only if overlapping prevented
    // every single item from being pasted
    return pasted > 0 || overlapping == false;
}
