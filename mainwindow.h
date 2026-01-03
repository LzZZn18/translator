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
    void on_btnqingchu_clicked();
    void on_btnfanyi_clicked();
    void onNetworkReply(QNetworkReply *reply);

private:
    Ui::MainWindow *ui;
    QNetworkAccessManager *networkManager;

    // UI初始化
    void initUI();

    // API配置
    struct APIKey {
        QString appId = "20260103002532231";     // 需要替换为你的百度翻译AppID
        QString secretKey = "as79WXlHiugTd0svTde5";   // 需要替换为你的百度翻译密钥
    } apiKey;

    // 翻译功能
    void translateWithBaiduAPI(const QString &text, const QString &from, const QString &to);
    void displayResult(const QString &original, const QString &translated,
                       const QString &fromLang, const QString &toLang);
    void displayError(const QString &message);
};
#endif // MAINWINDOW_H
