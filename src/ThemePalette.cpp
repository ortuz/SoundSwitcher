#include "ThemePalette.h"

#include <QtMath>

#include <cmath>

namespace {

const QColor kBackground(10, 15, 21);
const QColor kDarkInk(6, 17, 13);
const QColor kWhite(255, 255, 255);
const QColor kBlack(0, 0, 0);

QColor mixColors(const QColor &a, const QColor &b, qreal bWeight)
{
    const qreal t = qBound(0.0, bWeight, 1.0);
    const qreal inverse = 1.0 - t;
    return QColor(
        qRound(a.red() * inverse + b.red() * t),
        qRound(a.green() * inverse + b.green() * t),
        qRound(a.blue() * inverse + b.blue() * t),
        255);
}

qreal linearChannel(int value)
{
    const qreal channel = value / 255.0;
    return channel <= 0.03928 ? channel / 12.92 : std::pow((channel + 0.055) / 1.055, 2.4);
}

qreal relativeLuminance(const QColor &color)
{
    return 0.2126 * linearChannel(color.red())
        + 0.7152 * linearChannel(color.green())
        + 0.0722 * linearChannel(color.blue());
}

qreal contrastRatio(const QColor &a, const QColor &b)
{
    const qreal first = relativeLuminance(a);
    const qreal second = relativeLuminance(b);
    return (qMax(first, second) + 0.05) / (qMin(first, second) + 0.05);
}

QColor ensureReadableOnDark(const QColor &color, qreal minimumRatio)
{
    QColor result = color;
    for (int step = 0; step < 16 && contrastRatio(result, kBackground) < minimumRatio; ++step)
        result = mixColors(result, kWhite, 0.12);
    return result;
}

} // namespace

ThemePalette::ThemePalette(QObject *parent)
    : ThemePalette(defaultColor(), parent)
{
}

ThemePalette::ThemePalette(const QColor &initialColor, QObject *parent)
    : QObject(parent)
    , m_baseColor(isValidAccent(initialColor) ? initialColor : defaultColor())
{
    m_baseColor.setAlpha(255);
    recalculate();
}

QString ThemePalette::defaultColorHex()
{
    return QStringLiteral("#43e3a7");
}

QColor ThemePalette::defaultColor()
{
    return QColor(defaultColorHex());
}

bool ThemePalette::isValidAccent(const QColor &color)
{
    return color.isValid();
}

bool ThemePalette::setBaseColor(const QColor &color)
{
    if (!isValidAccent(color))
        return false;

    QColor normalized = color;
    normalized.setAlpha(255);
    if (normalized == m_baseColor)
        return false;

    m_baseColor = normalized;
    recalculate();
    emit changed();
    return true;
}

void ThemePalette::recalculate()
{
    m_accent = m_baseColor;
    m_accentText = ensureReadableOnDark(m_baseColor, 4.5);
    m_accentHover = mixColors(m_baseColor, kWhite, 0.16);
    m_accentStrong = mixColors(m_baseColor, kBlack, 0.16);
    m_accentSoft = mixColors(m_baseColor, kBackground, 0.82);
    m_accentFaint = mixColors(m_baseColor, kBackground, 0.92);
    m_accentBorder = mixColors(m_accentText, kBackground, 0.65);

    const qreal darkContrast = contrastRatio(m_baseColor, kDarkInk);
    const qreal lightContrast = contrastRatio(m_baseColor, kWhite);
    m_darkOnAccent = darkContrast >= lightContrast;
    m_onAccent = m_darkOnAccent ? kDarkInk : kWhite;
}
