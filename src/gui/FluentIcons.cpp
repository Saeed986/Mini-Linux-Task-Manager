#include "gui/FluentIcons.h"

#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPixmap>
#include <QtMath>

namespace taskmanager {
namespace {

QPixmap renderIconPixmap(FluentIconKind kind, const QColor &color, int logicalSize, qreal dpr)
{
    const int pixelSize = qRound(logicalSize * dpr);
    QPixmap pixmap(pixelSize, pixelSize);
    pixmap.setDevicePixelRatio(dpr);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.scale(logicalSize / 20.0, logicalSize / 20.0);

    QPen pen(color, 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);

    switch (kind) {
    case FluentIconKind::Processes: {
        painter.drawRoundedRect(QRectF(2.5, 2.5, 6.2, 6.2), 1.4, 1.4);
        painter.drawRoundedRect(QRectF(11.3, 2.5, 6.2, 6.2), 1.4, 1.4);
        painter.drawRoundedRect(QRectF(2.5, 11.3, 6.2, 6.2), 1.4, 1.4);
        painter.drawRoundedRect(QRectF(11.3, 11.3, 6.2, 6.2), 1.4, 1.4);
        break;
    }
    case FluentIconKind::Performance: {
        painter.drawRoundedRect(QRectF(2.5, 3.5, 15.0, 13.0), 2.0, 2.0);
        QPainterPath wave;
        wave.moveTo(4.3, 11.0);
        wave.lineTo(7.2, 11.0);
        wave.lineTo(9.0, 6.5);
        wave.lineTo(11.4, 13.5);
        wave.lineTo(13.1, 9.2);
        wave.lineTo(15.7, 9.2);
        painter.drawPath(wave);
        break;
    }
    case FluentIconKind::AppHistory: {
        painter.drawArc(QRectF(3.0, 3.0, 14.0, 14.0), 90 * 16, -270 * 16);
        QPainterPath arrow;
        arrow.moveTo(3.0, 6.2);
        arrow.lineTo(3.0, 9.5);
        arrow.lineTo(6.3, 9.5);
        painter.drawPath(arrow);
        painter.drawLine(QPointF(10.0, 6.5), QPointF(10.0, 10.3));
        painter.drawLine(QPointF(10.0, 10.3), QPointF(13.0, 12.0));
        break;
    }
    case FluentIconKind::StartupApps: {
        painter.drawArc(QRectF(2.8, 3.8, 14.4, 14.4), 20 * 16, 140 * 16);
        painter.drawLine(QPointF(10.0, 12.5), QPointF(13.8, 7.6));
        painter.setBrush(color);
        painter.drawEllipse(QPointF(10.0, 12.5), 1.2, 1.2);
        painter.setBrush(Qt::NoBrush);
        painter.drawLine(QPointF(5.2, 15.2), QPointF(14.8, 15.2));
        break;
    }
    case FluentIconKind::Users: {
        painter.drawEllipse(QPointF(10.0, 6.6), 3.1, 3.1);
        QPainterPath shoulders;
        shoulders.moveTo(4.0, 16.5);
        shoulders.quadTo(4.4, 12.0, 10.0, 12.0);
        shoulders.quadTo(15.6, 12.0, 16.0, 16.5);
        painter.drawPath(shoulders);
        break;
    }
    case FluentIconKind::Details: {
        for (int row = 0; row < 3; ++row) {
            const qreal y = 5.2 + row * 4.8;
            painter.setBrush(color);
            painter.drawEllipse(QPointF(3.8, y), 0.9, 0.9);
            painter.setBrush(Qt::NoBrush);
            painter.drawLine(QPointF(7.2, y), QPointF(16.8, y));
        }
        break;
    }
    case FluentIconKind::Services: {
        painter.drawEllipse(QPointF(10.0, 10.0), 2.8, 2.8);
        for (int i = 0; i < 6; ++i) {
            const qreal angle = qDegreesToRadians(i * 60.0);
            const qreal x1 = 10.0 + 4.3 * qCos(angle);
            const qreal y1 = 10.0 + 4.3 * qSin(angle);
            const qreal x2 = 10.0 + 6.7 * qCos(angle);
            const qreal y2 = 10.0 + 6.7 * qSin(angle);
            painter.drawLine(QPointF(x1, y1), QPointF(x2, y2));
        }
        break;
    }
    case FluentIconKind::Settings: {
        painter.drawEllipse(QPointF(10.0, 10.0), 2.6, 2.6);
        painter.drawEllipse(QPointF(10.0, 10.0), 5.6, 5.6);
        for (int i = 0; i < 8; ++i) {
            const qreal angle = qDegreesToRadians(i * 45.0);
            const qreal x1 = 10.0 + 5.8 * qCos(angle);
            const qreal y1 = 10.0 + 5.8 * qSin(angle);
            const qreal x2 = 10.0 + 7.4 * qCos(angle);
            const qreal y2 = 10.0 + 7.4 * qSin(angle);
            painter.drawLine(QPointF(x1, y1), QPointF(x2, y2));
        }
        break;
    }
    case FluentIconKind::Menu: {
        painter.drawLine(QPointF(3.2, 5.5), QPointF(16.8, 5.5));
        painter.drawLine(QPointF(3.2, 10.0), QPointF(16.8, 10.0));
        painter.drawLine(QPointF(3.2, 14.5), QPointF(16.8, 14.5));
        break;
    }
    case FluentIconKind::Search: {
        painter.drawEllipse(QPointF(8.6, 8.6), 4.8, 4.8);
        painter.drawLine(QPointF(12.2, 12.2), QPointF(16.6, 16.6));
        break;
    }
    case FluentIconKind::Pause: {
        painter.drawLine(QPointF(7.2, 4.5), QPointF(7.2, 15.5));
        painter.drawLine(QPointF(12.8, 4.5), QPointF(12.8, 15.5));
        break;
    }
    case FluentIconKind::Play: {
        QPainterPath triangle;
        triangle.moveTo(6.2, 4.4);
        triangle.lineTo(15.2, 10.0);
        triangle.lineTo(6.2, 15.6);
        triangle.closeSubpath();
        painter.drawPath(triangle);
        break;
    }
    case FluentIconKind::Refresh: {
        painter.drawArc(QRectF(3.5, 3.5, 13.0, 13.0), 40 * 16, 285 * 16);
        QPainterPath tip;
        tip.moveTo(13.2, 3.4);
        tip.lineTo(16.5, 4.6);
        tip.lineTo(15.2, 7.8);
        painter.drawPath(tip);
        break;
    }
    case FluentIconKind::Speed: {
        painter.drawEllipse(QPointF(10.0, 10.5), 6.5, 6.5);
        painter.drawLine(QPointF(10.0, 10.5), QPointF(13.2, 7.3));
        painter.drawLine(QPointF(8.0, 2.6), QPointF(12.0, 2.6));
        break;
    }
    case FluentIconKind::ProcessDefault: {
        painter.drawRoundedRect(QRectF(3.0, 3.5, 14.0, 13.0), 2.2, 2.2);
        painter.drawLine(QPointF(3.2, 7.2), QPointF(16.8, 7.2));
        break;
    }
    }

    return pixmap;
}

} // namespace

QIcon createFluentIcon(FluentIconKind kind, const QColor &color, int logicalSize)
{
    QIcon icon;
    icon.addPixmap(renderIconPixmap(kind, color, logicalSize, 1.0));
    icon.addPixmap(renderIconPixmap(kind, color, logicalSize, 2.0));
    return icon;
}

} // namespace taskmanager

