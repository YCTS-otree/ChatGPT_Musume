#include "effects.h"

#include <QFile>
#include <qt_windows.h>
#include <xaudio2.h>

Effects::Effects(float volume) : volume(volume)
{
    idle.setSingleShot(true);
    connect(&idle, &QTimer::timeout, this, &Effects::stop);
}

Effects::~Effects()
{
    stop();
}

void Effects::stop()
{
    idle.stop();
    for (auto *cue : {&hit, &feed}) {
        if (cue->voice) cue->voice->DestroyVoice();
        *cue = {};
    }
    if (output) output->DestroyVoice();
    if (engine) engine->Release();
    output = nullptr;
    engine = nullptr;
}

bool Effects::playing() const
{
    for (auto *cue : {&hit, &feed}) {
        if (!cue->voice) continue;
        XAUDIO2_VOICE_STATE state{};
        cue->voice->GetState(&state, XAUDIO2_VOICE_NOSAMPLESPLAYED);
        if (state.BuffersQueued) return true;
    }
    return false;
}

bool Effects::play(const QString &name)
{
    if (name != "hit" && name != "feed") return false;
    auto &cue = name == "hit" ? hit : feed;
    // No audio device or a disconnected endpoint must not block visual feedback.
    const auto failed = [this] {
        qWarning("Unable to play effect (engine=%d, output=%d)", !!engine, !!output);
        stop();
        return false;
    };
    if (!engine && (FAILED(XAudio2Create(&engine)) || FAILED(engine->CreateMasteringVoice(&output))))
        return failed();
    if (!cue.voice) {
        QFile file(":/sounds/" + name + ".pcm");
        if (!file.open(QIODevice::ReadOnly)) return failed();
        cue.samples = file.readAll();
        WAVEFORMATEX format{WAVE_FORMAT_PCM, 2, 44100, 44100 * 4, 4, 16, 0};
        if (cue.samples.isEmpty() || FAILED(engine->CreateSourceVoice(&cue.voice, &format))
            || FAILED(cue.voice->SetVolume(volume))) return failed();
    }
    cue.voice->Stop();
    cue.voice->FlushSourceBuffers();
    XAUDIO2_BUFFER buffer{};
    buffer.Flags = XAUDIO2_END_OF_STREAM;
    buffer.AudioBytes = UINT32(cue.samples.size());
    buffer.pAudioData = reinterpret_cast<const BYTE *>(cue.samples.constData());
    if (FAILED(cue.voice->SubmitSourceBuffer(&buffer)) || FAILED(cue.voice->Start()))
        return failed();
    idle.start(3500);
    return true;
}
