#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QNetworkAccessManager>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    // 清除按钮
    void on_btnqingchu_clicked();

    // 翻译按钮
    void on_btnfanyi_clicked();

    // 网络响应槽函数
    void onNetworkReply(QNetworkReply *reply);

private:
    Ui::MainWindow *ui;
    QNetworkAccessManager *networkManager;  // 网络管理器
    void initUI();

    // 翻译API配置（使用模拟数据，避免需要API密钥）
    void simulateTranslation(const QString &text);

    // 显示翻译结果
    void displayTranslationResult(const QString &original,
                                  const QString &translated,
                                  const QString &fromLang,
                                  const QString &toLang);

    // 显示错误
    void showError(const QString &message);
};
#endif // MAINWINDOW_H
