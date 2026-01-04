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

    // 必须添加这行声明 - 修复编译错误
    void initUI();

    // API配置
    struct APIKey {
        QString appId = "20260103002532231";     // 你的百度翻译AppID
        QString secretKey = "as79WXlHiugTd0svTde5";   // 你的百度翻译密钥
    } apiKey;

    // 新增：字典查询功能
    void queryDictionary(const QString &word);
    void parseDictionaryData(const QByteArray &data);

    // 新增：从字典数据中提取词性的函数
    QString extractPartOfSpeech(const QJsonArray &entries);

    QString formatDictionaryResult(const QJsonArray &entries);

    // 现有功能
    void translateWithBaiduAPI(const QString &text, const QString &from, const QString &to);
    void displayResult(const QString &original, const QString &translated,
                       const QString &fromLang, const QString &toLang,
                       const QString &partOfSpeech = ""); // 新增参数
    void displayError(const QString &message);
};
#endif // MAINWINDOW_H
