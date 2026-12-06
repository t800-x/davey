#pragma once

#include <QStylePlugin>

namespace davey {

/**
 * @brief Qt style plugin factory exposing the "davey" QStyle key.
 */
class DaveyStylePlugin : public QStylePlugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QStyleFactoryInterface" FILE "davey.json")

public:
    explicit DaveyStylePlugin(QObject *parent = nullptr);
    ~DaveyStylePlugin() override = default;

    QStyle *create(const QString &key) override;
};

} // namespace davey
