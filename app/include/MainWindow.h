#pragma once

#include <QImage>
#include <QMainWindow>

class QLabel;
class QLineEdit;
class QPushButton;
class QTextEdit;
class ImagePreview;

/**
 * @brief Главное окно приложения.
 *
 * Класс отвечает только за пользовательский интерфейс: создание элементов,
 * обработку действий пользователя и передачу данных в StegoEngine.
 */
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

private slots:
    void openImage();
    void saveEncodedImage();
    void embedMessage();
    void extractMessage();
    void clearAll();

private:
    /** @brief Создает и связывает элементы интерфейса. */
    void buildUi();

    /** @brief Применяет базовое оформление приложения. */
    void applyStyle();

    /** @brief Обновляет строку статуса и выделяет сообщения об ошибке. */
    void updateStatus(const QString& text, bool isError = false);

    /** @brief Обновляет информацию о текущем файле и доступной вместимости. */
    void refreshMeta();

    /** @brief Проверяет, что пользователь загрузил изображение перед операцией. */
    bool ensureImageLoaded() const;

    QImage sourceImage_;
    QImage encodedImage_;
    QString currentImagePath_;

    ImagePreview* preview_ = nullptr;
    QTextEdit* messageEdit_ = nullptr;
    QLineEdit* passwordEdit_ = nullptr;
    QLabel* fileLabel_ = nullptr;
    QLabel* capacityLabel_ = nullptr;
    QLabel* statusLabel_ = nullptr;
    QPushButton* saveButton_ = nullptr;
};
