#include "StegoEngine.h"

#include <QCryptographicHash>
#include <QRandomGenerator>
#include <QtEndian>

namespace {
constexpr char kMagic[] = {'S', 'P', 'N', 'G'};
constexpr int kMagicSize = 4;
constexpr int kNonceSize = 16;
constexpr int kHeaderSize = 4 + 4 + 4 + 16; // magic + cipher length + crc32 + nonce
constexpr quint32 kMaxCipherSize = 100 * 1024 * 1024;

QByteArray toUtf8Bytes(const QString& text) {
    return text.toUtf8();
}
} // namespace

qsizetype StegoEngine::imageCapacityBytes(const QImage& image) {
    if (image.isNull()) {
        return 0;
    }

    // На каждый пиксель приходится 3 бита полезных данных: по одному биту
    // в каждом из цветовых каналов RGB.
    const qint64 totalBits = static_cast<qint64>(image.width()) * image.height() * 3;
    return static_cast<qsizetype>(totalBits / 8);
}

EncodeResult StegoEngine::embedMessage(const QImage& source, const QString& message, const QString& password) {
    EncodeResult result;

    if (source.isNull()) {
        result.error = "Изображение не загружено.";
        return result;
    }

    if (password.isEmpty()) {
        result.error = "Введите пароль.";
        return result;
    }

    QString payloadError;
    const QByteArray payload = buildPayload(message, password, &payloadError);
    if (!payloadError.isEmpty()) {
        result.error = payloadError;
        return result;
    }

    result.capacityBytes = imageCapacityBytes(source);
    result.payloadBytes = payload.size();

    if (payload.size() > result.capacityBytes) {
        result.error = QString("Сообщение слишком большое. Вместимость: %1 байт, требуется: %2 байт.")
                           .arg(result.capacityBytes)
                           .arg(payload.size());
        return result;
    }

    // Работаем с предсказуемым форматом пикселей, чтобы запись битов была стабильной.
    QImage image = source.convertToFormat(QImage::Format_RGBA8888);

    const int totalPayloadBits = payload.size() * 8;
    int bitIndex = 0;

    for (int y = 0; y < image.height() && bitIndex < totalPayloadBits; ++y) {
        for (int x = 0; x < image.width() && bitIndex < totalPayloadBits; ++x) {
            const QRgb pixel = image.pixel(x, y);
            int channels[3] = {qRed(pixel), qGreen(pixel), qBlue(pixel)};

            for (int channelIndex = 0; channelIndex < 3 && bitIndex < totalPayloadBits; ++channelIndex) {
                const int byteIndex = bitIndex / 8;
                const int bitInByte = 7 - (bitIndex % 8);
                const int payloadBit = (static_cast<unsigned char>(payload[byteIndex]) >> bitInByte) & 0x01;

                channels[channelIndex] = (channels[channelIndex] & 0xFE) | payloadBit;
                ++bitIndex;
            }

            image.setPixel(x, y, qRgba(channels[0], channels[1], channels[2], qAlpha(pixel)));
        }
    }

    result.ok = true;
    result.image = image;
    return result;
}

DecodeResult StegoEngine::extractMessage(const QImage& source, const QString& password) {
    DecodeResult result;

    if (source.isNull()) {
        result.error = "Изображение не загружено.";
        return result;
    }

    if (password.isEmpty()) {
        result.error = "Введите пароль.";
        return result;
    }

    const QImage image = source.convertToFormat(QImage::Format_RGBA8888);
    QByteArray bytes;
    bytes.reserve(imageCapacityBytes(image));

    uchar currentByte = 0;
    int bitsInCurrentByte = 0;

    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            const QRgb pixel = image.pixel(x, y);
            const int channels[3] = {qRed(pixel), qGreen(pixel), qBlue(pixel)};

            for (int channelIndex = 0; channelIndex < 3; ++channelIndex) {
                currentByte = static_cast<uchar>((currentByte << 1) | (channels[channelIndex] & 0x01));
                ++bitsInCurrentByte;

                if (bitsInCurrentByte != 8) {
                    continue;
                }

                bytes.append(static_cast<char>(currentByte));
                currentByte = 0;
                bitsInCurrentByte = 0;

                // Как только заголовок прочитан, можно проверить сигнатуру и понять,
                // сколько еще байт нужно дочитать.
                if (bytes.size() < kHeaderSize) {
                    continue;
                }

                if (QByteArrayView(bytes.constData(), kMagicSize) != QByteArrayView(kMagic, kMagicSize)) {
                    result.error = "Скрытое сообщение не найдено или формат поврежден.";
                    return result;
                }

                const quint32 cipherLen = bytesToUint32(bytes, 4);
                const qint64 totalNeeded = static_cast<qint64>(kHeaderSize) + cipherLen;

                if (totalNeeded > imageCapacityBytes(image) || cipherLen > kMaxCipherSize) {
                    result.error = "Заголовок сообщения поврежден.";
                    return result;
                }

                if (bytes.size() == totalNeeded) {
                    return parsePayload(bytes, password);
                }
            }
        }
    }

    result.error = "Не удалось полностью извлечь сообщение.";
    return result;
}

QByteArray StegoEngine::buildPayload(const QString& message, const QString& password, QString* error) {
    const QByteArray plain = toUtf8Bytes(message);
    if (plain.isEmpty()) {
        if (error) {
            *error = "Введите текст сообщения.";
        }
        return {};
    }

    QByteArray nonce(kNonceSize, Qt::Uninitialized);
    for (int i = 0; i < nonce.size(); ++i) {
        nonce[i] = static_cast<char>(QRandomGenerator::global()->bounded(0, 256));
    }

    const QByteArray cipher = encryptMessage(plain, password, nonce);
    const quint32 checksum = crc32(plain);

    QByteArray payload;
    payload.reserve(kHeaderSize + cipher.size());
    payload.append(kMagic, kMagicSize);
    payload.append(uint32ToBytes(static_cast<quint32>(cipher.size())));
    payload.append(uint32ToBytes(checksum));
    payload.append(nonce);
    payload.append(cipher);
    return payload;
}

DecodeResult StegoEngine::parsePayload(const QByteArray& payload, const QString& password) {
    DecodeResult result;

    if (payload.size() < kHeaderSize) {
        result.error = "Сообщение слишком короткое.";
        return result;
    }

    if (QByteArrayView(payload.constData(), kMagicSize) != QByteArrayView(kMagic, kMagicSize)) {
        result.error = "Сигнатура сообщения не совпадает.";
        return result;
    }

    const quint32 cipherLen = bytesToUint32(payload, 4);
    const quint32 expectedCrc = bytesToUint32(payload, 8);
    const QByteArray nonce = payload.mid(12, kNonceSize);
    const QByteArray cipher = payload.mid(kHeaderSize, cipherLen);

    if (cipher.size() != static_cast<int>(cipherLen)) {
        result.error = "Длина зашифрованных данных не совпадает.";
        return result;
    }

    const QByteArray plain = decryptMessage(cipher, password, nonce);
    if (crc32(plain) != expectedCrc) {
        result.error = "Неверный пароль или сообщение повреждено.";
        return result;
    }

    result.ok = true;
    result.message = QString::fromUtf8(plain);
    return result;
}

QByteArray StegoEngine::encryptMessage(const QByteArray& plain, const QString& password, const QByteArray& nonce) {
    const QByteArray stream = keystream(password, nonce, plain.size());
    QByteArray out = plain;

    for (int i = 0; i < out.size(); ++i) {
        out[i] = out[i] ^ stream[i];
    }

    return out;
}

QByteArray StegoEngine::decryptMessage(const QByteArray& cipher, const QString& password, const QByteArray& nonce) {
    return encryptMessage(cipher, password, nonce);
}

QByteArray StegoEngine::keystream(const QString& password, const QByteArray& nonce, int length) {
    QByteArray stream;
    stream.reserve(length);

    const QByteArray passwordBytes = password.toUtf8();
    quint32 counter = 0;

    while (stream.size() < length) {
        QByteArray block;
        block.reserve(passwordBytes.size() + nonce.size() + 4);
        block.append(passwordBytes);
        block.append(nonce);
        block.append(uint32ToBytes(counter));

        const QByteArray digest = QCryptographicHash::hash(block, QCryptographicHash::Sha256);
        const int remaining = qMin(length - stream.size(), digest.size());
        stream.append(digest.constData(), remaining);
        ++counter;
    }

    return stream;
}

quint32 StegoEngine::crc32(const QByteArray& data) {
    quint32 crc = 0xFFFFFFFFu;

    for (unsigned char byte : data) {
        crc ^= byte;
        for (int i = 0; i < 8; ++i) {
            const quint32 mask = -(crc & 1u);
            crc = (crc >> 1) ^ (0xEDB88320u & mask);
        }
    }

    return ~crc;
}

QByteArray StegoEngine::uint32ToBytes(quint32 value) {
    QByteArray out(4, Qt::Uninitialized);
    qToBigEndian(value, reinterpret_cast<uchar*>(out.data()));
    return out;
}

quint32 StegoEngine::bytesToUint32(const QByteArray& bytes, int offset) {
    return qFromBigEndian<quint32>(reinterpret_cast<const uchar*>(bytes.constData() + offset));
}
