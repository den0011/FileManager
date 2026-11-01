#include "operationprogressdialog.h"
#include <QGridLayout>
#include <QMessageBox>

OperationProgressDialog::OperationProgressDialog(const QString &operationType, QWidget *parent)
    : QDialog(parent)
    , m_operationType(operationType)
    , m_isPaused(false)
    , m_finished(false)
    , m_totalBytes(0)
    , m_processedBytes(0)
    , m_currentSpeed(0)
{
    setWindowTitle(m_operationType);
    setMinimumWidth(500);
    setModal(true);

    setupUI();

    m_updateTimer = new QTimer(this);
    connect(m_updateTimer, &QTimer::timeout, this, &OperationProgressDialog::updateDisplay);
    m_updateTimer->start(500);

    m_timer.start();
}

OperationProgressDialog::~OperationProgressDialog()
{
}

void OperationProgressDialog::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(10);

    m_statusLabel = new QLabel("Инициализация...");
    m_statusLabel->setStyleSheet("font-weight: bold; font-size: 10pt;");
    mainLayout->addWidget(m_statusLabel);

    mainLayout->addSpacing(5);

    QLabel *fileHeaderLabel = new QLabel("Текущий файл:");
    mainLayout->addWidget(fileHeaderLabel);

    m_currentFileLabel = new QLabel("--");
    m_currentFileLabel->setWordWrap(true);
    m_currentFileLabel->setStyleSheet("color: #555; padding: 5px; background-color: #f5f5f5; border-radius: 3px;");
    m_currentFileLabel->setMaximumHeight(50);
    mainLayout->addWidget(m_currentFileLabel);

    mainLayout->addSpacing(10);

    QLabel *overallHeaderLabel = new QLabel("Общий прогресс:");
    mainLayout->addWidget(overallHeaderLabel);

    m_overallProgressBar = new QProgressBar();
    m_overallProgressBar->setMinimum(0);
    m_overallProgressBar->setMaximum(100);
    m_overallProgressBar->setValue(0);
    m_overallProgressBar->setTextVisible(true);
    m_overallProgressBar->setFormat("%p%");
    mainLayout->addWidget(m_overallProgressBar);

    QGridLayout *statsLayout = new QGridLayout();
    statsLayout->setColumnStretch(1, 1);

    QLabel *processedLabel = new QLabel("Обработано:");
    m_processedSizeLabel = new QLabel("0 Б / 0 Б");
    m_processedSizeLabel->setStyleSheet("font-family: monospace;");
    statsLayout->addWidget(processedLabel, 0, 0);
    statsLayout->addWidget(m_processedSizeLabel, 0, 1);

    QLabel *speedLabel = new QLabel("Скорость:");
    m_speedLabel = new QLabel("0 Б/с");
    m_speedLabel->setStyleSheet("font-family: monospace;");
    statsLayout->addWidget(speedLabel, 1, 0);
    statsLayout->addWidget(m_speedLabel, 1, 1);

    QLabel *elapsedLabel = new QLabel("Прошло:");
    m_elapsedLabel = new QLabel("00:00");
    m_elapsedLabel->setStyleSheet("font-family: monospace;");
    statsLayout->addWidget(elapsedLabel, 2, 0);
    statsLayout->addWidget(m_elapsedLabel, 2, 1);

    QLabel *remainingLabel = new QLabel("Осталось:");
    m_remainingLabel = new QLabel("--:--");
    m_remainingLabel->setStyleSheet("font-family: monospace;");
    statsLayout->addWidget(remainingLabel, 3, 0);
    statsLayout->addWidget(m_remainingLabel, 3, 1);

    mainLayout->addLayout(statsLayout);

    mainLayout->addSpacing(10);

    QHBoxLayout *buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();

    m_pauseButton = new QPushButton("Пауза");
    m_pauseButton->setMinimumWidth(80);
    connect(m_pauseButton, &QPushButton::clicked, this, &OperationProgressDialog::onPauseClicked);
    buttonLayout->addWidget(m_pauseButton);

    m_cancelButton = new QPushButton("Отмена");
    m_cancelButton->setMinimumWidth(80);
    connect(m_cancelButton, &QPushButton::clicked, this, &OperationProgressDialog::onCancelClicked);
    buttonLayout->addWidget(m_cancelButton);

    mainLayout->addLayout(buttonLayout);
}

void OperationProgressDialog::setStatus(const QString &status)
{
    m_statusLabel->setText(status);
}

void OperationProgressDialog::setCurrentFile(const QString &fileName)
{
    m_currentFileLabel->setText(fileName);
}

void OperationProgressDialog::setOverallProgress(qint64 current, qint64 total)
{
    m_processedBytes = current;
    m_totalBytes = total;

    if (total > 0) {
        int percent = static_cast<int>((current * 100) / total);
        m_overallProgressBar->setValue(percent);
    }

    m_processedSizeLabel->setText(
        FileUtils::formatSize(current) + " / " + FileUtils::formatSize(total)
    );

    calculateEstimates();
}

void OperationProgressDialog::setSpeed(double bytesPerSecond)
{
    m_currentSpeed = bytesPerSecond;
    m_speedLabel->setText(FileUtils::formatSize(static_cast<qint64>(bytesPerSecond)) + "/с");

    calculateEstimates();
}

void OperationProgressDialog::calculateEstimates()
{
    if (m_totalBytes <= 0 || m_processedBytes <= 0) {
        return;
    }

    if (m_currentSpeed > 0) {
        qint64 remainingBytes = m_totalBytes - m_processedBytes;
        qint64 remainingSeconds = static_cast<qint64>(remainingBytes / m_currentSpeed);
        m_remainingLabel->setText(FileUtils::formatTime(remainingSeconds));
    }
}

void OperationProgressDialog::updateDisplay()
{
    if (!m_isPaused) {
        qint64 elapsed = m_timer.elapsed() / 1000;
        m_elapsedLabel->setText(FileUtils::formatTime(elapsed));
    }
}

void OperationProgressDialog::onPauseClicked()
{
    m_isPaused = !m_isPaused;

    if (m_isPaused) {
        m_pauseButton->setText("Продолжить");
        m_statusLabel->setText("Приостановлено");
        emit paused();
    } else {
        m_pauseButton->setText("Пауза");
        m_statusLabel->setText("Выполнение...");
        emit resumed();
    }
}

void OperationProgressDialog::onCancelClicked()
{
    int ret = QMessageBox::question(
        this,
        "Отмена операции",
        "Вы уверены, что хотите отменить эту операцию?",
        QMessageBox::Yes | QMessageBox::No
    );

    if (ret == QMessageBox::Yes) {
        m_statusLabel->setText("Отмена...");
        m_pauseButton->setEnabled(false);
        m_cancelButton->setEnabled(false);
        emit cancelled();
    }
}

void OperationProgressDialog::reject()
{
    // Закрытие окна во время выполнения операции = отмена
    if (!m_finished) {
        onCancelClicked();
        return;
    }
    QDialog::reject();
}

void OperationProgressDialog::onOperationFinished(bool success, const QString &message)
{
    m_finished = true;
    m_updateTimer->stop();

    if (success) {
        m_statusLabel->setText("Завершено!");
        m_overallProgressBar->setValue(100);

        QTimer::singleShot(1000, this, &QDialog::accept);
    } else {
        m_statusLabel->setText("Ошибка: " + message);
        m_pauseButton->setEnabled(false);
        m_cancelButton->setText("Закрыть");

        disconnect(m_cancelButton, &QPushButton::clicked, this, &OperationProgressDialog::onCancelClicked);
        connect(m_cancelButton, &QPushButton::clicked, this, &QDialog::reject);
    }
}
