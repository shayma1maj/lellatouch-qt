#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "promotion.h"
#include <QMessageBox>
#include <QSqlQueryModel>
#include <QSortFilterProxyModel>
#include "ui_mainwindow.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QtCharts>
#include "Arduino.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();
    bool isArduinoConnected();

private slots:
    void on_btnClient_AjtProm_clicked();
    void on_lineEdit_PromRechrch_textChanged(const QString &text);
    void on_btnClient_SuppProm_clicked();
    void on_btnClient_GoToMdfyProm_clicked();
    void on_btnClient_ModifyProm_clicked();
    void on_tableView_DisplayProm_doubleClicked(const QModelIndex &index);
    void on_btnClient_TableToPdf_clicked();
    void on_QPushButton_GeneratPromStat_clicked();
    void autoCompleteInline(const QString &text);
    void sendCategorySelection();
    void sendNextProduct();
    void onDataReceived(const QByteArray &data);
    void onErrorOccurred(const QString &error);
    void onInitialDataReceived(const QByteArray &data);
    void onSelectPortManually(); // Méthode pour sélection manuelle

private:
    Ui::MainWindow *ui;
    void fillComboProduits(QComboBox *combo);
    QSqlQueryModel         *promoModel;
    QSortFilterProxyModel  *promoProxy;
    QString editPromoId;
    Arduino *arduino;
    bool m_receivedPong = false; // Variable pour le ping/pong

    const QString promoQuery =
        "SELECT "
        " ID_PROMO, "
        " ID_PRODUIT, "
        " DESCRIPTION, "
        " REMISE, "
        " TO_CHAR(DATE_DEBUT,'DD/MM/YYYY') AS DATE_DEBUT, "
        " TO_CHAR(DATE_FIN,'DD/MM/YYYY') AS DATE_FIN "
        "FROM PROMOTION "
        "ORDER BY ID_PROMO";

    void fetchAndSendDataFromOracle();
    void checkAndOpenPort(); // Méthode pour vérifier/réouvrir le port
};

#endif // MAINWINDOW_H
