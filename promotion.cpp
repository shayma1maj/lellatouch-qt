#include "promotion.h"
#include <QVariant>
#include <QDebug>
#include <QSqlQueryModel>
#include <QSortFilterProxyModel>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

Promotion::Promotion()
    : remise(0)
{ }

Promotion::Promotion(const QString &idProd, const QString &desc, int rem,
                     const QDate &dDebut, const QDate &dFin)
    : idProduit(idProd), description(desc),
    remise(rem), dateDebut(dDebut), dateFin(dFin)
{ }

bool Promotion::ajouter()
{
    QSqlQuery query;
    // On omit ID_PROMO pour laisser le trigger générer la clé via la séquence
    query.prepare(R"(
        INSERT INTO PROMOTION
          (ID_PRODUIT, DESCRIPTION, REMISE, DATE_DEBUT, DATE_FIN)
        VALUES
          (:idProd,    :desc,        :rem,    :dd,         :df)
    )");
    query.bindValue(":idProd", idProduit);
    query.bindValue(":desc",   description);
    query.bindValue(":rem",    remise);
    query.bindValue(":dd",     dateDebut);
    query.bindValue(":df",     dateFin);
    return query.exec();
}

#include "promotion.h"
#include <QVariant>
#include <QDebug>

QSqlQueryModel* Promotion::afficher()
{
    auto *model = new QSqlQueryModel;
    // On fait un SELECT explicite (et on TO_CHAR les dates pour Oracle)
    model->setQuery(R"(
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
    if (model->lastError().isValid()) {
        qWarning() << "Erreur SELECT PROMOTION:" << model->lastError().text();
    }

    model->setHeaderData(0, Qt::Horizontal, QObject::tr("ID Promo"));
    model->setHeaderData(1, Qt::Horizontal, QObject::tr("ID Produit"));
    model->setHeaderData(2, Qt::Horizontal, QObject::tr("Description"));
    model->setHeaderData(3, Qt::Horizontal, QObject::tr("Remise"));
    model->setHeaderData(4, Qt::Horizontal, QObject::tr("Date Début"));
    model->setHeaderData(5, Qt::Horizontal, QObject::tr("Date Fin"));
    return model;
}


bool Promotion::modifier(const QString &idP)
{
    QSqlQuery query;
    query.prepare(R"(
        UPDATE PROMOTION
           SET ID_PRODUIT  = :idProd,
               DESCRIPTION = :desc,
               REMISE      = :rem,
               DATE_DEBUT  = :dd,
               DATE_FIN    = :df
         WHERE ID_PROMO = :idP
    )");
    query.bindValue(":idProd", idProduit);
    query.bindValue(":desc",   description);
    query.bindValue(":rem",    remise);
    query.bindValue(":dd",     dateDebut);
    query.bindValue(":df",     dateFin);
    query.bindValue(":idP",    idP);
    return query.exec();
}

bool Promotion::supprimer(const QString &idP)
{
    QSqlQuery query;
    query.prepare("DELETE FROM PROMOTION WHERE ID_PROMO = :idP");
    query.bindValue(":idP", idP);
    return query.exec();
}

// ————————————
// Getters / Setters
// ————————————

QString Promotion::getIdPromo() const       { return idPromo; }
void    Promotion::setIdPromo(const QString &v)  { idPromo = v; }
QString Promotion::getIdProduit() const     { return idProduit; }
void    Promotion::setIdProduit(const QString &v){ idProduit = v; }
QString Promotion::getDescription() const   { return description; }
void    Promotion::setDescription(const QString &v){ description = v; }
int     Promotion::getRemise() const        { return remise; }
void    Promotion::setRemise(int v)         { remise = v; }
QDate   Promotion::getDateDebut() const     { return dateDebut; }
void    Promotion::setDateDebut(const QDate &v){ dateDebut = v; }
QDate   Promotion::getDateFin() const       { return dateFin; }
void    Promotion::setDateFin(const QDate &v){ dateFin = v; }
