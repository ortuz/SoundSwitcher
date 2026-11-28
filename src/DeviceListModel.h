#pragma once

#include <QAbstractListModel>
#include <QString>
#include <QVector>

struct DeviceListItem
{
    QString id;
    QString name;
    QString detail;
    QString stateLabel;
    bool active = false;
    bool isDefault = false;
    bool configured = false;
    int state = 0;
    int formFactor = 0;
};

class DeviceListModel final : public QAbstractListModel
{
    Q_OBJECT

public:
    enum Role {
        DeviceIdRole = Qt::UserRole + 1,
        NameRole,
        DetailRole,
        ActiveRole,
        DefaultRole,
        ConfiguredRole,
        StateLabelRole,
        StateRole,
        FormFactorRole
    };
    Q_ENUM(Role)

    explicit DeviceListModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setItems(const QVector<DeviceListItem> &items);
    QVector<DeviceListItem> items() const { return m_items; }
    int count() const { return static_cast<int>(m_items.size()); }
    bool isEmpty() const { return m_items.isEmpty(); }

private:
    static bool equalItem(const DeviceListItem &a, const DeviceListItem &b);

    QVector<DeviceListItem> m_items;
};
