#include "OfflineMapController.h"
#include "TelemetryClient.h"
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImageReader>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMutexLocker>
#include <QSettings>
#include <QStandardPaths>
#include <QtMath>

void OfflineMapTileStore::setRootDirectory(const QString &directory) {
    QMutexLocker locker(&m_mutex);
    m_rootDirectory = QDir::cleanPath(directory);
}
QString OfflineMapTileStore::rootDirectory() const {
    QMutexLocker locker(&m_mutex);
    return m_rootDirectory;
}
QImage OfflineMapTileStore::loadTile(int zoom, int x, int y) const {
    const QString root = rootDirectory();
    const int count = zoom >= 0 && zoom <= 22 ? (1 << zoom) : 0;
    if (root.isEmpty() || !count || x < 0 || x >= count || y < 0 || y >= count) return {};
    const QString base = QDir(root).filePath(QString("%1/%2/%3").arg(zoom).arg(x).arg(y));
    for (const QString &ext : {QString("png"), QString("jpg"), QString("jpeg"), QString("webp")}) {
        const QString path = base + "." + ext;
        if (!QFileInfo::exists(path)) continue;
        QImageReader reader(path);
        reader.setAutoTransform(true);
        const QImage image = reader.read();
        if (!image.isNull()) return image;
    }
    return {};
}

OfflineMapController::OfflineMapController(TelemetryClient *telemetry, QObject *parent)
    : QObject(parent), m_telemetry(telemetry), m_tileStore(std::make_shared<OfflineMapTileStore>()) {
    const QString appData = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(appData);
    m_trackHistoryPath = QDir(appData).filePath("track-history.jsonl");
    m_sessionId = QDateTime::currentDateTimeUtc().toString("yyyyMMddTHHmmsszzzZ") + "-" +
                  QString::number(QCoreApplication::applicationPid());
    QSettings settings;
    m_offlineMapDirectory = settings.value("offlineMap/directory").toString();
    if (!m_offlineMapDirectory.isEmpty() && QDir(m_offlineMapDirectory).exists()) {
        m_tileStore->setRootDirectory(m_offlineMapDirectory);
        m_mapStatus = "Offline XYZ tiles selected. Expected layout: z/x/y.png or .jpg.";
    } else {
        m_offlineMapDirectory.clear();
        m_mapStatus = "No offline tile folder selected. Network maps are disabled.";
    }
    m_homePointSet = settings.value("home/set", false).toBool();
    m_homeLatitude = settings.value("home/latitude", 0.0).toDouble();
    m_homeLongitude = settings.value("home/longitude", 0.0).toDouble();
    if (!m_homePointSet || !validCoordinate(m_homeLatitude, m_homeLongitude)) {
        m_homePointSet = false;
        m_homeLatitude = 0.0;
        m_homeLongitude = 0.0;
    }
    loadTrackHistory();
    if (m_telemetry)
        connect(m_telemetry, &TelemetryClient::telemetryChanged, this, &OfflineMapController::captureCurrentPosition);
}

bool OfflineMapController::setOfflineMapDirectory(const QString &directory) {
    const QString requested = directory.trimmed();
    if (requested.isEmpty()) {
        m_mapStatus = "Enter a folder path containing XYZ raster tiles.";
        emit mapStatusChanged();
        return false;
    }
    const QString cleaned = QDir::cleanPath(requested);
    if (!QDir(cleaned).exists()) {
        m_mapStatus = "Folder not found. Select a directory containing XYZ tiles.";
        emit mapStatusChanged();
        return false;
    }
    m_offlineMapDirectory = QFileInfo(cleaned).canonicalFilePath();
    if (m_offlineMapDirectory.isEmpty()) m_offlineMapDirectory = cleaned;
    m_tileStore->setRootDirectory(m_offlineMapDirectory);
    QSettings().setValue("offlineMap/directory", m_offlineMapDirectory);
    m_mapStatus = "Offline XYZ tiles selected. Expected layout: z/x/y.png or .jpg.";
    ++m_mapRevision;
    emit mapDirectoryChanged();
    emit mapStatusChanged();
    return true;
}
bool OfflineMapController::validCoordinate(double lat, double lon) {
    return qIsFinite(lat) && qIsFinite(lon) && lat >= -90.0 && lat <= 90.0 && lon >= -180.0 && lon <= 180.0;
}
bool OfflineMapController::setHomePoint(double latitude, double longitude) {
    if (!validCoordinate(latitude, longitude)) return false;
    m_homeLatitude = latitude;
    m_homeLongitude = longitude;
    m_homePointSet = true;
    QSettings settings;
    settings.setValue("home/set", true);
    settings.setValue("home/latitude", latitude);
    settings.setValue("home/longitude", longitude);
    emit homeChanged();
    return true;
}
void OfflineMapController::clearHomePoint() {
    m_homePointSet = false;
    m_homeLatitude = 0.0;
    m_homeLongitude = 0.0;
    QSettings settings;
    settings.remove("home");
    emit homeChanged();
}
double OfflineMapController::distanceMeters(double lat1, double lon1, double lat2, double lon2) {
    constexpr double radius = 6371000.0;
    const double p1 = qDegreesToRadians(lat1), p2 = qDegreesToRadians(lat2);
    const double dLat = qDegreesToRadians(lat2 - lat1), dLon = qDegreesToRadians(lon2 - lon1);
    const double a = qSin(dLat / 2.0) * qSin(dLat / 2.0) +
                     qCos(p1) * qCos(p2) * qSin(dLon / 2.0) * qSin(dLon / 2.0);
    return radius * 2.0 * qAtan2(qSqrt(a), qSqrt(qMax(0.0, 1.0 - a)));
}
void OfflineMapController::captureCurrentPosition() {
    if (!m_telemetry || !m_telemetry->positionFresh()) return;
    const double lat = m_telemetry->latitude(), lon = m_telemetry->longitude();
    if (!validCoordinate(lat, lon)) return;
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (m_lastTrackTimestampMs > 0) {
        if (now - m_lastTrackTimestampMs < 2000) return;
        if (distanceMeters(m_lastTrackLatitude, m_lastTrackLongitude, lat, lon) < 1.5) return;
    }
    appendTrackPoint(lat, lon, now);
}
void OfflineMapController::loadTrackHistory() {
    QFile file(m_trackHistoryPath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) return;
    while (!file.atEnd()) {
        const QByteArray line = file.readLine().trimmed();
        if (line.isEmpty()) continue;
        const QJsonDocument document = QJsonDocument::fromJson(line);
        if (!document.isObject()) continue;
        const QJsonObject object = document.object();
        const double lat = object.value("latitude").toDouble(qQNaN());
        const double lon = object.value("longitude").toDouble(qQNaN());
        if (!validCoordinate(lat, lon)) continue;
        m_trackPoints.append(QVariantMap{
            {"latitude", lat}, {"longitude", lon},
            {"timestamp", object.value("timestamp_utc").toString()},
            {"sessionId", object.value("session_id").toString()}
        });
        if (m_trackPoints.size() > kMaximumTrackPoints) m_trackPoints.removeAt(0);
    }
}
void OfflineMapController::appendTrackPoint(double lat, double lon, qint64 timestampMs) {
    const QString timestamp = QDateTime::fromMSecsSinceEpoch(timestampMs, Qt::UTC).toString(Qt::ISODateWithMs);
    const QJsonObject object{{"timestamp_utc", timestamp}, {"session_id", m_sessionId},
                             {"latitude", lat}, {"longitude", lon}};
    QFile file(m_trackHistoryPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) return;
    file.write(QJsonDocument(object).toJson(QJsonDocument::Compact));
    file.write("\n");
    file.close();
    m_trackPoints.append(QVariantMap{{"latitude", lat}, {"longitude", lon},
                                     {"timestamp", timestamp}, {"sessionId", m_sessionId}});
    m_lastTrackTimestampMs = timestampMs;
    m_lastTrackLatitude = lat;
    m_lastTrackLongitude = lon;
    if (m_trackPoints.size() > kMaximumTrackPoints) compactTrackHistory();
    emit trackChanged();
}
void OfflineMapController::compactTrackHistory() {
    while (m_trackPoints.size() > kMaximumTrackPoints) m_trackPoints.removeAt(0);
    QFile file(m_trackHistoryPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) return;
    for (const QVariant &entry : m_trackPoints) {
        const QVariantMap point = entry.toMap();
        const QJsonObject object{{"timestamp_utc", point.value("timestamp").toString()},
                                 {"session_id", point.value("sessionId").toString()},
                                 {"latitude", point.value("latitude").toDouble()},
                                 {"longitude", point.value("longitude").toDouble()}};
        file.write(QJsonDocument(object).toJson(QJsonDocument::Compact));
        file.write("\n");
    }
}
void OfflineMapController::clearTrackHistory() {
    QFile file(m_trackHistoryPath);
    if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)) file.close();
    m_trackPoints.clear();
    m_lastTrackTimestampMs = 0;
    emit trackChanged();
}
OfflineTileImageProvider::OfflineTileImageProvider(std::shared_ptr<OfflineMapTileStore> store)
    : QQuickImageProvider(QQuickImageProvider::Image), m_store(std::move(store)) {}
QImage OfflineTileImageProvider::requestImage(const QString &requestedId, QSize *size, const QSize &requestedSize) {
    const QString id = requestedId.section('?', 0, 0);
    const QStringList parts = id.split('/', Qt::SkipEmptyParts);
    bool okZ = false, okX = false, okY = false;
    if (parts.size() != 3 || !m_store) return {};
    const int z = parts.at(0).toInt(&okZ), x = parts.at(1).toInt(&okX), y = parts.at(2).toInt(&okY);
    if (!okZ || !okX || !okY) return {};
    QImage image = m_store->loadTile(z, x, y);
    if (image.isNull()) return {};
    if (size) *size = image.size();
    if (requestedSize.isValid() && requestedSize != image.size())
        image = image.scaled(requestedSize, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    return image;
}
