#pragma once

#include <QLabel>
#include <QPixmap>

/**
 * @brief Небольшой виджет для отображения изображения в интерфейсе.
 *
 * Виджет хранит исходный QImage и автоматически пересчитывает превью,
 * когда окно меняет размер.
 */
class ImagePreview : public QLabel {
    Q_OBJECT

public:
    explicit ImagePreview(QWidget* parent = nullptr);

    /** @brief Устанавливает изображение для превью. */
    void setImage(const QImage& image);

    /** @brief Возвращает текущее изображение без изменений. */
    const QImage& image() const { return image_; }

protected:
    void resizeEvent(QResizeEvent* event) override;

private:
    /** @brief Пересоздает pixmap с учетом текущего размера виджета. */
    void refreshPixmap();

    QImage image_;
};
