/*
  Q Light Controller Plus
  audiorenderer.cpp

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

#include <QDebug>
#include <QMutexLocker>

#include "audiorenderer.h"
#include "qlcmacros.h"

AudioRenderer::AudioRenderer (QObject* parent)
    : QThread (parent)
    , m_looped(false)
    , m_fadeStep(0.0)
    , m_userStop(true)
    , m_pause(false)
    , m_isEos(false)
    , m_intensity(1.0)
    , m_currentIntensity(1.0)
    , m_adec(NULL)
    , audioDataRead(0)
    , pendingAudioBytes(0)
{
}

void AudioRenderer::setDecoder(AudioDecoder *adec)
{
    m_adec = adec;
}

void AudioRenderer::adjustIntensity(qreal fraction)
{
    QMutexLocker locker(&m_controlMutex);
    m_intensity = CLAMP(fraction, 0.0, 1.0);
}

bool AudioRenderer::isLooped() const
{
    QMutexLocker locker(&m_controlMutex);
    return m_looped;
}

void AudioRenderer::setLooped(bool looped)
{
    QMutexLocker locker(&m_controlMutex);
    m_looped = looped;
}

bool AudioRenderer::isEos() const
{
    return m_isEos.load(std::memory_order_acquire);
}

bool AudioRenderer::backendDrainedAtEos() const
{
    return true;
}

/*********************************************************************
 * Fade sequences
 *********************************************************************/

void AudioRenderer::setFadeIn(uint fadeTime)
{
    QMutexLocker locker(&m_controlMutex);
    m_fadeStep = 0;
    m_currentIntensity = 1.0;

    if (fadeTime == 0 || m_adec == NULL)
        return;

    quint32 sampleRate = m_adec->audioParameters().sampleRate();
    int channels = m_adec->audioParameters().channels();
    qreal stepsCount = (qreal)fadeTime * ((qreal)(sampleRate * channels) / 1000);
    m_fadeStep = m_intensity / stepsCount;
    m_currentIntensity = 0;

#ifdef AUDIO_DEBUG
    qDebug() << Q_FUNC_INFO << "stepsCount:" << stepsCount << ", fadeStep:" << m_fadeStep;
#endif
}

void AudioRenderer::setFadeOut(uint fadeTime)
{
    if (fadeTime == 0 || m_adec == NULL)
        return;

    quint32 sampleRate = m_adec->audioParameters().sampleRate();
    int channels = m_adec->audioParameters().channels();
    qreal stepsCount = (qreal)fadeTime * ((qreal)(sampleRate * channels) / 1000);
    QMutexLocker locker(&m_controlMutex);
    m_fadeStep = -(m_intensity / stepsCount);
    m_currentIntensity = m_intensity;

#ifdef AUDIO_DEBUG
    qDebug() << Q_FUNC_INFO << "stepsCount:" << stepsCount << ", fadeStep:" << m_fadeStep;
#endif
}

void AudioRenderer::stop()
{
    setUserStop(true);
    requestInterruption();
    wait();
    QMutexLocker locker(&m_controlMutex);
    m_intensity = 1.0;
    m_currentIntensity = 1.0;
}

void AudioRenderer::setUserStop(bool stop)
{
    m_userStop.store(stop, std::memory_order_release);
}


/*********************************************************************
 * Thread functions
 *********************************************************************/

void AudioRenderer::run()
{
    qint64 audioDataWritten;
    audioDataRead = 0;
    bool sourceEofReached = false;
#ifdef AUDIO_DEBUG
    quint32 eosWaitCycles = 0;
#endif

    int sampleSize = m_adec->audioParameters().sampleSize();
    if (sampleSize > 2)
        sampleSize = 2;
    sampleSize = qMax(1, sampleSize);

    while (!m_userStop.load(std::memory_order_acquire) && !isInterruptionRequested())
    {
        QMutexLocker locker(&m_mutex);

        if (m_pause.load(std::memory_order_acquire) == false &&
            m_isEos.load(std::memory_order_acquire) == false)
        {
            if (pendingAudioBytes == 0)
            {
                audioDataRead = m_adec->read((char *)audioData, 8192);
                if (audioDataRead < 0)
                {
                    m_isEos.store(true, std::memory_order_release);
                    setUserStop(true);
                    continue;
                }
                if (audioDataRead == 0)
                {
                    const bool looped = isLooped();
                    if (looped)
                    {
                        m_adec->seek(0);
                        continue;
                    }
                    else
                    {
                        if (sourceEofReached == false)
                        {
                            sourceEofReached = true;
#ifdef AUDIO_DEBUG
                            qDebug() << "[AudioRenderer] decoder EOF reached, waiting for backend drain";
#endif
                        }

                        if (backendDrainedAtEos())
                        {
#ifdef AUDIO_DEBUG
                            qDebug() << "[AudioRenderer] backend drained, setting EOS";
#endif
                            m_isEos.store(true, std::memory_order_release);
                        }
                        else
                        {
#ifdef AUDIO_DEBUG
                            eosWaitCycles++;
                            if ((eosWaitCycles % 100) == 0)
                                qDebug() << "[AudioRenderer] waiting EOS drain..." << eosWaitCycles;
#endif
                            usleep(5000);
                        }
                    }
                }
                {
                    QMutexLocker control(&m_controlMutex);
                    if (m_intensity != 1.0 || m_fadeStep != 0)
                    {
                        for (int i = 0; i + sampleSize <= audioDataRead; i += sampleSize)
                        {
                            qreal scaleFactor = m_intensity;
                            if (m_fadeStep != 0)
                            {
                                m_currentIntensity += m_fadeStep;
                                scaleFactor = m_currentIntensity;
                                if ((m_fadeStep > 0 && m_currentIntensity >= m_intensity) ||
                                    (m_fadeStep < 0 && m_currentIntensity <= 0))
                                    m_fadeStep = 0;
                            }
                            if (sampleSize >= 2)
                            {
                                short sample = ((short)audioData[i + 1] << 8) + (short)audioData[i];
                                sample *= scaleFactor;
                                audioData[i + 1] = (sample >> 8) & 0x00FF;
                                audioData[i] = sample & 0x00FF;
                            }
                            else
                                audioData[i] = (unsigned char)((char)audioData[i] * scaleFactor);
                        }
                    }
                }
                audioDataWritten = writeAudio(audioData, audioDataRead);
                if (audioDataWritten < 0)
                {
                    pendingAudioBytes = 0;
                    m_isEos.store(true, std::memory_order_release);
                    setUserStop(true);
                    continue;
                }
                audioDataWritten = qMin(audioDataWritten, audioDataRead);
                if (audioDataWritten < audioDataRead)
                {
                    pendingAudioBytes = audioDataRead - audioDataWritten;
                    usleep(15000);
                }
                bool fadedOut = false;
                {
                    QMutexLocker control(&m_controlMutex);
                    fadedOut = m_currentIntensity <= 0;
                }
                if (fadedOut)
                    setUserStop(true);
            }
            else
            {
                audioDataWritten = writeAudio(audioData + (audioDataRead - pendingAudioBytes), pendingAudioBytes);
                if (audioDataWritten < 0)
                {
                    pendingAudioBytes = 0;
                    m_isEos.store(true, std::memory_order_release);
                    setUserStop(true);
                    continue;
                }
                audioDataWritten = qMin(audioDataWritten, pendingAudioBytes);
                pendingAudioBytes -= audioDataWritten;
                if (audioDataWritten == 0)
                    usleep(15000);
            }
        }
        else
        {
            usleep(15000);
        }
    }

#ifdef AUDIO_DEBUG
    qDebug() << "Audio renderer thread stopped";
#endif

    reset();
}

