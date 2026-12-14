#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include "TelemetryClient.h"
int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName("IDF FLY RC");
    QGuiApplication::setOrganizationName("Indian Drone Factory");
    TelemetryClient telemetry;
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("telemetry", &telemetry);
    engine.load(QUrl(QStringLiteral("qrc:/qml/Main.qml")));
    if (engine.rootObjects().isEmpty()) return -1;
    return app.exec();
}
