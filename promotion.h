#ifndef PROMOTION_H
#define PROMOTION_H

#include <QString>
#include <QDate>
#include <QSqlQuery>
#include <QSqlQueryModel>

class Promotion
{
public:
    Promotion();
    Promotion(const QString &idProduit,
              const QString &description,
              int remise,
              const QDate &dateDebut,
              const QDate &dateFin);

    // CRUD
    bool ajouter();                                // Create
    QSqlQueryModel* afficher();                    // Read
    bool modifier(const QString &idPromo);         // Update
    bool supprimer(const QString &idPromo);        // Delete

    // getters / setters
    QString getIdPromo()    const;
    void setIdPromo(const QString &id);
    QString getIdProduit()  const;
    void setIdProduit(const QString &);
    QString getDescription()const;
    void setDescription(const QString &);
    int     getRemise()     const;
    void    setRemise(int);
    QDate   getDateDebut()  const;
    void    setDateDebut(const QDate &);
    QDate   getDateFin()    const;
    void    setDateFin(const QDate &);

private:
    QString idPromo;       // généré par la séquence + trigger Oracle
    QString idProduit;
    QString description;
    int     remise;
    QDate   dateDebut;
    QDate   dateFin;
};

#endif // PROMOTION_H
