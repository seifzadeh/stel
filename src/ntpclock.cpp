#include "ntpclock.h"
#include <QRandomGenerator>
#include <QHostAddress>
#include <QtEndian>

namespace stel {
namespace {
constexpr int PollMs = 10 * 60 * 1000;
constexpr int TimeoutMs = 5000;
constexpr qint64 Epoch = 2208988800LL;
constexpr qint64 Era = 1LL << 32;

// Resolve the 32-bit NTP seconds to the era nearest the local date.
qint64 decode(const char *data, qint64 referenceMs)
{
    const qint64 near = referenceMs / 1000 + Epoch;
    const qint64 seconds = qFromBigEndian<quint32>(data);
    const qint64 era = (near - seconds + Era / 2) / Era;
    const qint64 fraction = qFromBigEndian<quint32>(data + 4);
    return (era * Era + seconds - Epoch) * 1000 + fraction * 1000 / Era;
}
}

NtpClock::NtpClock(QObject *parent, quint16 port) : QObject(parent), port_(port)
{
    timeout_.setSingleShot(true);
    connect(&timeout_, &QTimer::timeout, this, [this] {
        sampleAge_.invalidate();
        finish("NTP timed out. Showing system time.");
    });
    connect(&refresh_, &QTimer::timeout, this, &NtpClock::poll);
    connect(&socket_, &QUdpSocket::readyRead, this, &NtpClock::receive);
    connect(&socket_, &QUdpSocket::connected, this, [this] {
        if (!timeout_.isActive())
            return;
        const auto ms = QDateTime::currentMSecsSinceEpoch();
        QByteArray packet(48, '\0');
        packet[0] = char((version_ << 3) | 3);
        qToBigEndian(quint32(ms / 1000 + Epoch), packet.data() + 40);
        quint32 fraction = quint32((ms % 1000) * Era / 1000);
        fraction = (fraction & 0xffc00000U) | (QRandomGenerator::global()->generate() & 0x003fffffU);
        qToBigEndian(fraction, packet.data() + 44);
        stamp_ = packet.mid(40, 8);
        requestAge_.start();
        socket_.write(packet);
    });
    configure(false, {}, 4);
}

void NtpClock::configure(bool enabled, const QString &host, int version)
{
    timeout_.stop();
    refresh_.stop();
    sampleAge_.invalidate();
    socket_.abort();
    host_ = enabled ? host : QString();
    version_ = version == 3 ? 3 : 4;
    if (host_.isEmpty()) {
        finish("Showing system time.");
        return;
    }
    refresh_.start(PollMs);
    poll();
}

void NtpClock::poll()
{
    socket_.abort();
    stamp_.clear();
    status_ = "Waiting for NTP response…";
    timeout_.start(TimeoutMs);
    socket_.connectToHost(host_, port_, QIODevice::ReadWrite | QIODevice::Unbuffered);
    emit changed();
}

void NtpClock::receive()
{
    while (socket_.hasPendingDatagrams()) {
        QByteArray packet(512, '\0');
        const qint64 length = socket_.readDatagram(packet.data(), packet.size());
        if (!timeout_.isActive() || stamp_.isEmpty() || length < 48 || packet.mid(24, 8) != stamp_)
            continue;
        const auto header = quint8(packet[0]);
        const int version = (header >> 3) & 7;
        if ((header & 7) != 4 || (version != 3 && version != 4))
            continue;

        const auto stratum = quint8(packet[1]);
        if ((header >> 6) == 3 || stratum == 0 || stratum > 15 ||
            qFromBigEndian<quint64>(packet.constData() + 32) == 0 ||
            qFromBigEndian<quint64>(packet.constData() + 40) == 0) {
            sampleAge_.invalidate();
            finish("NTP server cannot supply time. Showing system time.");
            return;
        }

        const qint64 reference = QDateTime::currentMSecsSinceEpoch();
        const qint64 received = decode(packet.constData() + 32, reference);
        const qint64 sent = decode(packet.constData() + 40, reference);
        const qint64 elapsed = requestAge_.elapsed();
        if (sent < received || sent - received > elapsed + 10)
            continue;
        sampleMs_ = sent + qMax<qint64>(0, elapsed - (sent - received)) / 2;
        sampleAge_.start();
        finish(QString("Synchronized with %1 (NTP v%2).").arg(host_).arg(version));
        return;
    }
}

void NtpClock::finish(const QString &status)
{
    timeout_.stop();
    socket_.abort();
    status_ = status;
    emit changed();
}

QDateTime NtpClock::now() const
{
    if (sampleAge_.isValid() && sampleAge_.elapsed() <= PollMs + TimeoutMs)
        return QDateTime::fromMSecsSinceEpoch(sampleMs_ + sampleAge_.elapsed());
    return QDateTime::currentDateTime();
}
}
