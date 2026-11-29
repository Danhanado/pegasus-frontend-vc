#pragma once

#include <QObject>
#include "miniaudio.h"

class AudioEngine : public QObject {
    Q_OBJECT
public:
    static AudioEngine& instance();

    ma_engine* engine() { return m_ready ? &m_engine : nullptr; }
    bool isReady() const { return m_ready; }

public slots:
    void suspendEngine();
    void resumeEngine();

private:
    explicit AudioEngine(QObject* parent = nullptr);
    ~AudioEngine() override;

    ma_engine m_engine {};
    bool m_ready = false;
};
