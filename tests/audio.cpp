#include <QCoreApplication>
#include <QDataStream>
#include <QSoundEffect>
#include <QTemporaryFile>
#include <QTimer>

// Decode a local 100 ms PCM fixture without playing anything.
int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QTemporaryFile wav("audio-XXXXXX.wav");
    if (!wav.open())
        return 1;
    QDataStream out(&wav);
    out.setByteOrder(QDataStream::LittleEndian);
    out.writeRawData("RIFF", 4);
    out << quint32(1636);
    out.writeRawData("WAVEfmt ", 8);
    out << quint32(16) << quint16(1) << quint16(1) << quint32(8000)
        << quint32(16000) << quint16(2) << quint16(16);
    out.writeRawData("data", 4);
    out << quint32(1600);
    out.writeRawData(QByteArray(1600, 0).constData(), 1600);
    if (out.status() != QDataStream::Ok || !wav.flush())
        return 2;
    wav.close();
    QSoundEffect effect;
    QObject::connect(&effect, &QSoundEffect::statusChanged, &app, [&] {
        if (effect.status() == QSoundEffect::Ready)
            app.exit(0);
        else if (effect.status() == QSoundEffect::Error)
            app.exit(3);
    }, Qt::QueuedConnection);
    QTimer::singleShot(5000, &app, [&] { app.exit(4); });
    effect.setSource(QUrl::fromLocalFile(wav.fileName()));
    return app.exec();
}
