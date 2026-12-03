// cadence-server: stores sealed snapshots and invite hand-offs it cannot
// read (ADR-005, ADR-006). Runs behind Caddy on a loopback port (ADR-002).
//
// The contract every server on the box follows (deploy/, docs/rollout/):
//   --bind  address to listen on (127.0.0.1; "any" only for a LAN test)
//   --port  its loopback port
//   --data  its data folder
// and GET /version answers with the build's version as JSON.

#include "SnapshotServer.h"

#include <QCommandLineParser>
#include <QCoreApplication>
#include <QTextStream>

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("cadence-server"));
    QCoreApplication::setApplicationVersion(QStringLiteral(CADENCE_VERSION));

    QCommandLineParser args;
    args.setApplicationDescription(QStringLiteral("Cadence server: sealed snapshots and invites"));
    args.addHelpOption();
    args.addVersionOption();
    const QCommandLineOption dataOption(QStringLiteral("data"),
        QStringLiteral("Folder the sealed snapshots are kept in."), QStringLiteral("dir"),
        QStringLiteral("cadence-server-data"));
    const QCommandLineOption portOption(QStringLiteral("port"),
        QStringLiteral("Port to listen on."), QStringLiteral("port"), QStringLiteral("8437"));
    const QCommandLineOption bindOption(QStringLiteral("bind"),
        QStringLiteral("Address to listen on: 127.0.0.1 (default), or \"any\" for a test on your own network."),
        QStringLiteral("address"), QStringLiteral("127.0.0.1"));
    args.addOptions({dataOption, portOption, bindOption});
    args.process(app);

    QTextStream out(stdout);
    const QString bind = args.value(bindOption);
    QHostAddress address(bind);
    if (bind == QLatin1String("any") || bind == QLatin1String("0.0.0.0")) {
        address = QHostAddress(QHostAddress::AnyIPv4);
    } else if (address.isNull()) {
        out << "Not an address: " << bind << Qt::endl;
        return 1;
    }
    bool portOk = false;
    const quint16 port = args.value(portOption).toUShort(&portOk);
    if (!portOk || port == 0) {
        out << "Not a port: " << args.value(portOption) << Qt::endl;
        return 1;
    }

    cadence::SnapshotServer server(args.value(dataOption));
    server.setVersion(QByteArrayLiteral(CADENCE_VERSION));
    if (!server.listen(address, port)) {
        out << "Could not listen on " << address.toString() << ":" << port << Qt::endl;
        return 1;
    }
    // Printed once, so the log shows what it is listening to. Requests
    // are never logged: who asks for which snapshot is nobody's business.
    out << "cadence-server " << CADENCE_VERSION << " on http://" << address.toString() << ":" << port;
    if (!address.isLoopback())
        out << "  (NOT loopback: for a test on your own network only)";
    out << Qt::endl;
    return app.exec();
}
