#include "AudioPlayer.h"
#include "qguiapplication.h"
#include "qurl.h"

#include <QByteArray>
#include <QDebug>
#include <QtGlobal>
#include <QFile>
#include <QFileInfo>
#include <QDir>

#include "miniaudio_impl.cpp"

AudioPlayer::AudioPlayer(QObject* parent)
    : QObject(parent)
    , m_musicPath("")
    , m_engineReady(false)
    , m_musicReady(false)
{
    const ma_result result = ma_engine_init(nullptr, &m_engine);

    if (result != MA_SUCCESS){
        qWarning() << "miniaudio: failed to initialise:" << result;
        return;
    }
    if (qApp) {
        connect(qApp, &QGuiApplication::applicationStateChanged, this, [this](Qt::ApplicationState state) {
            if (!m_engineReady){return;}
            if (state == Qt::ApplicationActive) {
               ma_engine_start(&m_engine);
            } else {
               ma_engine_stop(&m_engine);
            }
        });
    }

    //Fade out timer
    m_fadeTimer.setSingleShot(true);
    connect(&m_fadeTimer, &QTimer::timeout, this, [this]() {
        emit isPlayingChanged();
    });

    m_engineReady = true;
}

AudioPlayer::~AudioPlayer(){
    if (m_musicReady){
        ma_sound_uninit(&m_music);
        ma_decoder_uninit(&m_decoder);
        m_musicReady = false;
    }
    if (m_engineReady){
        ma_engine_uninit(&m_engine);
        m_engineReady = false;
    }
}


void AudioPlayer::loadMusic(const QUrl& filePath, float volume){
    // Release previous music track.
    if (m_musicReady){
        ma_sound_uninit(&m_music);
        ma_decoder_uninit(&m_decoder);
        m_musicReady = false;
    }

    //m_musicPath = resolveAudioPath(filePath);

    QFileInfo fileInfo(m_musicPath);

    if (!fileInfo.exists() || !fileInfo.isFile()){
        qWarning() << "miniaudio: file does not exist:" << m_musicPath;
        m_musicPath.clear();
        emit isPlayingChanged();
        return;
    }

    m_musicFile = m_musicPath.toUtf8();

    //Decode music file
    ma_result result = ma_decoder_init_file(m_musicFile, nullptr, &m_decoder);
    if (result != MA_SUCCESS){
        qWarning() << "miniaudio: failed to initialize decoder:"
                   << m_musicPath << "Error:" << result;
        m_musicPath.clear();
        emit isPlayingChanged();
        return;
    }

    switch (detectMusicFormat(m_musicFile.left(12))){
    case AudioFormat::Ogg:
        setOggLoop(m_musicFile, &m_decoder);
        break;
    }

    ma_uint32 musicFlags = MA_SOUND_FLAG_STREAM | MA_SOUND_FLAG_LOOPING | MA_SOUND_FLAG_NO_SPATIALIZATION | MA_SOUND_FLAG_NO_PITCH;

    result = ma_sound_init_from_data_source(
        &m_engine,
        &m_decoder,
        musicFlags,
        nullptr,
        &m_music
        );

    if (result != MA_SUCCESS){
        qWarning() << "miniaudio: failed to initialize sound:"
                   << m_musicPath << "Error:" << result;

        ma_decoder_uninit(&m_decoder);
        m_musicPath.clear();
        emit isPlayingChanged();
        return;
    }
    m_musicReady = true;
    m_musicVolume = qBound(0.0f, volume, 1.0f);
    ma_sound_set_volume(&m_music, m_musicVolume);
}


void AudioPlayer::playMusic(bool fromStart){
    if (!m_engineReady || !m_musicReady){return;}

    int startSmpl = fromStart ? 0 : m_loopStart; // Can be fed an argument to start from the loop point instead of smpl 0
    ma_sound_seek_to_pcm_frame(&m_music, startSmpl);
    m_fadeTimer.stop();
    if (ma_sound_start(&m_music) != MA_SUCCESS) {
        qWarning() << "miniaudio: failed to start music:" << m_musicPath;
        return;
    }
    emit isPlayingChanged();
}

void AudioPlayer::stopMusic(){
    if (!m_musicReady){return;}
    m_fadeTimer.stop();
    ma_sound_stop(&m_music);
    emit isPlayingChanged();
}

void AudioPlayer::fadeOutMusic(int duration){
    if (!m_musicReady){return;}
    ma_sound_stop_with_fade_in_milliseconds(&m_music, duration);
    m_fadeTimer.start(duration+100);
}

void AudioPlayer::setMusicVolume(float volume){
    m_musicVolume = qBound(0.0f, volume, 1.0f);
    if (m_musicReady){ma_sound_set_volume(&m_music, m_musicVolume);}
}

bool AudioPlayer::isPlaying(){
    if (!m_engineReady || !m_musicReady){return false;}
    m_playing = ma_sound_is_playing(&m_music);
    return m_playing;
}



AudioPlayer::AudioFormat AudioPlayer::detectMusicFormat(const QByteArray& fileHeader) const{
    if (fileHeader.startsWith("OggS")){return AudioFormat::Ogg;}
    if (fileHeader.startsWith("fLaC")){return AudioFormat::Flac;}
    if (fileHeader.startsWith("RIFF") && fileHeader.mid(8, 4) == "WAVE"){return AudioFormat::Wav;}
    if (fileHeader.startsWith("ID3") || (static_cast<unsigned char>(fileHeader[0]) == 0xFF && (static_cast<unsigned char>(fileHeader[1]) & 0xE0) == 0xE0)){return AudioFormat::Mp3;}

    return AudioFormat::Unknown;
}
void AudioPlayer::setLoop(const QByteArray& musicFile, ma_decoder* decoder){

}
void AudioPlayer::setOggLoop(const QByteArray& musicFile, ma_decoder* decoder){
    stb_vorbis* vorbis = stb_vorbis_open_filename(musicFile.constData(), 0, nullptr);
    if (!vorbis){qWarning() << "miniaudio: stb_vorbis failed to open" << musicFile; return;}

    const ma_uint64 totalSmpl = stb_vorbis_stream_length_in_samples(vorbis);
    const stb_vorbis_comment comments = stb_vorbis_get_comment(vorbis);

    m_loopStart = 0;
    m_loopEnd = totalSmpl;
    m_loopLength = 0;
    bool hasLoopStart = false;
    bool hasLoopEnd = false;
    bool hasLoopLength = false;

    // Fetch loop tags
    for (int i = 0; i < comments.comment_list_length; ++i){
        const QString entry = QString::fromUtf8(comments.comment_list[i]);
        const int tagValueIndex = entry.indexOf(QLatin1Char('='));
        if (tagValueIndex <= 0){continue;}

        const QString tagLabel = entry.left(tagValueIndex).trimmed().toUpper();
        const ma_uint64 tagValue = entry.mid(tagValueIndex+1).trimmed().toULongLong();

        if (tagLabel == QLatin1String("LOOPSTART") || tagLabel == QLatin1String("LOOP_START")){
            m_loopStart = tagValue;
            hasLoopStart = true;
        }else if (tagLabel == QLatin1String("LOOPEND") || tagLabel == QLatin1String("LOOP_END")){
            m_loopEnd = tagValue;
            hasLoopEnd = true;
        }else if (tagLabel == QLatin1String("LOOPLENGTH") || tagLabel == QLatin1String("LOOP_LENGTH")){
            m_loopLength = tagValue;
            hasLoopLength = true;
        }
        if (hasLoopStart && (hasLoopEnd || hasLoopLength)){break;} // Only needs START + END or LENGTH
    }

    stb_vorbis_close(vorbis);
    if (hasLoopStart){
        if (hasLoopEnd){
            if (m_loopEnd > m_loopStart){
                ma_data_source_set_loop_point_in_pcm_frames(decoder, m_loopStart, m_loopEnd);
            }
        }else if (hasLoopLength){
            ma_data_source_set_loop_point_in_pcm_frames(decoder, m_loopStart, m_loopStart+m_loopLength);
        }
    }else{
        ma_data_source_set_loop_point_in_pcm_frames(decoder, m_loopStart, m_loopEnd);
    }
}

void AudioPlayer::suspendEngine(){if (m_engineReady){ma_engine_stop(&m_engine);}}

void AudioPlayer::resumeEngine(){if (m_engineReady){ma_engine_start(&m_engine);}}
