#pragma once

#include <QObject>

namespace app {

// Permissions runtime, exposé à QML comme singleton `Permissions`.
//
// L'API QPermission n'existe qu'à partir de Qt 6.5 (Android est en 6.8, le desktop
// Linux packagé est en 6.4) : sous 6.5, et sur les plateformes sans permissions
// runtime, on considère l'accès accordé — c'est le cas de Linux.
class Permissions : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool cameraGranted READ cameraGranted NOTIFY cameraGrantedChanged)

public:
    explicit Permissions(QObject* parent = nullptr);

    bool cameraGranted() const { return m_cameraGranted; }

    // Demande la permission caméra si elle n'est pas accordée. Un refus n'est pas
    // définitif : chaque appel redemande, sauf si Android a coché « ne plus
    // demander » — auquel cas openSettings() est le seul recours.
    Q_INVOKABLE void requestCamera();

    // Relit l'état réel de la permission (retour des réglages système, ou fin du
    // dialogue système). À appeler au retour au premier plan.
    Q_INVOKABLE void refreshCamera();

    // Refus définitif : ouvre l'écran Android de l'app, où l'utilisateur peut
    // réaccorder la caméra. No-op hors Android.
    Q_INVOKABLE void openSettings();

signals:
    void cameraGrantedChanged();

private:
    void setCameraGranted(bool granted);

    // Le dialogue de permission Android est une activité transparente : l'app ne
    // reçoit pas de onResume et Qt ne remonte pas le résultat de la demande JNI.
    // On relit donc l'état jusqu'à ce qu'elle soit accordée (ou abandon).
    void pollCamera(int attemptsLeft);

    bool m_cameraGranted = false;
};

} // namespace app
