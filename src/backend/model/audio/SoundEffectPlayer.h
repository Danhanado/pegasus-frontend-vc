#pragma once

#include <QObject>
#include <QUrl>

#include "miniaudio.h"

class SoundEffectPlayer : public QObject{
    Q_OBJECT
    Q_PROPERTY(QUrl source READ source WRITE setSource NOTIFY sourceChanged)
    Q_PROPERTY(float volume READ volume WRITE setVolume NOTIFY volumeChanged)
    //Q_PROPERTY(bool playing READ isPlaying NOTIFY playingChanged)


public:
    explicit SoundEffectPlayer(QObject* parent = nullptr);
    ~SoundEffectPlayer();

    QUrl source() const { return m_source; }
    void setSource(const QUrl& url);

    float volume() const { return m_volume; }
    void setVolume(float volume);

    //bool isPlaying();

    Q_INVOKABLE void play();
    Q_INVOKABLE void stop();


signals:
    void sourceChanged();
    void volumeChanged();
    //void playingChanged();


private:
    void unload();

    ma_sound m_sound {};
    bool m_ready = false;
    QUrl m_source;
    float m_volume = 1.0f;
};
