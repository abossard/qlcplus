/*
  Q Light Controller Plus - Test Unit
  showrunner_test.h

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

#ifndef SHOWRUNNER_TEST_H
#define SHOWRUNNER_TEST_H

#include <QObject>

class Doc;
class Show;
class Track;
class Scene;
class Fixture;

class ShowRunner_Test final : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanupTestCase();
    void initRunner();
    void intensity();
    void stopRunner();
    void sameFunctionConsecutiveItems();
    void sameFunctionOverlappingItems();
    void differentFunctionsConsecutiveItems();
    void beatItemsWhenStartingMidway_data();
    void beatItemsWhenStartingMidway();

    // External sync tests (C1-C4)
    void externalSyncDoesNotAutoIncrement();
    void externalSyncStartsFunctions();
    void externalSyncForwardJump();
    void externalSyncBackwardSeek();
    void localSeek_data();
    void localSeek();
    void localSeekReusesActiveFunction_data();
    void localSeekReusesActiveFunction();
    void localSeekPreservesOtherOwner();
    void localSeekDoesNotOverrideExternalControl();
    void seekKeepsWhatIsActiveAtTheTarget_data();
    void seekKeepsWhatIsActiveAtTheTarget();
    void seekRestartsAudioAtTheTarget();
    void seekRestartsWhatItDoesNotKeep_data();
    void seekRestartsWhatItDoesNotKeep();
    void seekJudgesBeatClipsOnTheClockThatPlaysThem();

    // The GUI never reaches the runner: the timer thread takes its settings once per tick
    void syncSourceChangeAppliesOnNextTick_data();
    void syncSourceChangeAppliesOnNextTick();
    void trackIntensityAppliesOnNextTick_data();
    void trackIntensityAppliesOnNextTick();
    void trackIntensityCopyFollowsTheAttributes_data();
    void trackIntensityCopyFollowsTheAttributes();
    void trackIntensityFollowsItsTrack_data();
    void trackIntensityFollowsItsTrack();

    // Beat-clock fallback tests (no global beat source -> run at song BPM)
    void internalBeatClockUsesSongBpm();
    void internalBeatClockScalesWithSongBpm();
    void mixedTimelines_data();
    void mixedTimelines();
    void timeOnlyCursor_data();
    void timeOnlyCursor();
    void resumeMixedTimelines_data();
    void resumeMixedTimelines();
    void externalMixedTimeline_data();
    void externalMixedTimeline();
    void nativeAudioSuppression_data();
    void nativeAudioSuppression();
    void pausedPerformAdoptionKeepsAudioPaused();
    void pausedShowStopResumesNothing_data();
    void pausedShowStopResumesNothing();
    void nativeAudioNormalStopPreservesFade();

    // Command track playback (C14-7..C14-13, C14-16)
    void commandPlaybackAppliesAuthoredOrder();
    void commandCollectionControlsItsChildren();
    void commandExternalAdvanceAppliesCrossedEvents_data();
    void commandExternalAdvanceAppliesCrossedEvents();
    void commandExternalBackwardRollsBackItsWindow();
    void commandStopReleasesOnlyShowOwner();
    void commandStopRetiresSupersededClipDeadline();
    void commandForwardSeekPlaysCrossedCommands();
    void commandLiveInputDoesNotEchoButLoopReplays();
    void commandLiveInputAfterAMoveBackDoesNotEcho_data();
    void commandLiveInputAfterAMoveBackDoesNotEcho();
    void commandExtentAndRecordingKeepAlive_data();
    void commandExtentAndRecordingKeepAlive();
    void commandIntensityAfterNaturalCompletion();
    void commandIntensityOnManuallyStoppedTarget();
    void commandPositionFollowsTransport_data();
    void commandPositionFollowsTransport();
    void commandLiveMarkSuppressesOnlyItsOwnEvent();
    void commandLiveIdsNeedTheirTraversal_data();
    void commandLiveIdsNeedTheirTraversal();

    // GPT runtime review: confirmed defects, expected red until fixed
    void commandIntensityIgnoresRecycledOverrideId();
    void commandIntensityIgnoresStaleClipQueueEntry();
    void commandSuppressedLiveStopRetiresClipDeadline();

    // Live editing: occurrence no-echo, whole snapshots, crossed work untouched
    void commandLiveOccurrenceAfterEdit_data();
    void commandLiveOccurrenceAfterEdit();
    void commandLiveStopMovedAhead_data();
    void commandLiveStopMovedAhead();
    void commandLiveStopRetiresOnce_data();
    void commandLiveStopRetiresOnce();
    void commandEditWhilePlaying_data();
    void commandEditWhilePlaying();
    void commandEditKeepsCrossedWork_data();
    void commandEditKeepsCrossedWork();
    void commandEditKeepsSettlingWork_data();
    void commandEditKeepsSettlingWork();

    // Function receipts judge native state, whatever the arming order
    void functionReceiptSeesStartThatAlreadyFinished();
    void functionReceiptStopCompletesWhenAnotherOwnerRestarts();
    void functionReceiptShowDeletedWhilePending();
    void functionReceiptCauseEndedBeforeArming();

    // Without a GUI executor VC records drop as before, legacy work and the end run
    void commandControlRecordWithoutExecutorIsDropped();
    void commandCancelledPublicationDropsLegacyRemainder_data();
    void commandCancelledPublicationDropsLegacyRemainder();

    void commandForwardSeekWithoutExecutorPlaysLegacyValues();

    // Play from a cursor replays no history; a requested forward jump plays its
    // crossed interval serially through native dispatch
    void commandPlayFromCursorReplaysNoHistory_data();
    void commandPlayFromCursorReplaysNoHistory();
    void commandJumpSettlesLegacyStartStop_data();
    void commandJumpSettlesLegacyStartStop();
    void commandTraversalBoundaries_data();
    void commandTraversalBoundaries();
    void commandJumpStopEndsDestinationClip();
    void commandCancelledJumpRunsNoLegacyRemainder_data();
    void commandCancelledJumpRunsNoLegacyRemainder();
    void commandJumpNaturalEndDrains();

    // Pause settles already crossed work without advancing
    void commandPausedDrainsCrossedWork_data();
    void commandPausedDrainsCrossedWork();
    void commandCrossedWorkVisibleBeforeItsFirstOperation();
    void pauseReachesClipsOnTheTimerThread();
    void commandIgnoredSeekStrandsNothing_data();
    void commandIgnoredSeekStrandsNothing();

    // C1: seeks without history catch-up
    void commandJumpDispatchesOnlyItsWindow_data();
    void commandJumpDispatchesOnlyItsWindow();
    void commandBackwardRollsBackOwnLegacyEffects_data();
    void commandBackwardRollsBackOwnLegacyEffects();

    // DJSET: a clip plays its Function through its automation; a nested Show
    // follows the clip's clock, level and dominance
    void nestedShowFollowsThePositionMap_data();
    void nestedShowFollowsThePositionMap();
    void externalClipsWaitForTheFirstSample();
    void beatClipDrivesNestedShowInMilliseconds();
    void defaultNestedDurationPlaysLateCommands();
    void sharedNestedShowRestoresAfterLastParent_data();
    void sharedNestedShowRestoresAfterLastParent();
    void nestedShowGetsItsSettingsBack_data();
    void nestedShowGetsItsSettingsBack();
    void parentSeekOnlyMovesTheNestedClock_data();
    void parentSeekOnlyMovesTheNestedClock();
    void parentJumpIntoAnotherClipKeepsTheNestedShow_data();
    void parentJumpIntoAnotherClipKeepsTheNestedShow();
    void nestedShowLevelAndDominance_data();
    void nestedShowLevelAndDominance();
    void laterClipTakesOverTheNestedShow_data();
    void laterClipTakesOverTheNestedShow();
    void dominantDeckDrivesOverlappingNestedShow();
    void masterIntensityScalesEveryTrack_data();
    void masterIntensityScalesEveryTrack();
    void nonDominantShowReplaysNoCommands_data();
    void nonDominantShowReplaysNoCommands();
    void otherClipsStartAtTheInPoint_data();
    void otherClipsStartAtTheInPoint();
    void envelopeDrivesOtherClipsIntensity_data();
    void envelopeDrivesOtherClipsIntensity();
    void clipLevelSurvivesBackToBackRestart_data();
    void clipLevelSurvivesBackToBackRestart();
    void clipLevelLeavesAnotherOwnersFunction_data();
    void clipLevelLeavesAnotherOwnersFunction();
    void clipLevelLeavesAVcAdjustment_data();
    void clipLevelLeavesAVcAdjustment();
    void sharedClipFunctionTakesTheLevelOfTheShowStillPlayingIt_data();
    void sharedClipFunctionTakesTheLevelOfTheShowStillPlayingIt();
    void sharedClipLevelFollowsTheLatestShowStillPlayingIt_data();
    void sharedClipLevelFollowsTheLatestShowStillPlayingIt();
    void clipLevelFromTheFirstFrame_data();
    void clipLevelFromTheFirstFrame();
    void commandIntensityMultipliesTheClipLevel_data();
    void commandIntensityMultipliesTheClipLevel();
    void commandIntensityOfOtherOwners_data();
    void commandIntensityOfOtherOwners();
    void regainPutsBackTheTrackState_data();
    void regainPutsBackTheTrackState();
    void regainCollapsesCrossedStartStop_data();
    void regainCollapsesCrossedStartStop();
    void nestedAudioFollowsTheParentSetting_data();
    void nestedAudioFollowsTheParentSetting();
    void nestedShowAnotherOwnerRestartedIsLeftAlone_data();
    void nestedShowAnotherOwnerRestartedIsLeftAlone();
    void nestedShowCommandStartedThenClippedAgain();
    void nestedShowTakenOverKeepsEveryClip();
    void commandIntensityAcrossClipBoundaries_data();
    void commandIntensityAcrossClipBoundaries();
    void deckPauseHoldsTheNestedShow_data();
    void deckPauseHoldsTheNestedShow();
    void stoppedPausedShowLeavesASharedFunctionPaused_data();
    void stoppedPausedShowLeavesASharedFunctionPaused();
    void pausedFunctionStoppedAndStartedRuns_data();
    void pausedFunctionStoppedAndStartedRuns();
    void nestedShowEndedInItsClipPlaysAgain_data();
    void nestedShowEndedInItsClipPlaysAgain();

private:
    Scene *createScene();
    Show *createShow(quint32 fid1, quint32 start1, quint32 fid2, quint32 start2, bool sameTrack);
    int runningTicks(Show *show, Scene *scene, quint32 from, quint32 to, quint32 until);

    Doc *m_doc;
    Fixture *m_fixture;
    Show *m_show;
    Track *m_track;
    Scene *m_scene;
};

#endif
