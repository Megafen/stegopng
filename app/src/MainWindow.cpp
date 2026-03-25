#include "MainWindow.h"

#include "ImagePreview.h"
#include "StegoEngine.h"

#include <QApplication>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QStandardPaths>
#include <QTextEdit>
#include <QVBoxLayout>
#include <QWidget>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent) {
    buildUi();
    applyStyle();
    refreshMeta();
    updateStatus("Откройте PNG-файл, чтобы начать работу.");
}

void MainWindow::buildUi() {
    setWindowTitle("StegoPixel");
    resize(1080, 680);
    setMinimumSize(900, 580);

    auto* central = new QWidget(this);
    auto* root = new QVBoxLayout(central);
    root->setContentsMargins(18, 18, 18, 18);
    root->setSpacing(14);

    auto* topBar = new QHBoxLayout();
    topBar->setSpacing(10);

    auto* openButton = new QPushButton("Open PNG", this);
    auto* embedButton = new QPushButton("Embed", this);
    auto* extractButton = new QPushButton("Extract", this);
    saveButton_ = new QPushButton("Save As", this);
    auto* clearButton = new QPushButton("Clear", this);

    saveButton_->setEnabled(false);

    topBar->addWidget(openButton);
    topBar->addWidget(embedButton);
    topBar->addWidget(extractButton);
    topBar->addWidget(saveButton_);
    topBar->addWidget(clearButton);
    topBar->addStretch(1);

    auto* content = new QHBoxLayout();
    content->setSpacing(14);

    auto* leftCard = new QWidget(this);
    auto* leftLayout = new QVBoxLayout(leftCard);
    leftLayout->setContentsMargins(16, 16, 16, 16);
    leftLayout->setSpacing(10);

    auto* title = new QLabel("Сообщение", this);
    messageEdit_ = new QTextEdit(this);
    messageEdit_->setPlaceholderText("Введите текст, который нужно скрыть в PNG...");

    auto* passwordTitle = new QLabel("Пароль", this);
    passwordEdit_ = new QLineEdit(this);
    passwordEdit_->setPlaceholderText("Введите пароль для встраивания и извлечения");
    passwordEdit_->setEchoMode(QLineEdit::Password);

    fileLabel_ = new QLabel(this);
    capacityLabel_ = new QLabel(this);

    leftLayout->addWidget(title);
    leftLayout->addWidget(messageEdit_, 1);
    leftLayout->addWidget(passwordTitle);
    leftLayout->addWidget(passwordEdit_);
    leftLayout->addSpacing(8);
    leftLayout->addWidget(fileLabel_);
    leftLayout->addWidget(capacityLabel_);

    auto* rightCard = new QWidget(this);
    auto* rightLayout = new QVBoxLayout(rightCard);
    rightLayout->setContentsMargins(16, 16, 16, 16);
    rightLayout->setSpacing(10);

    auto* previewTitle = new QLabel("Предпросмотр", this);
    preview_ = new ImagePreview(this);

    rightLayout->addWidget(previewTitle);
    rightLayout->addWidget(preview_, 1);

    content->addWidget(leftCard, 1);
    content->addWidget(rightCard, 1);

    statusLabel_ = new QLabel(this);

    root->addLayout(topBar);
    root->addLayout(content, 1);
    root->addWidget(statusLabel_);

    setCentralWidget(central);

    connect(openButton, &QPushButton::clicked, this, &MainWindow::openImage);
    connect(embedButton, &QPushButton::clicked, this, &MainWindow::embedMessage);
    connect(extractButton, &QPushButton::clicked, this, &MainWindow::extractMessage);
    connect(saveButton_, &QPushButton::clicked, this, &MainWindow::saveEncodedImage);
    connect(clearButton, &QPushButton::clicked, this, &MainWindow::clearAll);
}

void MainWindow::applyStyle() {
    qApp->setStyleSheet(R"(
        QWidget {
            background: #111315;
            color: #E9EDF4;
            font-family: "Segoe UI";
            font-size: 13px;
        }
        QMainWindow {
            background: #111315;
        }
        QPushButton {
            background: #1A1E23;
            border: 1px solid #2C333B;
            border-radius: 10px;
            padding: 9px 14px;
            min-height: 18px;
        }
        QPushButton:hover {
            background: #21262D;
        }
        QPushButton:pressed {
            background: #2A3139;
        }
        QPushButton:disabled {
            color: #7E8793;
            background: #171A1E;
        }
        QTextEdit, QLineEdit {
            background: #171B20;
            border: 1px solid #2C333B;
            border-radius: 10px;
            padding: 10px;
            selection-background-color: #32445C;
        }
        QLabel {
            color: #B9C3D1;
        }
        ImagePreview {
            background: #171B20;
            border: 1px solid #2C333B;
            border-radius: 14px;
        }
    )");
}

void MainWindow::openImage() {
    const QString startDir = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    const QString path = QFileDialog::getOpenFileName(
        this,
        "Открыть PNG",
        startDir,
        "PNG Images (*.png)");

    if (path.isEmpty()) {
        return;
    }

    QImage image(path);
    if (image.isNull()) {
        updateStatus("Не удалось открыть PNG-файл.", true);
        return;
    }

    sourceImage_ = image;
    encodedImage_ = QImage();
    currentImagePath_ = path;

    preview_->setImage(sourceImage_);
    refreshMeta();
    updateStatus("Изображение успешно загружено.");
}

void MainWindow::embedMessage() {
    if (!ensureImageLoaded()) {
        return;
    }

    const auto result = StegoEngine::embedMessage(sourceImage_, messageEdit_->toPlainText(), passwordEdit_->text());
    if (!result.ok) {
        updateStatus(result.error, true);
        return;
    }

    encodedImage_ = result.image;
    preview_->setImage(encodedImage_);
    saveButton_->setEnabled(true);

    updateStatus(QString("Сообщение встроено: %1 байт из доступных %2 байт.")
                     .arg(result.payloadBytes)
                     .arg(result.capacityBytes));
}

void MainWindow::extractMessage() {
    if (!ensureImageLoaded()) {
        return;
    }

    // Если пользователь уже выполнил встраивание в рамках текущей сессии,
    // читаем данные из обновленного изображения. Иначе работаем с исходным файлом.
    const QImage targetImage = encodedImage_.isNull() ? sourceImage_ : encodedImage_;
    const auto result = StegoEngine::extractMessage(targetImage, passwordEdit_->text());

    if (!result.ok) {
        updateStatus(result.error, true);
        return;
    }

    messageEdit_->setPlainText(result.message);
    updateStatus("Сообщение успешно извлечено.");
}

void MainWindow::saveEncodedImage() {
    if (encodedImage_.isNull()) {
        updateStatus("Сначала встроите сообщение в изображение.", true);
        return;
    }

    const QFileInfo info(currentImagePath_);
    const QString defaultName = info.dir().filePath(info.completeBaseName() + "_encoded.png");
    const QString path = QFileDialog::getSaveFileName(
        this,
        "Сохранить PNG",
        defaultName,
        "PNG Images (*.png)");

    if (path.isEmpty()) {
        return;
    }

    if (!encodedImage_.save(path, "PNG")) {
        updateStatus("Не удалось сохранить PNG-файл.", true);
        return;
    }

    updateStatus("Файл сохранен: " + path);
}

void MainWindow::clearAll() {
    sourceImage_ = QImage();
    encodedImage_ = QImage();
    currentImagePath_.clear();

    preview_->setImage(QImage());
    messageEdit_->clear();
    passwordEdit_->clear();

    refreshMeta();
    saveButton_->setEnabled(false);
    updateStatus("Данные очищены.");
}

void MainWindow::updateStatus(const QString& text, bool isError) {
    statusLabel_->setText(text);
    statusLabel_->setStyleSheet(isError ? "color: #FF8A8A;" : "color: #A9D1A7;");
}

void MainWindow::refreshMeta() {
    if (sourceImage_.isNull()) {
        fileLabel_->setText("Файл: —");
        capacityLabel_->setText("Вместимость: —");
        saveButton_->setEnabled(false);
        return;
    }

    const QFileInfo info(currentImagePath_);
    const auto capacity = StegoEngine::imageCapacityBytes(sourceImage_);

    fileLabel_->setText(QString("Файл: %1 (%2 × %3)")
                            .arg(info.fileName())
                            .arg(sourceImage_.width())
                            .arg(sourceImage_.height()));
    capacityLabel_->setText(QString("Вместимость: примерно %1 байт скрытых данных")
                                .arg(capacity));
}

bool MainWindow::ensureImageLoaded() const {
    if (!sourceImage_.isNull()) {
        return true;
    }

    QMessageBox::warning(
        const_cast<MainWindow*>(this),
        "Нет изображения",
        "Сначала откройте PNG-файл.");
    return false;
}
