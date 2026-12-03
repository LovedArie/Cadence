#include "Platform.h"

#include <QtGlobal>

#ifdef Q_OS_ANDROID
#include <QCoreApplication>
#include <QJniObject>
#endif

namespace cadence::platform {

void setScreenHidden(bool hidden)
{
#ifdef Q_OS_ANDROID
    QNativeInterface::QAndroidApplication::runOnAndroidMainThread([hidden] {
        const QJniObject activity = QNativeInterface::QAndroidApplication::context();
        const QJniObject window = activity.callObjectMethod("getWindow", "()Landroid/view/Window;");
        if (!window.isValid())
            return;
        const jint flagSecure = 0x00002000; // WindowManager.LayoutParams.FLAG_SECURE
        window.callMethod<void>(hidden ? "addFlags" : "clearFlags", "(I)V", flagSecure);
    });
#else
    Q_UNUSED(hidden)
#endif
}

} // namespace cadence::platform
