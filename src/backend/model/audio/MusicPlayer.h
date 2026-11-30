#pragma once

#include <QObject>
#include <QString>
#include <QTimer>
#include <QUrl>
#include <QFile>
#include <QtEndian>

#include "miniaudio.h"

class MusicPlayer : public QObject{
    Q_OBJECT
    Q_PROPERTY(QUrl source READ source WRITE setSource NOTIFY sourceChanged)
    Q_PROPERTY(float volume READ volume WRITE setVolume NOTIFY volumeChanged)
    Q_PROPERTY(bool playing READ isPlaying NOTIFY isPlayingChanged)

public:
    explicit MusicPlayer(QObject* parent = nullptr);
    ~MusicPlayer();

    Q_INVOKABLE void load();
    Q_INVOKABLE void play(bool fromStart = true);
    Q_INVOKABLE void stop();
    Q_INVOKABLE void fadeOut(int duration = 500);

    bool isPlaying();
    QUrl source() const { return m_source; }
    void setSource(const QUrl& url);

    float volume() const { return m_volume; }
    void setVolume(float volume);


signals:
    void sourceChanged();
    void volumeChanged();
    void loopChanged();
    void isPlayingChanged();


private:
    ma_decoder m_decoder {};
    ma_sound m_music {};
    void unload();

    enum class AudioFormat {
        Unknown,
        Ogg,
        Wav,
        Flac,
        Mp3
    };

    QUrl m_source;
    QString m_musicPath;
    QByteArray m_musicFile;
    QTimer m_fadeTimer;
    bool m_isFadingOut = false;

    bool m_musicReady = false;
    bool m_playing;

    float m_volume = 1.0f;
    bool m_loop = true;
    int m_loopStart = 0;
    int m_loopEnd;
    int m_loopLength = 0;

    AudioFormat detectMusicFormat(const QByteArray& fileHeader) const;
    void setLoop(const QByteArray& musicFile, ma_decoder* decoder);
    void setWavLoop(QFile& musicFile, ma_decoder* decoder);
    void setOggLoop(const QByteArray& musicFile, ma_decoder* decoder);
};
