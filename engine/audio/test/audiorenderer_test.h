/*
  Q Light Controller Plus - Unit test
  audiorenderer_test.h

  Copyright (c) QLC+ contributors

  Licensed under the Apache License, Version 2.0 (the "License");
*/

#ifndef AUDIORENDERER_TEST_H
#define AUDIORENDERER_TEST_H

#include <QObject>

class AudioRenderer_Test final : public QObject
{
    Q_OBJECT

private slots:
    void negativeDecoderReadIsTerminal();
    void negativeBackendWriteIsTerminal();
    void concurrentControlUpdatesRemainSafe();
    void stopWaitsForAnActiveDecoderRead();
    void runningAudioRefusesSourceReplacement();
};

#endif
