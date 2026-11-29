
#pragma once

#include <QObject>
#include <QString>
#include <QTimer>

#include "miniaudio.h"

class AudioPlayer : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool isPlaying READ isPlaying NOTIFY isPlayingChanged)

public:
    explicit AudioPlayer(QObject* parent = nullptr);
    ~AudioPlayer();

    Q_INVOKABLE void loadMusic(const QUrl& filePath, float volume);
    Q_INVOKABLE void playMusic(bool fromStart = true);
    Q_INVOKABLE void stopMusic();
    Q_INVOKABLE void setMusicVolume(float volume);
    Q_INVOKABLE void fadeOutMusic(int duration);

    bool isPlaying();

    Q_INVOKABLE void suspendEngine();
    Q_INVOKABLE void resumeEngine();


signals:
    void isPlayingChanged();


private:
    ma_engine m_engine;
    ma_decoder m_decoder;
    ma_sound m_music;

    enum class AudioFormat {
        Unknown,
        Ogg,
        Wav,
        Flac,
        Mp3
    };

    QString m_themeDir;
    QString m_musicPath;
    QByteArray m_musicFile;
    QTimer m_fadeTimer;
    bool m_isFadingOut = false;

    bool m_engineReady;
    bool m_musicReady;
    bool m_playing;

    float m_musicVolume = 1.0f;
    int m_loopStart = 0;
    int m_loopEnd;
    int m_loopLength = 0;

    AudioFormat detectMusicFormat(const QByteArray& fileHeader ) const;
    void setLoop(const QByteArray& musicFile, ma_decoder* decoder);
    void setOggLoop(const QByteArray& musicFile, ma_decoder* decoder);
};
