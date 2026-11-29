#include "SoundEffectPlayer.h"
#include "AudioEngine.h"

#include <QByteArray>
#include <QDebug>
#include <QtGlobal>
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QUrl>


SoundEffectPlayer::SoundEffectPlayer(QObject* parent)
    : QObject(parent)
{
}

SoundEffectPlayer::~SoundEffectPlayer(){
    unload();
}


void SoundEffectPlayer::unload(){
    if (!m_ready){return;}
    ma_sound_stop(&m_sound);
    if (AudioEngine::instance().isReady())
        ma_sound_uninit(&m_sound);

    m_ready = false;
}

void SoundEffectPlayer::setSource(const QUrl& url){
    if (m_source == url){return;}

    m_source = url;
    emit sourceChanged();

    unload();

    auto& audio = AudioEngine::instance();
    if (!audio.isReady() || m_source.isEmpty())
        return;

    const QString localPath = m_source.toLocalFile();
    if (!QFileInfo::exists(localPath)) {
        qWarning() << "SfxPlayer: file does not exist:" << localPath;
        return;
    }

    const QByteArray encodedPath = localPath.toUtf8();
    const ma_uint32 flags = MA_SOUND_FLAG_DECODE | MA_SOUND_FLAG_NO_SPATIALIZATION | MA_SOUND_FLAG_NO_PITCH;

    if (ma_sound_init_from_file(audio.engine(), encodedPath.constData(), flags, audio.soundEffectGroup(), nullptr, &m_sound) != MA_SUCCESS) {
        qWarning() << "SfxPlayer: failed to load:" << localPath;
        return;
    }

    m_ready = true;
    ma_sound_set_volume(&m_sound, m_volume);
}

void SoundEffectPlayer::setVolume(float volume)
{
    const float clamped = qBound(0.0f, volume, 1.0f);
    if (qFuzzyCompare(m_volume, clamped)){return;}

    m_volume = clamped;
    if (m_ready)
        ma_sound_set_volume(&m_sound, m_volume);
    emit volumeChanged();
}

void SoundEffectPlayer::play(){
    if (!AudioEngine::instance().isReady() || !m_ready){return;}
    ma_sound_seek_to_pcm_frame(&m_sound, 0);
    ma_sound_start(&m_sound);
}

void SoundEffectPlayer::stop(){
    if (m_ready)
        ma_sound_stop(&m_sound);
}