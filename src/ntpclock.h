#pragma once

#include <QDateTime>
#include <QElapsedTimer>
#include <QTimer>
#include <QUdpSocket>

namespace stel {
class NtpClock : public QObject {
    Q_OBJECT
public:
    explicit NtpClock(QObject *parent = nullptr, quint16 port = 123);
    void configure(bool enabled, const QString &host, int version);
    QDateTime now() const;
    QString status() const { return status_; }
signals:
    void changed();
private:
    void poll();
    void receive();
    void finish(const QString &status);
    QUdpSocket socket_;
    QTimer timeout_, refresh_;
    QElapsedTimer requestAge_, sampleAge_;
    QString host_, status_;
    QByteArray stamp_;
    qint64 sampleMs_ = 0;
    int version_ = 4;
    const quint16 port_;
};
}
