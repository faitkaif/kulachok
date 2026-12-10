#include "speech.h"
#include <QCoreApplication>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <vosk_api.h>
#include <memory>

int listen(QCoreApplication &app, const std::function<void()> &bump) {
    vosk_set_log_level(-1);
    const auto path = QFile::encodeName(app.applicationDirPath() + "/model");
    const std::unique_ptr<VoskModel, decltype(&vosk_model_free)> model(vosk_model_new(path), vosk_model_free);
    if (!model) { qCritical() << "Cannot load Russian model:" << path; return 1; }
    const std::unique_ptr<VoskRecognizer, decltype(&vosk_recognizer_free)> rec(
        vosk_recognizer_new(model.get(), 16000), vosk_recognizer_free);
    if (!rec) { qCritical() << "Cannot initialize recognizer"; return 1; }
    vosk_recognizer_set_words(rec.get(), 1);

    QProcess mic;
    mic.setProcessChannelMode(QProcess::ForwardedErrorChannel);
    QObject::connect(&mic, &QProcess::readyReadStandardOutput, &app, [&] {
        const auto pcm = mic.readAllStandardOutput();
        const int ended = vosk_recognizer_accept_waveform(rec.get(), pcm.constData(), pcm.size());
        if (ended < 0) { qCritical() << "Speech decoder failed"; app.exit(1); return; }
        if (!ended) return;
        const auto result = QJsonDocument::fromJson(vosk_recognizer_result(rec.get())).object();
        if (result["text"].toString() != u"дай кулачок") return;
        const auto words = result["result"].toArray();
        constexpr double minConfidence = 0.8;
        if (words.size() == 2 && words.at(0).toObject()["conf"].toDouble() >= minConfidence
                              && words.at(1).toObject()["conf"].toDouble() >= minConfidence)
            bump();
    });
    QObject::connect(&mic, &QProcess::finished, &app, [&](int, QProcess::ExitStatus) {
        qCritical() << "Microphone stream closed"; app.exit(1);
    });
    mic.start("parec", {"--raw", "--format=s16le", "--channels=1", "--rate=16000", "--latency-msec=80", "--client-name=Kulachok"});
    if (!mic.waitForStarted()) { qCritical() << mic.errorString(); return 1; }
    qInfo() << "Listening locally";
    return app.exec();
}
