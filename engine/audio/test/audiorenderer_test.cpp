/*
  Q Light Controller Plus - Unit test
  audiorenderer_test.cpp

  Copyright (c) QLC+ contributors

  Licensed under the Apache License, Version 2.0 (the "License");
*/

#include "audiorenderer_test.h"
#include "audiodecoder.h"
#include "audiorenderer.h"
#include "audio.h"
#include "doc.h"
#include "mastertimer.h"

#include <QScopeGuard>
#include <QSemaphore>
#include <QtTest>
#include <atomic>
#include <cstring>
#include <thread>

namespace
{

class ProbeDecoder final : public AudioDecoder
{
public:
    enum class Mode
    {
        Bytes,
        Negative,
        Blocking,
    };

    explicit ProbeDecoder(Mode mode)
        : m_mode(mode)
    {
        configure(48000, 2, PCM_S16LE);
    }

    AudioDecoder *createCopy() override { return new ProbeDecoder(m_mode); }
    int priority() const override { return 0; }
    QStringList supportedFormats() override { return {QStringLiteral("probe")}; }
    bool initialize(const QString &) override { return true; }
    qint64 totalTime() override { return 1000; }
    void seek(qint64) override {}
    int bitrate() override { return 0; }

    qint64 read(char *data, qint64 maxSize) override
    {
        ++reads;
        if (m_mode == Mode::Negative)
            return -1;
        if (m_mode == Mode::Blocking)
        {
            entered.release();
            released.acquire();
            return 0;
        }
        std::memset(data, 0, qMin(maxSize, qint64(512)));
        return qMin(maxSize, qint64(512));
    }

    std::atomic_int reads{0};
    QSemaphore entered;
    QSemaphore released;

private:
    Mode m_mode;
};

class ProbeRenderer final : public AudioRenderer
{
public:
    bool initialize(quint32, int, AudioFormat) override { return true; }
    qint64 latency() const override { return 0; }
    void drain() override {}
    void reset() override {}
    void suspend() override {}
    void resume() override {}

    std::atomic_int writes{0};
    std::atomic_bool negativeSize{false};
    std::atomic<qint64> largestWrite{0};

    void rejectWrites(bool reject)
    {
        m_reject.store(reject, std::memory_order_release);
    }

protected:
    qint64 writeAudio(unsigned char *, qint64 maxSize) override
    {
        ++writes;
        if (maxSize < 0)
            negativeSize.store(true, std::memory_order_relaxed);
        qint64 largest = largestWrite.load(std::memory_order_relaxed);
        while (largest < maxSize &&
               !largestWrite.compare_exchange_weak(largest, maxSize, std::memory_order_relaxed))
        {
        }
        return m_reject.load(std::memory_order_acquire) ? -1 : maxSize;
    }

private:
    std::atomic_bool m_reject{false};
};

}

void AudioRenderer_Test::negativeDecoderReadIsTerminal()
{
    ProbeDecoder decoder(ProbeDecoder::Mode::Negative);
    ProbeRenderer renderer;
    renderer.setDecoder(&decoder);
    renderer.setUserStop(false);
    renderer.start();
    const auto stop = qScopeGuard([&]() { renderer.stop(); });

    QTRY_VERIFY_WITH_TIMEOUT(decoder.reads.load() > 0, 1000);
    QTRY_VERIFY_WITH_TIMEOUT(renderer.isEos(), 1000);
    QCOMPARE(renderer.writes.load(), 0);
    QVERIFY(!renderer.negativeSize.load());
}

void AudioRenderer_Test::negativeBackendWriteIsTerminal()
{
    ProbeDecoder decoder(ProbeDecoder::Mode::Bytes);
    ProbeRenderer renderer;
    renderer.rejectWrites(true);
    renderer.setDecoder(&decoder);
    renderer.setUserStop(false);
    renderer.start();
    const auto stop = qScopeGuard([&]() { renderer.stop(); });

    QTRY_VERIFY_WITH_TIMEOUT(renderer.writes.load() > 0, 1000);
    QTRY_VERIFY_WITH_TIMEOUT(renderer.isEos(), 1000);
    QCOMPARE(renderer.writes.load(), 1);
    QCOMPARE(renderer.largestWrite.load(), 512);
    QVERIFY(!renderer.negativeSize.load());
}

void AudioRenderer_Test::concurrentControlUpdatesRemainSafe()
{
    ProbeDecoder decoder(ProbeDecoder::Mode::Bytes);
    ProbeRenderer renderer;
    renderer.setDecoder(&decoder);
    renderer.setUserStop(false);
    renderer.start();
    const auto stop = qScopeGuard([&]() { renderer.stop(); });

    for (int i = 0; i < 2000; ++i)
    {
        renderer.adjustIntensity((i % 100) / 100.0);
        renderer.setLooped(i % 2);
        renderer.setFadeIn(1000);
        renderer.setFadeOut(1000);
        QVERIFY(renderer.isLooped() == bool(i % 2));
        QVERIFY(!renderer.isEos());
    }

    renderer.stop();
}

void AudioRenderer_Test::stopWaitsForAnActiveDecoderRead()
{
    ProbeDecoder decoder(ProbeDecoder::Mode::Blocking);
    ProbeRenderer renderer;
    renderer.setDecoder(&decoder);
    renderer.setUserStop(false);
    renderer.start();
    const auto cleanup = qScopeGuard([&]() {
        decoder.released.release();
        renderer.stop();
    });
    QTRY_VERIFY_WITH_TIMEOUT(decoder.reads.load() > 0, 1000);
    QVERIFY(decoder.entered.tryAcquire());

    std::atomic_bool stopped{false};
    std::thread stopThread([&]() {
        renderer.stop();
        stopped.store(true, std::memory_order_release);
    });
    QTest::qWait(20);
    QVERIFY(!stopped.load(std::memory_order_acquire));
    decoder.released.release();
    stopThread.join();

    QVERIFY(stopped.load(std::memory_order_acquire));
    QVERIFY(!renderer.isRunning());
}

void AudioRenderer_Test::runningAudioRefusesSourceReplacement()
{
    Doc doc(nullptr, 1);
    Audio *audio = new Audio(&doc);
    QVERIFY(doc.addFunction(audio));
    audio->start(doc.masterTimer(), FunctionParent::master());

    QVERIFY(audio->isRunning() || doc.masterTimer()->isStartQueued(audio));
    QVERIFY(!audio->setSourceFileName(QStringLiteral("/tmp/qlc-audio-replacement.wav")));
    QVERIFY(audio->getSourceFileName().isEmpty());

    QVERIFY(audio->stopAndWait());
}

QTEST_GUILESS_MAIN(AudioRenderer_Test)
