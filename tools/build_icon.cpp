#include <QBuffer>
#include <QFile>
#include <QImage>
#include <QPainter>
#include <QSvgRenderer>
#include <QDataStream>
#include <QByteArray>
#include <QVector>

int main(int argc, char** argv) {
    if (argc != 3) return 2;
    QSvgRenderer renderer(QString::fromLocal8Bit(argv[1]));
    if (!renderer.isValid()) return 3;

    const QVector<int> sizes{16, 24, 32, 48, 64, 128, 256};
    QVector<QByteArray> pngImages;
    pngImages.reserve(sizes.size());
    for (int size : sizes) {
        QImage image(size, size, QImage::Format_ARGB32);
        image.fill(Qt::transparent);
        QPainter painter(&image);
        painter.setRenderHint(QPainter::Antialiasing);
        renderer.render(&painter, QRectF(0, 0, size, size));
        painter.end();
        QByteArray png;
        QBuffer buffer(&png);
        if (!buffer.open(QIODevice::WriteOnly) || !image.save(&buffer, "PNG")) return 4;
        pngImages.push_back(png);
    }

    QFile output(QString::fromLocal8Bit(argv[2]));
    if (!output.open(QIODevice::WriteOnly)) return 5;
    QDataStream stream(&output);
    stream.setByteOrder(QDataStream::LittleEndian);
    stream << quint16(0) << quint16(1) << quint16(sizes.size());

    quint32 offset = quint32(6 + 16 * sizes.size());
    for (int i = 0; i < sizes.size(); ++i) {
        const quint8 dimension = sizes[i] == 256 ? 0 : quint8(sizes[i]);
        stream << dimension << dimension << quint8(0) << quint8(0)
               << quint16(1) << quint16(32)
               << quint32(pngImages[i].size()) << offset;
        offset += quint32(pngImages[i].size());
    }
    for (const auto& png : pngImages) {
        if (stream.writeRawData(png.constData(), png.size()) != png.size()) return 6;
    }
    return 0;
}
