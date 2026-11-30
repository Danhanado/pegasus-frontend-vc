#include "AudioEngine.h"
#include <QDebug>
#include <QGuiApplication>

AudioEngine& AudioEngine::instance(){
    static AudioEngine s_instance;
    return s_instance;
}

AudioEngine::AudioEngine(QObject* parent)
    : QObject(parent)
{
    if (ma_engine_init(nullptr, &m_engine) != MA_SUCCESS) {
        qWarning() << "AudioEngine: Failed to initialise miniaudio";
        return;
    }

    if (ma_sound_group_init(&m_engine, 0, nullptr, &m_musicGroup) != MA_SUCCESS ||
        ma_sound_group_init(&m_engine, 0, nullptr, &m_soundEffectGroup) != MA_SUCCESS) {
        qWarning() << "AudioEngine: Failed to initialise sound groups";
        ma_engine_uninit(&m_engine);
        return;
    }

    m_ready = true;

    if (qApp) {
        connect(qApp, &QGuiApplication::applicationStateChanged, this, [this](Qt::ApplicationState state) {
            if (state == Qt::ApplicationActive)
                resumeEngine();
            else
                suspendEngine();
        });
    }
}

AudioEngine::~AudioEngine(){
    if (m_ready) {
        ma_sound_group_uninit(&m_soundEffectGroup);
        ma_sound_group_uninit(&m_musicGroup);
        ma_engine_uninit(&m_engine);
        m_ready = false;
    }
}

void AudioEngine::setMusicVolume(float volume){
    const float clamped = qBound(0.0f, volume, 1.0f);
    if (qFuzzyCompare(m_musicVolume, clamped))
        return;

    m_musicVolume = clamped;
    if (m_ready)
        ma_sound_group_set_volume(&m_musicGroup, m_musicVolume);
    emit musicVolumeChanged();
}

void AudioEngine::setSoundEffectVolume(float volume){
    const float clamped = qBound(0.0f, volume, 1.0f);
    if (qFuzzyCompare(m_soundEffectVolume, clamped))
        return;

    m_soundEffectVolume = clamped;
    if (m_ready)
        ma_sound_group_set_volume(&m_soundEffectGroup, m_soundEffectVolume);
    emit soundEffectVolumeChanged();
}

void AudioEngine::suspendEngine(){
    if (m_ready)
        ma_engine_stop(&m_engine);
}

void AudioEngine::resumeEngine(){
    if (m_ready)
        ma_engine_start(&m_engine);
}
