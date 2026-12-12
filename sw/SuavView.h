#pragma once

#include <QObject>

class ParameterModule;
class RtkModule;
class MavlinkConnection;

namespace LmCdl
{
    class I_QmlApi;
    class I_VcsiDockableExtensionApi;
}

class SuavView : public QObject
{
    Q_OBJECT
public:
    explicit SuavView(LmCdl::I_QmlApi& qmlApi,
                      LmCdl::I_VcsiDockableExtensionApi& dockableApi,
                      RtkModule& rtkModule,
                      MavlinkConnection& mavlinkConnection,
                      ParameterModule& parameterModule);
    ~SuavView() override;
};