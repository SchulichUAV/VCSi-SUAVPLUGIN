#include <SuavView.h>

#include <LmCdl/I_QmlApi.h>
#include <LmCdl/I_VcsiDockableExtensionApi.h>
#include <RTK/RtkModule.h>
#include <messaging/MavlinkConnection.h>
#include <parameters/ParameterModule.h>

#include <QDebug>
#include <QDockWidget>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQmlError>
#include <QQuickWidget>
#include <QUrl>

#include <memory>

SuavView::SuavView(LmCdl::I_QmlApi& qmlApi,
                   LmCdl::I_VcsiDockableExtensionApi& dockableApi,
                   RtkModule& rtkModule,
                   MavlinkConnection& mavlinkConnection,
                   ParameterModule& parameterModule)
{
    // Keep local ownership until VCSi accepts the dock. On failure, Qt widgets
    // are cleaned up automatically by their unique_ptr owners.
    auto qmlWidget = std::make_unique<QQuickWidget>(&qmlApi.qmlEngine(), nullptr);

    QObject::connect(qmlWidget->engine(), &QQmlEngine::warnings, qmlWidget.get(),
                     [](const QList<QQmlError>& warnings)
                     {
                         for (const auto& warning : warnings)
                             qWarning().noquote() << warning.toString();
                     });

    // QML uses these names to call the existing C++ communication modules.
    qmlWidget->rootContext()->setContextProperty("mavlinkConnection", &mavlinkConnection);
    qmlWidget->rootContext()->setContextProperty("parameterModule", &parameterModule);
    qmlWidget->rootContext()->setContextProperty("rtkModule", &rtkModule);
    qmlWidget->setResizeMode(QQuickWidget::SizeRootObjectToView);
    qmlWidget->setSource(QUrl(QStringLiteral("qrc:/suav/SuavWindow.qml")));

    // Don't register an empty/broken UI in VCSi.
    if (qmlWidget->status() == QQuickWidget::Error || !qmlWidget->rootObject())
    {
        qCritical() << "SUAV: QML interface failed to load";
        for (const auto& error : qmlWidget->errors())
            qCritical().noquote() << error.toString();
        return;
    }

    auto dock = std::make_unique<QDockWidget>(QStringLiteral("SUAV"));
    dock->setObjectName(QStringLiteral("SuavDockWidget"));
    dock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
    dock->setFeatures(QDockWidget::DockWidgetMovable);
    dock->setWidget(qmlWidget.release());  // QDockWidget now owns the QQuickWidget.

    // This SDK call transfers the QDockWidget to VCSi's dock manager.
    // UnTabbed keeps SUAV beside the map rather than grouped in a tab stack.
    dockableApi.addUnTabbedDockWidget(Qt::RightDockWidgetArea, dock.get());
    dock.release();  // VCSi now owns the dock; do not delete it here.
}

SuavView::~SuavView() = default;
