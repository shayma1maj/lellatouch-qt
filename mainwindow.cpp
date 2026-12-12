#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "promotion.h"
#include <QMessageBox>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QFileDialog>
#include <QPrinter>
#include <QTextDocument>
#include <QTimer>
#include <QInputDialog>
#include <QSerialPortInfo>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    connect(ui->lineEdit_PromRechrch, &QLineEdit::textEdited, this, &MainWindow::autoCompleteInline);

    QDate currentDate = QDate::currentDate(); // 24/05/2025
    ui->dateEdit_PromDateDeb->setDate(currentDate);
    ui->dateEdit_PromDateFin->setDate(currentDate);
    ui->dateEdit_PromDateFin->setMinimumDate(currentDate);

    fillComboProduits(ui->comboBox_PromIdProduit);
    fillComboProduits(ui->comboBox_PromIdProduit_2);

    promoModel = new QSqlQueryModel(this);
    promoModel->setQuery(promoQuery);
    promoProxy = new QSortFilterProxyModel(this);
    promoProxy->setSourceModel(promoModel);
    promoProxy->setFilterCaseSensitivity(Qt::CaseInsensitive);
    promoProxy->setFilterKeyColumn(-1);
    ui->tableView_DisplayProm->setModel(promoProxy);
    ui->tableView_DisplayProm->setSortingEnabled(true);

    connect(ui->lineEdit_PromRechrch, &QLineEdit::textChanged, this, &MainWindow::on_lineEdit_PromRechrch_textChanged);
    connect(ui->btnClient_SuppProm, &QPushButton::clicked, this, &MainWindow::on_btnClient_SuppProm_clicked);
    connect(ui->btnClient_GoToMdfyProm, &QPushButton::clicked, this, &MainWindow::on_btnClient_GoToMdfyProm_clicked);
    connect(ui->btnClient_ModifyProm, &QPushButton::clicked, this, &MainWindow::on_btnClient_ModifyProm_clicked);
    connect(ui->tableView_DisplayProm, &QTableView::doubleClicked, this, &MainWindow::on_tableView_DisplayProm_doubleClicked);
    connect(ui->btnClient_TableToPdf, &QPushButton::clicked, this, &MainWindow::on_btnClient_TableToPdf_clicked);
    connect(ui->QPushButton_GeneratPromStat, &QPushButton::clicked, this, &MainWindow::on_QPushButton_GeneratPromStat_clicked);

    // Initialisation de l'Arduino avec port forcé à COM5
    arduino = new Arduino(this);
    checkAndOpenPort();

    connect(arduino, &Arduino::dataReceived, this, &MainWindow::onInitialDataReceived);
    connect(arduino, &Arduino::dataReceived, this, &MainWindow::onDataReceived);
    connect(arduino, &Arduino::errorOccurred, this, &MainWindow::onErrorOccurred);
    connect(ui->sendButton, &QPushButton::clicked, this, &MainWindow::sendCategorySelection);
    connect(ui->nextButton, &QPushButton::clicked, this, &MainWindow::sendNextProduct);

    fetchAndSendDataFromOracle();
}

MainWindow::~MainWindow()
{
    if (arduino) {
        arduino->closePort();
        delete arduino;
    }
    delete ui;
}

void MainWindow::fillComboProduits(QComboBox *combo)
{
    combo->clear();
    QSqlQuery q("SELECT ID_PRODUIT, NOM FROM PRODUIT");
    if (!q.isActive()) {
        qDebug() << "Erreur SQL produits:" << q.lastError().text();
        return;
    }
    while (q.next()) {
        QString id  = q.value(0).toString();
        QString nom = q.value(1).toString();
        combo->addItem(id + " - " + nom, id);
    }
}

void MainWindow::on_btnClient_AjtProm_clicked()
{
    QString idProd      = ui->comboBox_PromIdProduit->currentData().toString();
    QString description = ui->lineEdit_PromStatue->text();
    int     remise      = ui->lineEdit_PromSolde->text().toInt();
    QDate   dd          = ui->dateEdit_PromDateDeb->date();
    QDate   df          = ui->dateEdit_PromDateFin->date();

    Promotion p;
    p.setIdProduit(idProd);
    p.setDescription(description);
    p.setRemise(remise);
    p.setDateDebut(dd);
    p.setDateFin(df);

    if (p.ajouter()) {
        QMessageBox::information(this, tr("Succès"), tr("Promotion ajoutée avec succès."));
        promoModel->setQuery(R"(
            SELECT
              ID_PROMO,
              ID_PRODUIT,
              DESCRIPTION,
              REMISE,
              TO_CHAR(DATE_DEBUT,'DD/MM/YYYY') AS DATE_DEBUT,
              TO_CHAR(DATE_FIN,  'DD/MM/YYYY') AS DATE_FIN
            FROM PROMOTION
            ORDER BY ID_PROMO
        )");
    } else {
        QMessageBox::critical(this, tr("Erreur"), tr("Échec lors de l'ajout de la promotion."));
    }
}

void MainWindow::on_lineEdit_PromRechrch_textChanged(const QString &text)
{
    promoProxy->setFilterWildcard("*" + text + "*");
}

void MainWindow::on_btnClient_SuppProm_clicked()
{
    const auto rows = ui->tableView_DisplayProm->selectionModel()->selectedRows(0);
    if (rows.isEmpty()) {
        QMessageBox::warning(this, tr("Attention"), tr("Veuillez sélectionner une promotion."));
        return;
    }

    QModelIndex proxyIndex  = rows.first();
    QModelIndex sourceIndex = promoProxy->mapToSource(proxyIndex);
    QString idP = promoModel->data(promoModel->index(sourceIndex.row(), 0)).toString();

    Promotion p;
    if (p.supprimer(idP)) {
        QMessageBox::information(this, tr("Succès"), tr("Promotion supprimée."));
        promoModel->setQuery(R"(
            SELECT
              ID_PROMO,
              ID_PRODUIT,
              DESCRIPTION,
              REMISE,
              TO_CHAR(DATE_DEBUT,'DD/MM/YYYY') AS DATE_DEBUT,
              TO_CHAR(DATE_FIN,  'DD/MM/YYYY') AS DATE_FIN
            FROM PROMOTION
            ORDER BY ID_PROMO
        )");
    } else {
        QMessageBox::critical(this, tr("Erreur"), tr("Échec de la suppression."));
    }
}

void MainWindow::on_btnClient_GoToMdfyProm_clicked()
{
    auto sel = ui->tableView_DisplayProm->selectionModel()->selectedRows(0);
    if (sel.isEmpty()) {
        QMessageBox::warning(this, tr("Attention"), tr("Sélectionnez d'abord une promotion."));
        return;
    }
    QModelIndex proxyIdx  = sel.first();
    QModelIndex srcIdx    = promoProxy->mapToSource(proxyIdx);
    int row               = srcIdx.row();

    editPromoId = promoModel->data(promoModel->index(row, 0)).toString();
    QString idProd  = promoModel->data(promoModel->index(row, 1)).toString();
    QString desc    = promoModel->data(promoModel->index(row, 2)).toString();
    int     remise  = promoModel->data(promoModel->index(row, 3)).toInt();
    QDate   dd      = QDate::fromString(promoModel->data(promoModel->index(row, 4)).toString(), "dd/MM/yyyy");
    QDate   df      = QDate::fromString(promoModel->data(promoModel->index(row, 5)).toString(), "dd/MM/yyyy");

    ui->tabWidget->setCurrentIndex(2);
    int idx = ui->comboBox_PromIdProduit_2->findData(idProd);
    if (idx >= 0) ui->comboBox_PromIdProduit_2->setCurrentIndex(idx);
    ui->lineEdit_PromDescription_2->setText(desc);
    ui->lineEdit_PromSolde_2->setText(QString::number(remise));
    ui->dateEdit_PromDateDeb_2->setDate(dd);
    ui->dateEdit_PromDateFin_2->setDate(df);
}

void MainWindow::on_btnClient_ModifyProm_clicked()
{
    if (editPromoId.isEmpty()) {
        QMessageBox::warning(this, tr("Erreur"), tr("Aucune promotion en cours de modification."));
        return;
    }

    QString idProd = ui->comboBox_PromIdProduit_2->currentData().toString();
    QString desc   = ui->lineEdit_PromDescription_2->text();
    int     remise = ui->lineEdit_PromSolde_2->text().toInt();
    QDate   dd     = ui->dateEdit_PromDateDeb_2->date();
    QDate   df     = ui->dateEdit_PromDateFin_2->date();

    Promotion p;
    p.setIdProduit(idProd);
    p.setDescription(desc);
    p.setRemise(remise);
    p.setDateDebut(dd);
    p.setDateFin(df);

    if (p.modifier(editPromoId)) {
        QMessageBox::information(this, tr("Succès"), tr("Promotion modifiée."));
        promoModel->setQuery(promoQuery);
        ui->tabWidget->setCurrentIndex(0);
    } else {
        QMessageBox::critical(this, tr("Erreur"), tr("Échec de la modification."));
    }
}

void MainWindow::on_tableView_DisplayProm_doubleClicked(const QModelIndex &index)
{
    Q_UNUSED(index);
    on_btnClient_GoToMdfyProm_clicked();
}

void MainWindow::on_btnClient_TableToPdf_clicked()
{
    QString fileName = QFileDialog::getSaveFileName(this, tr("Exporter la liste des promotions en PDF"), QString(), tr("Fichiers PDF (*.pdf)"));
    if (fileName.isEmpty()) return;
    if (!fileName.endsWith(".pdf", Qt::CaseInsensitive)) fileName += ".pdf";

    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setOutputFileName(fileName);
    printer.setPageMargins(QMarginsF(15, 15, 15, 15));

    QString html;
    html += "<html><head><style>"
            "h1 { text-align:center; font-family:Arial; }"
            "table { width:100%; border-collapse:collapse; font-family:Arial; }"
            "th, td { border:1px solid #999; padding:4px; }"
            "th { background:#b2ebf2; }"
            "tr:nth-child(even) { background:#e0f7fa; }"
            "tr:nth-child(odd)  { background:#ffffff; }"
            "</style></head><body>";
    html += "<h1>Liste des Promotions</h1>";
    html += QString("<p>Exporté le %1</p>").arg(QDate::currentDate().toString("dd/MM/yyyy"));
    html += "<table>";
    html += "<tr>";
    for (int col = 0; col < promoProxy->columnCount(); ++col) {
        QString header = promoModel->headerData(col, Qt::Horizontal).toString();
        html += QString("<th>%1</th>").arg(header);
    }
    html += "</tr>";
    for (int row = 0; row < promoProxy->rowCount(); ++row) {
        html += "<tr>";
        for (int col = 0; col < promoProxy->columnCount(); ++col) {
            QModelIndex idx = promoProxy->index(row, col);
            QString cell    = idx.data().toString();
            html += QString("<td>%1</td>").arg(cell);
        }
        html += "</tr>";
    }
    html += "</table></body></html>";

    QTextDocument doc;
    doc.setHtml(html);
    doc.setPageSize(printer.pageRect(QPrinter::Point).size());
    doc.print(&printer);

    QMessageBox::information(this, tr("PDF généré"), tr("Le PDF a été enregistré à :\n%1").arg(fileName));
}

void MainWindow::on_QPushButton_GeneratPromStat_clicked()
{
    QSqlQuery q;
    if (!q.exec(R"(
        SELECT P.NOM, COUNT(*) AS cnt
          FROM PROMOTION PR
          JOIN PRODUIT P ON PR.ID_PRODUIT = P.ID_PRODUIT
         GROUP BY P.NOM
         ORDER BY cnt DESC
    )")) {
        qDebug() << "Erreur SQL stats :" << q.lastError().text();
        return;
    }

    QStringList categories;
    QBarSet *set = new QBarSet(tr("Promotions"));
    while (q.next()) {
        categories << q.value(0).toString();
        *set << q.value(1).toInt();
    }

    QBarSeries *series = new QBarSeries;
    series->append(set);

    QChart *chart = new QChart;
    chart->addSeries(series);
    chart->setTitle(tr("Promotions par article"));
    chart->setAnimationOptions(QChart::SeriesAnimations);

    QBarCategoryAxis *axisX = new QBarCategoryAxis;
    axisX->append(categories);
    chart->setAxisX(axisX, series);

    QValueAxis *axisY = new QValueAxis;
    axisY->setTitleText(tr("Nombre de promotions"));
    chart->addAxis(axisY, Qt::AlignLeft);
    series->attachAxis(axisY);

    chart->legend()->setVisible(true);
    chart->legend()->setAlignment(Qt::AlignBottom);

    auto *old = ui->frame_DisplayPromStat->layout();
    delete old;

    QChartView *view = new QChartView(chart, ui->frame_DisplayPromStat);
    view->setRenderHint(QPainter::Antialiasing);
    view->setGeometry(ui->frame_DisplayPromStat->rect());
    view->show();
}

void MainWindow::autoCompleteInline(const QString &text)
{
    QSqlQuery q;
    q.prepare("SELECT ID_PRODUIT, NOM FROM PRODUIT WHERE NOM LIKE :text OR ID_PRODUIT LIKE :text");
    q.bindValue(":text", "%" + text + "%");
    if (q.exec()) {
        ui->comboBox_PromIdProduit->clear();
        while (q.next()) {
            QString id = q.value(0).toString();
            QString nom = q.value(1).toString();
            ui->comboBox_PromIdProduit->addItem(id + " - " + nom, id);
        }
    } else {
        qDebug() << "Erreur SQL dans autoCompleteInline:" << q.lastError().text();
    }
}

void MainWindow::sendCategorySelection()
{
    if (!isArduinoConnected()) {
        QMessageBox::critical(this, "Erreur", "L'Arduino n'est pas connecté ! Veuillez vérifier la connexion USB ou sélectionner le port COM5 manuellement.");
        return;
    }

    QString category = ui->categoryComboBox->currentText();
    if (category.isEmpty()) {
        QMessageBox::warning(this, "Attention", "Veuillez sélectionner une catégorie !");
        return;
    }
    QString command = "CATEGORY:" + category + "\n";
    arduino->writeCommand(command.toUtf8());
    qDebug() << "Commande CATEGORY envoyée :" << command;
}

void MainWindow::sendNextProduct()
{
    if (!isArduinoConnected()) {
        QMessageBox::critical(this, "Erreur", "L'Arduino n'est pas connecté ! Veuillez vérifier la connexion USB ou sélectionner le port COM5 manuellement.");
        return;
    }

    QString command = "NEXT\n";
    arduino->writeCommand(command.toUtf8());
    qDebug() << "Commande NEXT envoyée :" << command;
}

void MainWindow::onDataReceived(const QByteArray &data)
{
    QString message = QString(data).trimmed();
    if (message == "PONG") {
        m_receivedPong = true;
        qDebug() << "Réponse PONG reçue.";
    } else {
        QMessageBox::information(this, "Réponse de l'Arduino", QString(data));
        qDebug() << "Données reçues de l'Arduino :" << data;
    }
}

void MainWindow::onErrorOccurred(const QString &error)
{
    QMessageBox::critical(this, "Erreur série", error);
    qDebug() << "Erreur série :" << error;
}

void MainWindow::onInitialDataReceived(const QByteArray &data)
{
    QString message = QString(data).trimmed();
    if (message == "Arduino connecté et prêt !") {
        qDebug() << "Confirmation reçue : Arduino est connecté et prêt.";
        QMessageBox::information(this, "Connexion", "Arduino connecté avec succès !");
    }
}

void MainWindow::checkAndOpenPort()
{
    QString portName = "COM5"; // Forcer le port COM5 basé sur votre nouvelle capture
    bool portFound = false;

    // Vérification si le port est disponible
    for (const QSerialPortInfo &info : QSerialPortInfo::availablePorts()) {
        qDebug() << "Port détecté :" << info.portName()
            << "Description :" << info.description()
            << "Fabricant :" << info.manufacturer();
        if (info.portName() == portName) {
            portFound = true;
            break;
        }
    }

    if (!portFound) {
        QMessageBox::critical(this, "Erreur", "Le port COM5 n'est pas détecté ! Vérifiez la connexion USB ou sélectionnez un port manuellement.");
        int result = QMessageBox::critical(this, "Erreur", "Le port COM5 n'est pas détecté ! Voulez-vous sélectionner un port manuellement ?",
                                           QMessageBox::Yes | QMessageBox::No);
        if (result == QMessageBox::Yes) {
            onSelectPortManually();
        }
        return;
    }

    // Vérifier si le port est déjà ouvert avant de tenter de l'ouvrir
    if (arduino->isOpen()) {
        qDebug() << "Port COM5 déjà ouvert, aucune action nécessaire.";
        QMessageBox::information(this, "Succès", "Arduino déjà connecté sur le port COM5");
        return;
    }

    if (!arduino->openPort(portName)) {
        QMessageBox::critical(this, "Erreur", "Échec de l'ouverture du port série COM5 !");
        int result = QMessageBox::critical(this, "Erreur", "Échec de l'ouverture du port série COM5. Voulez-vous réessayer ou sélectionner un autre port ?",
                                           QMessageBox::Retry | QMessageBox::Yes | QMessageBox::No);
        if (result == QMessageBox::Retry) {
            checkAndOpenPort();
        } else if (result == QMessageBox::Yes) {
            onSelectPortManually();
        }
        return;
    } else {
        qDebug() << "Port série ouvert avec succès :" << portName;
        QMessageBox::information(this, "Succès", "Arduino connecté sur le port COM5");
    }
}

void MainWindow::onSelectPortManually()
{
    bool ok;
    QString portName = QInputDialog::getText(this, tr("Sélectionner un port"),
                                             tr("Entrez le nom du port série (ex. COM3 ou /dev/ttyUSB0) :"),
                                             QLineEdit::Normal, "", &ok);
    if (ok && !portName.isEmpty()) {
        // Fermer le port actuel s'il est ouvert
        if (arduino->isOpen()) {
            arduino->closePort();
        }
        if (!arduino->openPort(portName)) {
            QMessageBox::critical(this, "Erreur", "Échec de l'ouverture du port série " + portName + " !");
        } else {
            qDebug() << "Port série ouvert manuellement :" << portName;
            QMessageBox::information(this, "Succès", "Arduino connecté sur le port " + portName);
        }
    }
}

void MainWindow::fetchAndSendDataFromOracle()
{
    QSqlQuery query;
    if (!query.exec("SELECT NOM, 'Promotion' AS category, 'Aucun' AS recommendation FROM PRODUIT")) {
        qDebug() << "Erreur SQL dans fetchAndSendDataFromOracle:" << query.lastError().text();
        QMessageBox::critical(this, "Erreur", "Échec de la récupération des données : " + query.lastError().text());
        return;
    }

    QString dataString;
    while (query.next()) {
        QString name = query.value(0).toString();
        QString category = query.value(1).toString();
        QString recommendation = query.value(2).toString();
        if (!dataString.isEmpty()) dataString += ";";
        dataString += name + "," + category + "," + recommendation;
    }

    QString command = "DATA:" + dataString + "\n";
    arduino->writeCommand(command.toUtf8());
    qDebug() << "Données initiales envoyées à l'Arduino :" << command;

    ui->categoryComboBox->clear();
    ui->categoryComboBox->addItem("Promotion");
}

bool MainWindow::isArduinoConnected()
{
    if (!arduino) return false;
    QSerialPort *serialPort = arduino->property("serialPort").value<QSerialPort*>();
    if (!serialPort) return false;
    return serialPort->isOpen();
}

