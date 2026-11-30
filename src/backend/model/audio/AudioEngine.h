#pragma once

#include <QObject>
#include "miniaudio.h"

class AudioEngine : public QObject {
    Q_OBJECT
    Q_PROPERTY(float musicVolume READ musicVolume WRITE setMusicVolume NOTIFY musicVolumeChanged)
    Q_PROPERTY(float soundEffectVolume READ soundEffectVolume WRITE setSoundEffectVolume NOTIFY soundEffectVolumeChanged)

public:
    static AudioEngine& instance();

    ma_engine* engine() { return m_ready ? &m_engine : nullptr; }
    ma_sound_group* musicGroup() { return m_ready ? &m_musicGroup : nullptr; }
    ma_sound_group* soundEffectGroup() { return m_ready ? &m_soundEffectGroup : nullptr; }

    bool isReady() const { return m_ready; }

    float musicVolume() const { return m_musicVolume; }
    void setMusicVolume(float volume);

    float soundEffectVolume() const { return m_soundEffectVolume; }
    void setSoundEffectVolume(float volume);

public slots:
    void suspendEngine();
    void resumeEngine();

signals:
    void musicVolumeChanged();
    void soundEffectVolumeChanged();

private:
    explicit AudioEngine(QObject* parent = nullptr);
    ~AudioEngine() override;

    ma_engine m_engine {};
    ma_sound_group m_musicGroup {};
    ma_sound_group m_soundEffectGroup {};
    bool m_ready = false;

    float m_musicVolume = 1.0f;
    float m_soundEffectVolume = 1.0f;
};
