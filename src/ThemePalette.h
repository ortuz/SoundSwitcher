#pragma once

#include <QColor>
#include <QObject>
#include <QString>

class ThemePalette final : public QObject
{
    Q_OBJECT

    Q_PROPERTY(QColor baseColor READ baseColor NOTIFY changed)
    Q_PROPERTY(QString baseHex READ baseHex NOTIFY changed)
    Q_PROPERTY(QColor accent READ accent NOTIFY changed)
    Q_PROPERTY(QColor accentText READ accentText NOTIFY changed)
    Q_PROPERTY(QColor accentHover READ accentHover NOTIFY changed)
    Q_PROPERTY(QColor accentStrong READ accentStrong NOTIFY changed)
    Q_PROPERTY(QColor accentSoft READ accentSoft NOTIFY changed)
    Q_PROPERTY(QColor accentFaint READ accentFaint NOTIFY changed)
    Q_PROPERTY(QColor accentBorder READ accentBorder NOTIFY changed)
    Q_PROPERTY(QColor onAccent READ onAccent NOTIFY changed)
    Q_PROPERTY(bool darkOnAccent READ darkOnAccent NOTIFY changed)

public:
    explicit ThemePalette(QObject *parent = nullptr);
    explicit ThemePalette(const QColor &initialColor, QObject *parent = nullptr);

    static QString defaultColorHex();
    static QColor defaultColor();

    QColor baseColor() const { return m_baseColor; }
    QString baseHex() const { return m_baseColor.name(QColor::HexRgb); }
    QColor accent() const { return m_accent; }
    QColor accentText() const { return m_accentText; }
    QColor accentHover() const { return m_accentHover; }
    QColor accentStrong() const { return m_accentStrong; }
    QColor accentSoft() const { return m_accentSoft; }
    QColor accentFaint() const { return m_accentFaint; }
    QColor accentBorder() const { return m_accentBorder; }
    QColor onAccent() const { return m_onAccent; }
    bool darkOnAccent() const { return m_darkOnAccent; }

    bool setBaseColor(const QColor &color);
    static bool isValidAccent(const QColor &color);

signals:
    void changed();

private:
    void recalculate();

    QColor m_baseColor;
    QColor m_accent;
    QColor m_accentText;
    QColor m_accentHover;
    QColor m_accentStrong;
    QColor m_accentSoft;
    QColor m_accentFaint;
    QColor m_accentBorder;
    QColor m_onAccent;
    bool m_darkOnAccent = false;
};
