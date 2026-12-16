#pragma once

#include <QObject>
#include <QTimer>

struct IXAudio2;
struct IXAudio2MasteringVoice;
struct IXAudio2SourceVoice;

// Keep the samples alive until the voices have finished reading them.
class Effects final : public QObject {
    Q_OBJECT
public:
    explicit Effects(float volume = 0.8f);
    ~Effects() override;
    bool playing() const;

public slots:
    bool play(const QString &name);
    void stop();

private:
    struct Cue {
        QByteArray samples;
        IXAudio2SourceVoice *voice = nullptr;
    } hit, feed;
    IXAudio2 *engine = nullptr;
    IXAudio2MasteringVoice *output = nullptr;
    float volume;
    QTimer idle;
};
