// cadence-server (stub): stores sealed snapshots it cannot read.
// For local trials only — see StubServer.h for what it does not do yet.

#include "StubServer.h"

#include <QCommandLineParser>
#include <QCoreApplication>
#include <QTextStream>

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("cadence-server"));

    QCommandLineParser args;
    args.setApplicationDescription(QStringLiteral("Cadence snapshot server (stub)"));
    args.addHelpOption();
    const QCommandLineOption dataOption(QStringLiteral("data"),
        QStringLiteral("Folder the sealed snapshots are kept in."), QStringLiteral("dir"),
        QStringLiteral("cadence-server-data"));
    const QCommandLineOption portOption(QStringLiteral("port"),
        QStringLiteral("Port to listen on, on this machine only."), QStringLiteral("port"),
        QStringLiteral("8437"));
    args.addOptions({dataOption, portOption});
    args.process(app);

    cadence::StubServer server(args.value(dataOption));
    QTextStream out(stdout);
    if (!server.listen(QHostAddress::LocalHost, args.value(portOption).toUShort())) {
        out << "Could not listen on port " << args.value(portOption) << Qt::endl;
        return 1;
    }
    // The address is printed once. Requests are never logged.
    out << "cadence-server (stub) on http://127.0.0.1:" << server.port() << Qt::endl;
    return app.exec();
}
