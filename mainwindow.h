#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QNetworkAccessManager>
#include <QNetworkReply>  // 必须添加这行
#include <QNetworkRequest>
#include "idatabase.h"

// 前置声明
class QNetworkAccessManager;
class Translator;
class Dictionary;
class APIManager;
class UIHelper;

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

    // 新增：用于接收模块信号的槽函数
    void onTranslationResult(const QString &original, const QString &translated,
                             const QString &fromLang, const QString &toLang);
    void onDictionaryResult(const QString &word,
                            const QString &phonetic,
                            const QString &partOfSpeech,
                            const QString &definition,
                            const QString &example,
                            const QString &synonyms,
                            const QString &antonyms);
    void onTranslationError(const QString &message);


private:
    Ui::MainWindow *ui;
    QNetworkAccessManager *networkManager;
    IDatabase *m_database;

    // 模块指针
    APIManager *apiManager;
    Translator *translator;
    Dictionary *dictionary;

    void initUI();
    void displayResult(const QString &original, const QString &translated,
                       const QString &fromLang, const QString &toLang,
                       const QString &partOfSpeech = "");
    void displayError(const QString &message);
};
#endif // MAINWINDOW_H
