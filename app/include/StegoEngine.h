#pragma once

#include <QByteArray>
#include <QImage>
#include <QString>

/**
 * @brief Результат операции встраивания сообщения.
 *
 * Структура используется UI-слоем для отображения статуса операции:
 * была ли она успешной, сколько места доступно в изображении и сколько
 * байт заняла записанная полезная нагрузка.
 */
struct EncodeResult {
    bool ok = false;
    QString error;
    QImage image;
    qsizetype capacityBytes = 0;
    qsizetype payloadBytes = 0;
};

/**
 * @brief Результат извлечения скрытого сообщения.
 */
struct DecodeResult {
    bool ok = false;
    QString error;
    QString message;
};

/**
 * @brief Ядро приложения, реализующее стеганографию для PNG-изображений.
 *
 * Класс не зависит от интерфейса и может использоваться отдельно от UI.
 * Он отвечает за:
 * - расчет вместимости изображения;
 * - упаковку сообщения в служебный формат;
 * - простое шифрование по паролю;
 * - запись и чтение битов из каналов RGB.
 */
class StegoEngine {
public:
    /**
     * @brief Возвращает приблизительную вместимость изображения в байтах.
     *
     * Используются младшие биты трех цветовых каналов: R, G и B.
     * Альфа-канал не меняется.
     */
    static qsizetype imageCapacityBytes(const QImage& image);

    /**
     * @brief Встраивает сообщение в изображение.
     * @param source Исходное изображение.
     * @param message Текст, который нужно скрыть.
     * @param password Пароль для шифрования.
     */
    static EncodeResult embedMessage(
        const QImage& source,
        const QString& message,
        const QString& password);

    /**
     * @brief Извлекает сообщение из изображения.
     * @param source Изображение с предположительно скрытыми данными.
     * @param password Пароль, использованный при встраивании.
     */
    static DecodeResult extractMessage(
        const QImage& source,
        const QString& password);

private:
    /**
     * @brief Формирует полезную нагрузку, которую можно записать в изображение.
     *
     * Формат payload:
     * [magic][cipherLen][crc32][nonce][cipherText]
     */
    static QByteArray buildPayload(const QString& message, const QString& password, QString* error);

    /**
     * @brief Проверяет и разбирает извлеченную полезную нагрузку.
     */
    static DecodeResult parsePayload(const QByteArray& payload, const QString& password);

    /**
     * @brief Шифрует сообщение потоковым XOR-шифрованием.
     */
    static QByteArray encryptMessage(const QByteArray& plain, const QString& password, const QByteArray& nonce);

    /**
     * @brief Расшифровывает сообщение тем же способом, что и шифрование.
     */
    static QByteArray decryptMessage(const QByteArray& cipher, const QString& password, const QByteArray& nonce);

    /**
     * @brief Генерирует псевдослучайный поток байтов на основе пароля и nonce.
     */
    static QByteArray keystream(const QString& password, const QByteArray& nonce, int length);

    /**
     * @brief Считает CRC32 для проверки целостности исходного сообщения.
     */
    static quint32 crc32(const QByteArray& data);

    static QByteArray uint32ToBytes(quint32 value);
    static quint32 bytesToUint32(const QByteArray& bytes, int offset);
};
