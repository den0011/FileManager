#ifndef OPERATIONPROGRESSDIALOG_H
#define OPERATIONPROGRESSDIALOG_H

#include <QDialog>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QTime>
#include <QTimer>
#include <QElapsedTimer>
#include "fileutils.h"

class OperationProgressDialog : public QDialog
{
    Q_OBJECT

public:
    explicit OperationProgressDialog(const QString &operationType, QWidget *parent = nullptr);
    ~OperationProgressDialog();

    void reject() override;

public slots:
    void setStatus(const QString &status);
    void setCurrentFile(const QString &fileName);
    void setOverallProgress(qint64 current, qint64 total);
    void setSpeed(double bytesPerSecond);
    void onOperationFinished(bool success, const QString &message);

signals:
    void cancelled();
    void paused();
    void resumed();

private slots:
    void onPauseClicked();
    void onCancelClicked();
    void updateDisplay();

private:
    void setupUI();
    void calculateEstimates();

    QString m_operationType;

    QLabel *m_statusLabel;
    QLabel *m_currentFileLabel;
    QProgressBar *m_overallProgressBar;
    QLabel *m_processedSizeLabel;
    QLabel *m_speedLabel;
    QLabel *m_elapsedLabel;
    QLabel *m_remainingLabel;
    QPushButton *m_pauseButton;
    QPushButton *m_cancelButton;

    bool m_isPaused;
    bool m_finished;
    QElapsedTimer m_timer;
    qint64 m_totalBytes;
    qint64 m_processedBytes;
    double m_currentSpeed;

    QTimer *m_updateTimer;
};

#endif // OPERATIONPROGRESSDIALOG_H
