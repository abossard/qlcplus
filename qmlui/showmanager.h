/*
  Q Light Controller Plus
  showmanager.h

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

#ifndef SHOWMANAGER_H
#define SHOWMANAGER_H

#include <QObject>
#include <QPointer>
#include <QQuickItem>

#include "previewcontext.h"
#include "show.h"
#include "vdjdatabasereader.h"
#include "edmanalysisreader.h"

class Doc;
class Track;
class Function;
class Chaser;
class ShowFunction;
class WaveformImageProvider;
class SongDirector;

typedef struct
{
    quint32 m_trackIndex;
    /* guarded pointers: Show items and ShowFunctions can be destroyed
     * while still referenced here (view rebuild, undo, show closing),
     * so use QPointer to have them automatically reset to nullptr */
    QPointer<ShowFunction> m_showFunc;
    QPointer<QQuickItem> m_item;
} SelectedShowItem;

class ShowManager final : public PreviewContext
{
    Q_OBJECT

    Q_PROPERTY(int currentShowID READ currentShowID WRITE setCurrentShowID NOTIFY currentShowIDChanged)
    Q_PROPERTY(bool isEditing READ isEditing NOTIFY isEditingChanged)
    Q_PROPERTY(bool readOnly READ readOnly NOTIFY readOnlyChanged)
    Q_PROPERTY(QString showName READ showName WRITE setShowName NOTIFY showNameChanged)
    Q_PROPERTY(QColor itemsColor READ itemsColor WRITE setItemsColor NOTIFY itemsColorChanged)

    Q_PROPERTY(bool stretchFunctions READ stretchFunctions WRITE setStretchFunctions NOTIFY stretchFunctionsChanged)
    Q_PROPERTY(bool gridEnabled READ gridEnabled WRITE setGridEnabled NOTIFY gridEnabledChanged)
    Q_PROPERTY(double snapGuideX READ snapGuideX WRITE setSnapGuideX NOTIFY snapGuideXChanged)
    Q_PROPERTY(bool isPlaying READ isPlaying NOTIFY isPlayingChanged)
    Q_PROPERTY(bool isPaused READ isPaused NOTIFY isPausedChanged)
    Q_PROPERTY(bool pausing READ pausing NOTIFY pausingChanged)
    Q_PROPERTY(int showDuration READ showDuration NOTIFY showDurationChanged)

    Q_PROPERTY(Show::TimeDivision timeDivision READ timeDivision WRITE setTimeDivision NOTIFY timeDivisionChanged)
    Q_PROPERTY(bool timeBasedDivision READ timeBasedDivision NOTIFY timeDivisionChanged)
    Q_PROPERTY(int beatsDivision READ beatsDivision NOTIFY beatsDivisionChanged)
    Q_PROPERTY(bool vdjGridValid READ vdjGridValid NOTIFY vdjGridChanged)
    Q_PROPERTY(double vdjBeatPeriodMs READ vdjBeatPeriodMs NOTIFY vdjGridChanged)
    Q_PROPERTY(double vdjGridAnchorMs READ vdjGridAnchorMs NOTIFY vdjGridChanged)
    Q_PROPERTY(QVariantList vdjPois READ vdjPois NOTIFY vdjGridChanged)
    Q_PROPERTY(QVariantList analysisSections READ analysisSections NOTIFY vdjGridChanged)
    Q_PROPERTY(bool hasSongBlocks READ hasSongBlocks NOTIFY tracksChanged)
    Q_PROPERTY(int bpmNumber READ bpmNumber WRITE setBpmNumber NOTIFY bpmNumberChanged)
    Q_PROPERTY(float timeScale READ timeScale WRITE setTimeScale NOTIFY timeScaleChanged)
    Q_PROPERTY(float tickSize READ tickSize NOTIFY tickSizeChanged)
    Q_PROPERTY(int currentTime READ currentTime WRITE setCurrentTime NOTIFY currentTimeChanged)

    Q_PROPERTY(QVariant tracks READ tracks NOTIFY tracksChanged)
    Q_PROPERTY(int selectedTrackId READ selectedTrackId WRITE setSelectedTrackId NOTIFY selectedTrackIdChanged)
    Q_PROPERTY(int selectedItemsCount READ selectedItemsCount NOTIFY selectedItemsCountChanged)
    Q_PROPERTY(int clipboardItemsCount READ clipboardItemsCount NOTIFY clipboardItemsCountChanged)
    Q_PROPERTY(bool multipleSelection READ multipleSelection WRITE setMultipleSelection NOTIFY multipleSelectionChanged)

public:
    explicit ShowManager(QQuickView *view, Doc *doc, QObject *parent = 0);

    void initialize();

    /** Return the ID of the Show Function being edited */
    int currentShowID() const;

    /** Return a reference of the Show currently being edited */
    Show *currentShow() const;

    /** Flag to indicate if a Show is currently being edited */
    bool isEditing() const;

    /** Read-only mode (VDJ Perform): viewing/navigation stays available,
     *  every mutation and manual transport is blocked. Written from a single
     *  place — the PerformFsm state wiring in App. Enforced here in C++;
     *  the QML gates are affordance mirrors, not the enforcement. */
    bool readOnly() const;
    void setReadOnly(bool readOnly);

    /** Set the ID of the Show Function to edit. Navigation stays available
     *  while read-only; a bound recording take still rejects another Show. */
    void setCurrentShowID(int currentShowID);

    /** Select a Show resolved by DJ Perform, bypassing manual selection gates */
    void setPerformShowID(int currentShowID);

    /** Return the name of the Show Function being edited */
    QString showName() const;

    /** Set the name of the Show Function to edit */
    void setShowName(QString showName);

    /** Reset the Show Manager contents to an initial state */
    Q_INVOKABLE void resetContents();

    /** Clear all the current items in the ShowManager view */
    Q_INVOKABLE void resetView();

    /** Request to render the current Show items on screen */
    Q_INVOKABLE void renderView(QQuickItem *parent);

    Q_INVOKABLE void enableFlicking(bool enable);

    /** Return the current Show total duration in milliseconds */
    int showDuration() const;

    /** Get/Set the Function stretch flag */
    bool stretchFunctions() const;
    void setStretchFunctions(bool stretchFunctions);

    /** Get/Set the grid snapping functionality */
    bool gridEnabled() const;
    void setGridEnabled(bool gridEnabled);

    /** Get/Set the X position of the snap guide line (-1 = hidden) */
    double snapGuideX() const;
    void setSnapGuideX(double snapGuideX);

    /** Play or resume the Show playback */
    Q_INVOKABLE void playShow();

    /** Stop or rewind the Show playback */
    Q_INVOKABLE void stopShow();

    /** Flag that indicates if the Show is currently being played */
    bool isPlaying() const;

    /** Flag that indicates if the Show playback is currently paused */
    bool isPaused() const;

    /** Paused, while the Show still completes crossed work it owes */
    bool pausing() const;

signals:
    void currentShowIDChanged(int currentShowID);
    void isEditingChanged();
    void readOnlyChanged();
    void showNameChanged(QString showName);
    void stretchFunctionsChanged(bool stretchFunction);
    void gridEnabledChanged(bool gridEnabled);
    void snapGuideXChanged();
    void isPlayingChanged(bool playing);
    void isPausedChanged(bool paused);
    void pausingChanged(bool pausing);
    void showDurationChanged(int showDuration);

private:
    void setPlaybackState(bool playing, bool paused);

    /** pausing follows the current Show: paused while it owes crossed work */
    void updatePausing();

    /** Track if cursor is interactively being moved during pause */
    bool m_cursorMovedDuringPause;

    /** Cached playback state for immediate UI updates */
    bool m_isPlaying;
    bool m_isPaused;
    bool m_pausing = false;

    /** Show selection without manual or recorder selection gates */
    void selectShow(int showId);

    /** A reference to the Show Function being edited */
    Show *m_currentShow;

    /** Flag that indicates if a Function should be stretched
     *  when the corresponding Show Item duration changes */
    bool m_stretchFunctions;

    /** Flag that indicates if the Show items should be
     *  snapped to the closest grid divisor */
    bool m_gridEnabled;

    /** Read-only mode (VDJ Perform) — blocks all mutations */
    bool m_readOnly = false;

    /** X position of the snap guide line (-1 = hidden) */
    double m_snapGuideX;

    /*********************************************************************
      * Time
      ********************************************************************/
public:
    /** Get/Set the Show time division */
    Show::TimeDivision timeDivision() const;
    void setTimeDivision(Show::TimeDivision division);
    int beatsDivision() const;

    /** True when item positions are stored in milliseconds (Time, VDJBeat),
     *  false for the beat-unit BPM modes (1000 == 1 beat) */
    bool timeBasedDivision() const;

    /** VDJBeat mode: beat grid and read-only POI markers of the current
     *  show's audio file, read live from the VirtualDJ database.xml.
     *  Nothing is copied into QLC+ data structures. */
    bool vdjGridValid() const;
    double vdjBeatPeriodMs() const;
    double vdjGridAnchorMs() const;
    QVariantList vdjPois() const;

    /** Sections of the song in this show, the offline audio analysis with the
     *  user's section edits, as {label, startMs, endMs, confidence, labelConfidence, edited} */
    QVariantList analysisSections() const;
    /** Re-read the song structure band, after the analysis files changed */
    void refreshAnalysisSections();

    /** The Song Director that creates the blocks of song Shows */
    void setSongDirector(SongDirector *director);

    /** The analysis folder the section band and Create song blocks read */
    void setAnalysisDir(const QString &dir);

    /** A section edit on the current Show: action "move_boundary", "relabel",
     *  "split", "merge", "reset" or "reset_all", section an index into
     *  analysisSections, timeMs in Show time. Empty when done, else why not */
    Q_INVOKABLE QString editSongSection(const QString &action, int section, int timeMs, const QString &label);

    /** The bar of the current Show's song analysis nearest to \a timeMs that lies
     *  strictly between \a afterMs and \a beforeMs (all Show time), as a section
     *  edit snaps; -1 when no bar is in between or the Show has no analysed song */
    Q_INVOKABLE double snapSongTime(double timeMs, double afterMs, double beforeMs);

    /** True when the current Show has its Song Director track */
    bool hasSongBlocks() const;
    /** Add the Song Director track with one block per analysed section */
    Q_INVOKABLE bool createSongBlocks();

    /** A drop of Functions at \a startTime on track \a trackIdx: when that is
     *  the Song Director track at a block, the Functions go into the block's
     *  Collection and true says no item is to be added */
    Q_INVOKABLE bool dropOnSongBlock(int trackIdx, int startTime, const QVariantList &idsList);

    /** {unsure, confidence, label} of the current Show's Song Director block
     *  that runs this Collection, empty for anything else */
    Q_INVOKABLE QVariantMap songBlockMark(quint32 functionId) const;

    /** Get/Set the show's own tempo (BPM) used to draw the editor beat grid.
     *  This is the SONG tempo (beats<->time conversion for authoring), distinct
     *  from the global playback BPM (InputOutputManager::bpmNumber). */
    int bpmNumber() const;
    void setBpmNumber(int bpmNumber);
    /** Return true if the current Show has any item on its tracks whose
     *  Function is beat (BPM) tempo based. Used to warn the user before
     *  switching the Show from a Time to a BPM based division, since doing
     *  so snaps those items' start/duration to the nearest whole beat
     *  (they may have been placed at an arbitrary fractional-beat pixel
     *  position while the Show was displaying a Time based ruler) */
    Q_INVOKABLE bool hasBeatBasedItems() const;
    /** Conversion from the ruler's unit to this item's authored unit. Zero means no BPM. */
    Q_INVOKABLE double itemUnitsPerTimelineUnit(ShowFunction *sf) const;

    /** Get/Set the current time scale of the Show Manager timeline */
    float timeScale() const;
    void setTimeScale(float timeScale);

    /** Get the size in pixels of the Show header time division */
    float tickSize() const;

    /** Get/Set the current time of the Show (aka cursor position) */
    int currentTime() const;
    void setCurrentTime(int currentTime);
    Q_INVOKABLE void requestSeek(int currentTime);

signals:
    void timeDivisionChanged(Show::TimeDivision division);
    void beatsDivisionChanged(int beatsDivision);
    void vdjGridChanged();
    void bpmNumberChanged(int bpmNumber);
    void timeScaleChanged(float timeScale);
    void tickSizeChanged(float tickSize);
    void currentTimeChanged(int currentTime);

private:
    /** Refresh the VDJ grid data for the current show (VDJBeat mode) */
    void updateVdjGrid();

    /** Lazily-populated VirtualDJ database access (VDJBeat mode) */
    VdjDatabaseReader m_vdjReader;
    EdmAnalysisReader m_analysisReader;
    QVariantList m_analysisSections;
    SongDirector *m_songDirector = nullptr;

    /** Grid + markers of the current show's audio file ('valid' false
     *  when not in VDJBeat mode or the song is not in the database) */
    VdjDatabaseReader::SongGrid m_vdjGrid;

    /** The current time scale of the Show Manager timeline */
    float m_timeScale;

    /** Remembered zoom (time scale) per marker mode, so switching
     *  Markers (Time <-> BPM) preserves each mode's zoom level */
    float m_timeScaleTime;
    float m_timeScaleBeats;

    /** Size in pixels of the Show Manager time division */
    float m_tickSize;

    /** The current time position of the Show in ms */
    int m_currentTime;

    /*********************************************************************
      * Tracks
      ********************************************************************/
public:
    /** Return a list of Track objects suitable for QML */
    QVariant tracks() const;

    /** Get/Set the selected track id */
    int selectedTrackId() const;
    void setSelectedTrackId(int id);

    /** Mute every track of the current Show except the one with the provided ID */
    Q_INVOKABLE void setTrackSolo(int trackId, bool solo);

    /** Set the mute state of the track with the provided ID */
    Q_INVOKABLE void setTrackMute(int trackId, bool mute);

    /** Guarded track mutations (QML must not write Track properties
     *  directly — direct writes would bypass the readOnly enforcement) */
    Q_INVOKABLE void setTrackName(Track *track, QString name);
    Q_INVOKABLE void setTrackMute(Track *track, bool mute);

    /** Move the track with the provided index in the provided direction */
    Q_INVOKABLE void moveTrack(int index, int direction);

    /** Delete the currently selected Show Track */
    Q_INVOKABLE void deleteSelectedTrack();

signals:
    void tracksChanged();
    void selectedTrackIdChanged(int id);

private:
    /** The index of the currently selected track */
    int m_selectedTrackId;

    /*********************************************************************
      * Show Items
      ********************************************************************/
public:
    /**
     * This enumeration instructs the UI how to interpret the data
     * stored in what previewData returns. It is a numeric
     * prefix before the time value
     */
    enum PreviewDrawType
    {
        RepeatingDuration = 0,
        FadeIn,
        StepDivider,
        FadeOut,
        AudioData
    };
    Q_ENUM(PreviewDrawType)

    /** Return the currently selected color for Show Items */
    QColor itemsColor() const;

    /** Set the color of the currently selected Show Items */
    void setItemsColor(QColor itemsColor);

    /** Add a new Item to the timeline.
     *  This happens when dragging an existing Function from the Function Manager.
     *  If the current Show is NULL, a new Show is created.
     *  If the provided $trackIdx is not valid, a new Track is created.
     *  If $sourceFunc is not NULL (e.g. when pasting), the created ShowFunction
     *  inherits its duration, color and lock state from it.
     */
    Q_INVOKABLE void addItems(QQuickItem *parent, int trackIdx, int startTime, QVariantList idsList,
                              ShowFunction *sourceFunc = nullptr);

    /** Add a Show item from an existing ShowFunction reference and Track Id */
    void addShowItem(ShowFunction *sf, quint32 trackId);

    /** Delete the currently selected show items */
    Q_INVOKABLE void deleteShowItems(QVariantList data);

    /** Delete the item referencing the provided ShowFunction from the QML view */
    void deleteShowItem(ShowFunction *sf);

    /** Rebuild the whole timeline from the current Show contents.
      * Used when Tracks are added/removed outside of the normal UI flow,
      * for example by an undo/redo action */
    void refreshView();

    /** Method invoked when moving an existing Show Item on the timeline.
     *  The new position is checked for overlapping against existing items on the
     *  provided $newTrackIdx. On overlapping, false is returned and the UI
     *  will bring back the Item to its original position.
     *  If there is enough space, then the item is (in case) removed from the
     *  $originalTrackIdx and moved into $newTrackIdx and true is returned.
     */
    Q_INVOKABLE bool checkAndMoveItem(ShowFunction *sf,  int originalTrackIdx,
                                      int newTrackIdx, int newStartTime);

    /** Move a ShowFunction item to the Track at $trackIdx.
     *  This is used to apply a track change coming from an undo/redo or
     *  from a connected network peer, where the UI didn't move the item */
    bool moveShowItemToTrack(ShowFunction *sf, int trackIdx);

    /** Set the start time of a ShowFunction item (if not overlapping) */
    Q_INVOKABLE bool setShowItemStartTime(ShowFunction *sf, int startTime);

    /** Set the duration of a ShowFunction item (if not overlapping) */
    Q_INVOKABLE bool setShowItemDuration(ShowFunction *sf, int duration);
    /** Apply a common real-time delta to the exact selection, or return a refusal reason. */
    Q_INVOKABLE QString shiftSelectedItems(int direction, double milliseconds, bool endpoint);

    /** Insert a time segment in a ShowFunction item, applying type-specific rules */
    Q_INVOKABLE bool insertShowItemTime(ShowFunction *sf, int length);

    /** Cut a time segment from a ShowFunction item, applying type-specific rules */
    Q_INVOKABLE bool cutShowItemTime(ShowFunction *sf, int length);

    /** Insert time at cursor position for all the items covering that position */
    Q_INVOKABLE bool insertTimeAtCursor(int length, int cursorTime);

    /** Cut time at cursor position for all the items covering that position */
    Q_INVOKABLE bool cutTimeAtCursor(int length, int cursorTime);

    /** Returns pixel X positions of all item edges (start + end) across all tracks,
     *  excluding the item with the given function ID */
    Q_INVOKABLE QVariantList getSnapEdges(quint32 excludeFuncId,
                                          double viewportLeft = -1, double viewportRight = -1) const;

    /** Returns the number of the currently selected Show items */
    int selectedItemsCount() const;

    /** Returns the number of Show items currently in the clipboard */
    int clipboardItemsCount() const;

    /** Get/Set multi selection mode for Show items */
    bool multipleSelection() const;
    void setMultipleSelection(bool multipleSelection);

    /** Add an item to the selection tracking list */
    Q_INVOKABLE void setItemSelection(int trackIdx, ShowFunction *sf, QQuickItem *item, bool selected, int keyModifiers);

    /** Deselect all the selected items at once */
    Q_INVOKABLE void resetItemsSelection();

    Q_INVOKABLE QVariantList selectedItemRefs() const;
    Q_INVOKABLE QStringList selectedItemNames() const;

    /** Returns true if at least one of the selected items is locked */
    Q_INVOKABLE bool selectedItemsLocked() const;

    /** Lock/Unlock all the currently selected items */
    Q_INVOKABLE void setSelectedItemsLock(bool lock);

    /**
     * Returns an array of values coupled as: PreviewDrawType, time value
     * The UI will render the lines according to their time value and their type
     */
    Q_INVOKABLE QVariantList previewData(Function *f) const;

    Q_INVOKABLE void copyToClipboard();
    /** Paste the clipboard items on the selected track at the cursor
     *  position. Returns false if no item could be pasted because of
     *  overlapping with the existing items */
    Q_INVOKABLE bool pasteFromClipboard();

protected slots:
    void slotTimeChanged(quint32 msec_time);
    void slotExternalTimeChanged(quint32 msec_time);
    void slotShowFinished();
    void slotShowStarted();
    void slotShowStopped();
    void slotCommandWorkDrained();

private:
    // Timeline mapping helpers
    quint32 itemRelativeTimeFromCursor(const ShowFunction *sf, int cursorTime) const;
    quint32 mapCursorToChaserTime(const ShowFunction *sf, Chaser *chaser, int cursorTime) const;

    // Chaser-specific helpers
    quint32 chaserStepDuration(Chaser *chaser, int index) const;
    int chaserStepIndexFromTime(Chaser *chaser, quint32 timeValue) const;
    bool setChaserStepDurationWithUndo(Chaser *chaser, int stepIndex, quint32 newDuration);
    void convertChaserCommonToPerStep(Chaser *chaser);

    // Timeline mutation helpers
    void setShowItemDurationWithUndo(ShowFunction *sf, int newDuration);
    bool moveAllItemsAfterCursor(int cursorTime, int delta);

    bool insertShowItemTimeAt(ShowFunction *sf, int length, int cursorTime);
    bool cutShowItemTimeAt(ShowFunction *sf, int length, int cursorTime);

    /** Check items overlapping for the given track, ShowFunction,
     *  start time and duration. Returns true if overlapping is
     *  detected, otherwise false */
    bool checkOverlapping(Track *track, ShowFunction *sourceFunc,
                          quint32 startTime, quint32 duration) const;

    /** Song Director (D16): a block item or the director track of the open Show,
     *  a block Collection of any song Show */
    bool isSongBlockItem(const ShowFunction *sf) const;
    bool isSongDirectorTrack(const Track *track) const;
    bool isSongBlockFunction(quint32 functionId) const;
    /** Locked by the user or a Song Director block: its time does not change by hand */
    bool isTimeFixed(const ShowFunction *sf) const;
    friend class ShowClipEditor;

signals:
    void itemsColorChanged(QColor itemsColor);
    void selectedItemsCountChanged(int count);
    void clipboardItemsCountChanged(int count);
    void multipleSelectionChanged();

    /** Notify the UI that the Function with the given $fid has been modified,
     *  so Show Items referencing it can repaint their preview lines */
    void functionChanged(quint32 fid);

private:
    /** The background color for Show Items */
    QColor m_itemsColor;

    /** Pre-cached QML component for quick item creation */
    QQmlComponent *siComponent;

    /** Holds the currently selected Show items */
    QList<SelectedShowItem> m_selectedItems;

    /** Flag to enable multi selection in Show items */
    bool m_multipleSelection;

    /** Holds the item currently ready for pasting */
    QList<SelectedShowItem> m_clipboard;

    WaveformImageProvider *m_waveformProvider;
};

#endif // SHOWMANAGER_H
