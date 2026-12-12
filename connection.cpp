#include "connection.h"

Connection::Connection()
{

}

bool Connection::createconnect()
{bool test=false;
    QSqlDatabase db = QSqlDatabase::addDatabase("QODBC");
    db.setDatabaseName("YOUR_ODBC_DSN");//inserer le nom de la source de données
    db.setUserName("YOUR_USER");//inserer nom de l'utilisateur
    db.setPassword("YOUR_PASSWORD");//inserer mot de passe de cet utilisateur

    if (db.open())
        test=true;





    return  test;
}
