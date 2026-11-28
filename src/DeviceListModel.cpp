#include "DeviceListModel.h"

DeviceListModel::DeviceListModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int DeviceListModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid())
        return 0;
    return static_cast<int>(m_items.size());
}

QVariant DeviceListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_items.size())
        return {};

    const DeviceListItem &item = m_items.at(index.row());
    switch (role) {
    case DeviceIdRole:
        return item.id;
    case NameRole:
        return item.name;
    case DetailRole:
        return item.detail;
    case ActiveRole:
        return item.active;
    case DefaultRole:
        return item.isDefault;
    case ConfiguredRole:
        return item.configured;
    case StateLabelRole:
        return item.stateLabel;
    case StateRole:
        return item.state;
    case FormFactorRole:
        return item.formFactor;
    default:
        return {};
    }
}

QHash<int, QByteArray> DeviceListModel::roleNames() const
{
    return {
        { DeviceIdRole, QByteArrayLiteral("deviceId") },
        { NameRole, QByteArrayLiteral("name") },
        { DetailRole, QByteArrayLiteral("detail") },
        { ActiveRole, QByteArrayLiteral("active") },
        { DefaultRole, QByteArrayLiteral("isDefault") },
        { ConfiguredRole, QByteArrayLiteral("configured") },
        { StateLabelRole, QByteArrayLiteral("stateLabel") },
        { StateRole, QByteArrayLiteral("state") },
        { FormFactorRole, QByteArrayLiteral("formFactor") },
    };
}

bool DeviceListModel::equalItem(const DeviceListItem &a, const DeviceListItem &b)
{
    return a.id == b.id
        && a.name == b.name
        && a.detail == b.detail
        && a.stateLabel == b.stateLabel
        && a.active == b.active
        && a.isDefault == b.isDefault
        && a.configured == b.configured
        && a.state == b.state
        && a.formFactor == b.formFactor;
}

void DeviceListModel::setItems(const QVector<DeviceListItem> &items)
{
    bool sameOrder = items.size() == m_items.size();
    if (sameOrder) {
        for (int row = 0; row < items.size(); ++row) {
            if (items.at(row).id != m_items.at(row).id) {
                sameOrder = false;
                break;
            }
        }
    }

    if (sameOrder) {
        bool changed = false;
        for (int row = 0; row < items.size(); ++row) {
            if (!equalItem(items.at(row), m_items.at(row))) {
                changed = true;
                break;
            }
        }
        if (!changed)
            return;

        m_items = items;
        if (!m_items.isEmpty())
            emit dataChanged(index(0), index(static_cast<int>(m_items.size()) - 1));
        return;
    }

    beginResetModel();
    m_items = items;
    endResetModel();
}
