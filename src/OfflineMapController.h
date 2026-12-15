#pragma once
#include <QObject>
#include <QImage>
#include <QMutex>
#include <QQuickImageProvider>
#include <QVariantList>
#include <memory>
class TelemetryClient;

class OfflineMapTileStore final {
public:
    void setRootDirectory(const QString &directory);
    QString rootDirectory() const;
    QImage loadTile(int zoom, int x, int y) const;
private:
    mutable QMutex m_mutex;
    QString m_rootDirectory;
};

class OfflineMapController final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString offlineMapDirectory READ offlineMapDirectory NOTIFY mapDirectoryChanged)
    Q_PROPERTY(QString mapStatus READ mapStatus NOTIFY mapStatusChanged)
    Q_PROPERTY(int mapRevision READ mapRevision NOTIFY mapDirectoryChanged)
    Q_PROPERTY(bool homePointSet READ homePointSet NOTIFY homeChanged)
    Q_PROPERTY(double homeLatitude READ homeLatitude NOTIFY homeChanged)
    Q_PROPERTY(double homeLongitude READ homeLongitude NOTIFY homeChanged)
    Q_PROPERTY(QVariantList trackPoints READ trackPoints NOTIFY trackChanged)
    Q_PROPERTY(int trackPointCount READ trackPointCount NOTIFY trackChanged)
    Q_PROPERTY(QString trackHistoryPath READ trackHistoryPath CONSTANT)
public:
    explicit OfflineMapController(TelemetryClient *telemetry, QObject *parent = nullptr);
    QString offlineMapDirectory() const { return m_offlineMapDirectory; }
    QString mapStatus() const { return m_mapStatus; }
    int mapRevision() const { return m_mapRevision; }
    bool homePointSet() const { return m_homePointSet; }
    double homeLatitude() const { return m_homeLatitude; }
    double homeLongitude() const { return m_homeLongitude; }
    QVariantList trackPoints() const { return m_trackPoints; }
    int trackPointCount() const { return m_trackPoints.size(); }
    QString trackHistoryPath() const { return m_trackHistoryPath; }
    std::shared_ptr<OfflineMapTileStore> tileStore() const { return m_tileStore; }
    Q_INVOKABLE bool setOfflineMapDirectory(const QString &directory);
    Q_INVOKABLE bool setHomePoint(double latitude, double longitude);
    Q_INVOKABLE void clearHomePoint();
    Q_INVOKABLE void clearTrackHistory();
signals:
    void mapDirectoryChanged();
    void mapStatusChanged();
    void homeChanged();
    void trackChanged();
private slots:
    void captureCurrentPosition();
private:
    static bool validCoordinate(double latitude, double longitude);
    static double distanceMeters(double lat1, double lon1, double lat2, double lon2);
    void loadTrackHistory();
    void appendTrackPoint(double latitude, double longitude, qint64 timestampMs);
    void compactTrackHistory();
    TelemetryClient *m_telemetry = nullptr;
    std::shared_ptr<OfflineMapTileStore> m_tileStore;
    QString m_offlineMapDirectory;
    QString m_mapStatus = "No offline tile folder selected. Network maps are disabled.";
    QString m_trackHistoryPath;
    QString m_sessionId;
    int m_mapRevision = 0;
    bool m_homePointSet = false;
    double m_homeLatitude = 0.0;
    double m_homeLongitude = 0.0;
    QVariantList m_trackPoints;
    qint64 m_lastTrackTimestampMs = 0;
    double m_lastTrackLatitude = 0.0;
    double m_lastTrackLongitude = 0.0;
    static constexpr int kMaximumTrackPoints = 10000;
};

class OfflineTileImageProvider final : public QQuickImageProvider {
public:
    explicit OfflineTileImageProvider(std::shared_ptr<OfflineMapTileStore> store);
    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override;
private:
    std::shared_ptr<OfflineMapTileStore> m_store;
};
