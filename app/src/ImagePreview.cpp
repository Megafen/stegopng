#include "ImagePreview.h"

#include <QResizeEvent>

ImagePreview::ImagePreview(QWidget* parent)
    : QLabel(parent) {
    setAlignment(Qt::AlignCenter);
    setMinimumHeight(260);
    setText("PNG preview");
}

void ImagePreview::setImage(const QImage& image) {
    image_ = image;
    refreshPixmap();
}

void ImagePreview::resizeEvent(QResizeEvent* event) {
    QLabel::resizeEvent(event);
    refreshPixmap();
}

void ImagePreview::refreshPixmap() {
    if (image_.isNull()) {
        setPixmap(QPixmap());
        setText("PNG preview");
        return;
    }

    setText({});

    const QPixmap scaledPixmap = QPixmap::fromImage(image_).scaled(
        size(), Qt::KeepAspectRatio, Qt::SmoothTransformation);
    setPixmap(scaledPixmap);
}
