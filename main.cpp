#include <QApplication>
#include <QMessageBox>
#include "connection.h"
#include "mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    // 1. Créer et ouvrir la connexion
    Connection c;
    if (!c.createconnect()) {
        QMessageBox::critical(
            nullptr,
            QObject::tr("base non ouverte"),
            QObject::tr("échec de la connexion :\nCliquez sur Annuler pour quitter."),
            QMessageBox::Cancel
            );
        return -1;
    }

    // 2. Maintenant que la BD est ouverte, on peut construire et afficher la fenêtre
    MainWindow w;
    w.show();

    return a.exec();
}
