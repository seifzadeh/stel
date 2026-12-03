#include "ntpclock.h"
#include "model.h"
#include <QNetworkDatagram>
#include <QtEndian>
#include <QtTest>

class NtpTests : public QObject {
    Q_OBJECT
private slots:
    void synchronizes_data()
    {
        QTest::addColumn<int>("version");
        QTest::newRow("v3") << 3;
        QTest::newRow("v4") << 4;
    }

    void synchronizes()
    {
        QFETCH(int, version);
        QUdpSocket server;
        QVERIFY(server.bind(QHostAddress(QHostAddress::LocalHost), quint16(0)));
        stel::NtpClock clock(nullptr, server.localPort());
        clock.configure(true, "127.0.0.1", version);
        QTRY_VERIFY(server.hasPendingDatagrams());
        const auto request = server.receiveDatagram();
        QCOMPARE(request.data().size(), 48);
        QCOMPARE(quint8(request.data()[0]), quint8((version << 3) | 3));

        const auto target = QDateTime::currentMSecsSinceEpoch() + 86400000;
        QByteArray response(48, '\0');
        response[0] = char((version << 3) | 4);
        response[1] = 2;
        qToBigEndian(quint32(target / 1000 + 2208988800LL), response.data() + 32);
        response.replace(40, 8, response.mid(32, 8));
        // A reply with a mismatched originate timestamp must be ignored.
        QCOMPARE(server.writeDatagram(response, request.senderAddress(), request.senderPort()), qint64(48));
        QTest::qWait(50);
        QVERIFY(!clock.status().startsWith("Synchronized"));

        response.replace(24, 8, request.data().mid(40, 8));
        QCOMPARE(server.writeDatagram(response, request.senderAddress(), request.senderPort()), qint64(48));
        QTRY_VERIFY(clock.status().contains(QString("NTP v%1").arg(version)));
        QVERIFY(qAbs(clock.now().toMSecsSinceEpoch() - target) < 2000);

        clock.configure(true, "127.0.0.1", version);
        QTRY_VERIFY_WITH_TIMEOUT(clock.status().contains("timed out"), 6500);
        QVERIFY(qAbs(clock.now().toMSecsSinceEpoch() - QDateTime::currentMSecsSinceEpoch()) < 1000);
        clock.configure(false, {}, version);
        QCOMPARE(clock.status(), QString("Showing system time."));
    }

    void savesPreferences()
    {
        QVERIFY(!stel::Preferences::fromJson({}).useNtp);
        stel::Preferences prefs;
        prefs.useNtp = true;
        QVERIFY(!prefs.validate().isEmpty());
        prefs.ntpHost = "192.0.2.1";
        prefs.ntpVersion = 3;
        QVERIFY(prefs.validate().isEmpty());
        const auto saved = stel::Preferences::fromJson(prefs.toJson());
        QVERIFY(saved.useNtp);
        QCOMPARE(saved.ntpHost, prefs.ntpHost);
        QCOMPARE(saved.ntpVersion, 3);
    }
};

QTEST_GUILESS_MAIN(NtpTests)
#include "test_ntp.moc"
