#include "permissions.h"
#include "platform.h"

#include <QCoreApplication>
#include <QTimer>

#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
#  include <QPermissions>
#endif

namespace app {

namespace {

// Le dialogue système Android est une activité transparente : l'activité Qt ne
// passe pas en pause, donc aucun signal de reprise ne nous prévient de la réponse.
constexpr int kCameraPollIntervalMs = 400;
constexpr int kCameraPollAttempts    = 75;   // ~30 s, puis on laisse tomber

} // namespace

Permissions::Permissions(QObject* parent)
    : QObject(parent)
{
#if QT_VERSION < QT_VERSION_CHECK(6, 5, 0)
    // Pas d'API de permissions : rien à demander (Linux desktop).
    m_cameraGranted = true;
#endif
}

void Permissions::setCameraGranted(bool granted)
{
    if (m_cameraGranted == granted)
        return;
    m_cameraGranted = granted;
    emit cameraGrantedChanged();
}

void Permissions::requestCamera()
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    const QCameraPermission permission;

    if (qApp->checkPermission(permission) == Qt::PermissionStatus::Granted) {
        setCameraGranted(true);
        return;
    }

#  ifdef Q_OS_ANDROID
    // Qt 6.8.2 : qApp->requestPermission(QCameraPermission) résout la demande en
    // Denied sans ouvrir le dialogue système — aucun GrantPermissionsActivity au
    // logcat, aucun callback, donc l'écran restait sur « Caméra indisponible »
    // pour toujours. On demande la permission à l'activité par JNI, exactement
    // comme POST_NOTIFICATIONS (Platform.requestPermission), et on relit l'état.
    platformRequestCameraPermission();
    pollCamera(kCameraPollAttempts);
#  else
    // Denied *et* Undetermined : un refus n'est pas définitif, et ne redemander
    // que sur Undetermined laissait l'écran sans issue après un premier refus.
    qApp->requestPermission(permission, this, [this](const QPermission& result) {
        setCameraGranted(result.status() == Qt::PermissionStatus::Granted);
    });
#  endif
#else
    setCameraGranted(true);
#endif
}

void Permissions::refreshCamera()
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    setCameraGranted(qApp->checkPermission(QCameraPermission())
                     == Qt::PermissionStatus::Granted);
#else
    setCameraGranted(true);
#endif
}

void Permissions::openSettings()
{
    platformOpenAppSettings();
}

void Permissions::pollCamera(int attemptsLeft)
{
    if (m_cameraGranted || attemptsLeft <= 0)
        return;

    refreshCamera();
    if (m_cameraGranted)
        return;

    QTimer::singleShot(kCameraPollIntervalMs, this, [this, attemptsLeft] {
        pollCamera(attemptsLeft - 1);
    });
}

} // namespace app
