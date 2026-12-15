#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include "TelemetryClient.h"
#include "OfflineMapController.h"
int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName("IDF FLY RC");
    QGuiApplication::setOrganizationName("Indian Drone Factory");
    TelemetryClient telemetry;
    OfflineMapController mapController(&telemetry);
    QQmlApplicationEngine engine;
    engine.addImageProvider("offlineTiles", new OfflineTileImageProvider(mapController.tileStore()));
    engine.rootContext()->setContextProperty("telemetry", &telemetry);
    engine.rootContext()->setContextProperty("mapController", &mapController);
    engine.load(QUrl(QStringLiteral("qrc:/qml/Main.qml")));
    if (engine.rootObjects().isEmpty()) return -1;
    return app.exec();
}
