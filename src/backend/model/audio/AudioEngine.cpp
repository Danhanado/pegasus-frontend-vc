#include "AudioEngine.h"
#include <QDebug>
#include <QGuiApplication>

AudioEngine& AudioEngine::instance()
{
    static AudioEngine s_instance;
    return s_instance;
}

AudioEngine::AudioEngine(QObject* parent)
    : QObject(parent)
{
    if (ma_engine_init(nullptr, &m_engine) == MA_SUCCESS) {
        m_ready = true;
    } else {
        qWarning() << "AudioEngine: Failed to initialise miniaudio";
    }

    if (qApp) {
        connect(qApp, &QGuiApplication::applicationStateChanged, this, [this](Qt::ApplicationState state) {
            if (state == Qt::ApplicationActive)
                resumeEngine();
            else
                suspendEngine();
        });
    }
}

AudioEngine::~AudioEngine()
{
    if (m_ready) {
        ma_engine_uninit(&m_engine);
        m_ready = false;
    }
}

void AudioEngine::suspendEngine()
{
    if (m_ready)
        ma_engine_stop(&m_engine);
}

void AudioEngine::resumeEngine()
{
    if (m_ready)
        ma_engine_start(&m_engine);
}
